# QuickTest
quick overclock test

## Building the payloads

Stage1 and stage2 are BPMP (ARM7TDMI) payloads built on the bdk copied from hocate. Stage1 is launched from hekate's Payloads menu and loads stage2 from SD.

Requirements: devkitARM with `DEVKITARM` set.

```sh
export DEVKITARM=/opt/devkitpro/devkitARM
./build.sh
```

`build.sh` writes `dist/`, which mirrors the SD card layout:

- `dist/bootloader/payloads/quicktest_stage1.bin` (IRAM `0x40010000`)
- `dist/config/horizon-oc/quicktest.bin` (stage2, streamed by stage1 into DRAM `0xC0000000`, max 256 MiB)

Edit `stage2/main.c` for the stage2 work. Stage2 prints "Hello world!" to the gfx console.
