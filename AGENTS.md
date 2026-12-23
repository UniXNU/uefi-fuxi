# Agent instructions

## Responsibility

Maintain Xiaomi 13 (`fuxi`, SM8550) UEFI integration, memory reservations, platform initialization, firmware packaging, and hardware handoff for UniXNU.

## Required reading

1. Read `README.md`, `Building.md`, and `Platforms/Xiaomi/fuxiPkg/fuxi.dsc`.
2. Read [firmware integration](https://unixnu.com/porting/uefi-firmware),
   [SM8550 SoC support](https://unixnu.com/porting/soc-support#sm8550), and
   [sheng reference device](https://unixnu.com/devices/sheng).
3. Read [porting](https://unixnu.com/porting/), the
   [repository specification](https://unixnu.com/porting/device-repository),
   [component catalog](https://unixnu.com/reference/components), and
   [device-tree specification](https://unixnu.com/porting/device-tree).
4. Read [payload](https://unixnu.com/concepts/payload),
   [building](https://unixnu.com/building), and
   [bring-up](https://unixnu.com/porting/bring-up) before image assembly.

## Implementation

Inspect existing SoC support and catalog components before adding code.
Keep common SM8550 operations in `UniXNU-sm8550-common` and `fuxi` board policy in this repository or `UniXNU-fuxi`, according to the execution stage.
Keep `Mu_Basecore` clean and declare required EDK II patches in `UniXNU-fuxi/board.toml` under `[firmware] patches`.
Preserve protocol GUIDs, runtime identifiers, and firmware filenames.

## Verification

Build through `./unixnu build firmware -D ../UniXNU-fuxi --uefi ../uefi-fuxi` and `./unixnu bootimg` from `UniXNU`.
Report build commands, revisions, required inputs, and results. Record hardware boot and peripheral observations with the device and firmware configuration.

## Device porting record

The firmware section of `UniXNU-fuxi/porting.toml` records handoff inputs, development findings, evidence, and completion criteria.
Update `UniXNU-fuxi/porting.toml` when firmware work changes those inputs or results. Follow the [record workflow](https://unixnu.com/porting/records).
