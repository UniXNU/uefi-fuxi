# uefi-fuxi

UEFI firmware for Xiaomi 13 (`fuxi`, SM8550).

- Platform: `Platforms/Xiaomi/fuxiPkg/fuxi.dsc`
- Config: `Resources/Configs/fuxi.toml` (`FD_BASE = 0xA8001000`, `FD_SIZE = 0x300000`, Android boot v4)
- Memory map: dynamic ABL FDT parsing with `FUXI_RAM_GB` (`8` | `12` | `16`, default `12`) static fallback
- Payload transport: embedded `UNXNFAT1` (`uefi-chunks`) via `0xA70FF000` mailbox with raw FAT fallback
