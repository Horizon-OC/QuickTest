#!/usr/bin/env python3
"""
Generate menu_gen.c and menu_gen.h from a menu description.

Usage: gen_menu.py <menu.json> <out_dir>

JSON format:
{
  "root": "main",
  "menus": {
    "main": {
      "title": "QuickTest",
      "items": [
        {"label": "Hello world", "action": "status_set", "args": ["Hello world!"]},
        {"label": "Repeat", "action": "status_repeat", "args": ["Hi", 3]},
        {"label": "Settings", "submenu": "settings"}
      ]
    },
    "settings": {"title": "Settings", "items": [...]}
  }
}

Each item has a "label" and exactly one of:
  "action":  name of a C function the payload implements, with optional "args".
             Args are literals: strings, integers or booleans. The function
             signature is generated into menu_gen.h as
             void name(const char *arg0, int arg1, bool arg2).
  "submenu": key of another menu to open.

Implement the actions in stage2/menu_actions.c. Do not edit the generated files.
"""

import json
import os
import re
import sys

MAX_ITEMS = 12      # Must fit the console rows reserved in stage2/menu.h.
MAX_LABEL = 32
MAX_ARGS = 8

IDENT = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')
MENU_KEYS = {'title', 'items'}
ITEM_KEYS = {'label', 'action', 'args', 'submenu'}
CTYPE = {'string': 'const char *', 'int': 'int', 'bool': 'bool'}


def die(msg):
    sys.stderr.write(f'gen_menu.py: error: {msg}\n')
    sys.exit(1)


def ascii_text(s, where):
    if not all(32 <= ord(ch) <= 126 for ch in s):
        die(f'{where}: only printable ASCII is supported: {s!r}')
    return s


def c_string(s):
    body = ''.join(('\\' + ch) if ch in '\\"' else ch for ch in s)
    return '"' + body + '"'


def c_arg(value, where):
    """Return (ctype, c_literal) for one JSON argument."""
    if isinstance(value, bool):          # Check before int: bool is a subclass of int.
        return 'bool', 'true' if value else 'false'
    if isinstance(value, int):
        if not -2**31 <= value < 2**31:
            die(f'{where}: integer {value} does not fit in int')
        return 'int', str(value)
    if isinstance(value, str):
        return 'string', c_string(ascii_text(value, where))
    die(f'{where}: unsupported argument {value!r} (use string, int or bool)')


def load(path):
    try:
        with open(path, encoding='utf-8') as f:
            data = json.load(f)
    except (OSError, json.JSONDecodeError) as e:
        die(f'cannot read {path}: {e}')

    if not isinstance(data, dict):
        die('top level must be an object')

    menus = data.get('menus')
    root = data.get('root')
    if not isinstance(menus, dict) or not menus:
        die('"menus" must be a non-empty object')
    if not isinstance(root, str) or root not in menus:
        die(f'"root" must name one of the menus, got {root!r}')

    # Action name -> argument types, so one function name has one signature.
    signatures = {}
    parsed = {}

    for name, menu in menus.items():
        where_m = f'menus.{name}'
        if not IDENT.match(name):
            die(f'{where_m}: menu name must be a C identifier')
        if not isinstance(menu, dict):
            die(f'{where_m}: must be an object')
        extra = set(menu) - MENU_KEYS
        if extra:
            die(f'{where_m}: unknown keys {sorted(extra)}')

        title = menu.get('title')
        if not isinstance(title, str):
            die(f'{where_m}: "title" must be a string')
        ascii_text(title, f'{where_m}.title')

        items = menu.get('items')
        if not isinstance(items, list) or not 1 <= len(items) <= MAX_ITEMS:
            die(f'{where_m}: "items" must be a list of 1 to {MAX_ITEMS} entries')

        out_items = []
        for i, item in enumerate(items):
            where = f'{where_m}.items[{i}]'
            if not isinstance(item, dict):
                die(f'{where}: must be an object')
            extra = set(item) - ITEM_KEYS
            if extra:
                die(f'{where}: unknown keys {sorted(extra)}')

            label = item.get('label')
            if not isinstance(label, str) or not 1 <= len(label) <= MAX_LABEL:
                die(f'{where}: "label" must be a string of 1 to {MAX_LABEL} characters')
            ascii_text(label, f'{where}.label')

            has_action = 'action' in item
            has_submenu = 'submenu' in item
            if has_action == has_submenu:
                die(f'{where}: needs exactly one of "action" or "submenu"')

            if has_submenu:
                if 'args' in item:
                    die(f'{where}: "args" only applies to "action"')
                target = item['submenu']
                if target not in menus:
                    die(f'{where}: submenu {target!r} is not defined')
                out_items.append({'label': label, 'submenu': target})
                continue

            action = item['action']
            if not isinstance(action, str) or not IDENT.match(action):
                die(f'{where}: "action" must be a C identifier')

            args = item.get('args', [])
            if not isinstance(args, list) or len(args) > MAX_ARGS:
                die(f'{where}: "args" must be a list of at most {MAX_ARGS} values')
            typed = [c_arg(a, f'{where}.args[{j}]') for j, a in enumerate(args)]
            sig = tuple(t for t, _ in typed)

            if action in signatures and signatures[action] != sig:
                die(f'{where}: action {action!r} is used with a different argument list elsewhere')
            signatures[action] = sig
            out_items.append({'label': label, 'action': action, 'args': typed})

        parsed[name] = {'title': title, 'items': out_items}

    return root, parsed, signatures


def ident(name):
    return 'menu_' + name


def emit_header(src_name, root, menus, signatures):
    lines = [
        f'/* Generated by tools/gen_menu.py from {src_name}. Do not edit. */',
        '#pragma once',
        '',
        '#include <utils/types.h>',
        '#include "menu.h"',
        '',
        '/* The menu to open first. */',
        'extern const menu_t *const menu_root;',
        '',
    ]
    for name in menus:
        lines.append(f'extern const menu_t {ident(name)};')
    lines += ['', '/* Actions. Implement these in stage2/menu_actions.c. */']
    for action, sig in signatures.items():
        params = ', '.join(f'{CTYPE[t]}arg{j}' if CTYPE[t].endswith('*') else f'{CTYPE[t]} arg{j}'
                           for j, t in enumerate(sig)) or 'void'
        lines.append(f'void {action}({params});')
    lines.append('')
    return '\n'.join(lines)


def emit_source(src_name, root, menus):
    lines = [
        f'/* Generated by tools/gen_menu.py from {src_name}. Do not edit. */',
        '#include "menu_gen.h"',
        '',
    ]

    # Wrappers call each action with its literal arguments.
    for name, menu in menus.items():
        for i, item in enumerate(menu['items']):
            if 'action' not in item:
                continue
            args = ', '.join(lit for _, lit in item['args'])
            lines.append(f'static void _item_{name}_{i}(void) {{ {item["action"]}({args}); }}')
    lines.append('')

    for name, menu in menus.items():
        rows = []
        for i, item in enumerate(menu['items']):
            label = c_string(item['label'])
            if 'submenu' in item:
                rows.append(f'\t{{{label}, NULL, &{ident(item["submenu"])}}},')
            else:
                rows.append(f'\t{{{label}, _item_{name}_{i}, NULL}},')
        lines.append(f'static const menu_item_t _items_{name}[] = {{')
        lines += rows
        lines.append('};')
        lines.append(f'const menu_t {ident(name)} = {{{c_string(menu["title"])}, _items_{name}, {len(menu["items"])}}};')
        lines.append('')

    lines.append(f'const menu_t *const menu_root = &{ident(root)};')
    lines.append('')
    return '\n'.join(lines)


def main():
    if len(sys.argv) != 3:
        die('usage: gen_menu.py <menu.json> <out_dir>')
    src, out_dir = sys.argv[1], sys.argv[2]
    root, menus, signatures = load(src)

    os.makedirs(out_dir, exist_ok=True)
    src_name = os.path.basename(src)
    with open(os.path.join(out_dir, 'menu_gen.h'), 'w', encoding='ascii', newline='\n') as f:
        f.write(emit_header(src_name, root, menus, signatures))
    with open(os.path.join(out_dir, 'menu_gen.c'), 'w', encoding='ascii', newline='\n') as f:
        f.write(emit_source(src_name, root, menus))


if __name__ == '__main__':
    main()
