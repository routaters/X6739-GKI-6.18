# First-boot checklist

## Bootloader: hard stop

`lk-X6739-kaeru.bin` triggers `lk_crash` with `fastboot boot`. DO NOT flash slot `_b`. DO NOT run `--set-active`.

## Before any test

Back up all stock partitions: `boot_a`, `vendor_boot_a`, `dtbo_a`, `vbmeta_a`.

## Verified memory parameters

- `kernel_addr=0x40080000`
- `dtb_addr=0x47c80000`
- `ramoops=0x48090000 size=0xe0000 pmsg=0x40000 console=0x40000`
- `ramdisk=0x51100000`
- UART0 `0x11002000`

## Staged tests

1. Verify first-stage init and UFS mount.
2. On panic, read `pstore`/`ramoops` logs or capture UART0.
3. Verify ADB shell (`usb-phy0` + `mtu3` + `configfs`/`f_fs`).
4. Only then evaluate UI/userspace.

## Rollback

If boot fails, return to bootloader/fastboot without changing active slot. Restore the backed-up stock `boot_a`, `vendor_boot_a`, `dtbo_a`, and `vbmeta_a` to their matching `_a` partitions; keep `_b` untouched. Reboot the device and confirm stock boot before further testing.
