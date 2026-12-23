##
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
##

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = fuxi
  PLATFORM_GUID                  = BB05AB26-ECCC-4523-8577-94E28E73D757
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/fuxiPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = fuxiPkg/fuxi.fdf
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = Mu drivers only. The previous stage's display keeps scanning out, so
  #     the boot manager and XNU framebuffer are visible without vendor DXE.
  # 1 = also load stock vendor hardware drivers from Binaries/fuxi.
  #
  FUXI_VENDOR_HW                 = 0
!ifndef FUXI_RAM_GB
  DEFINE FUXI_RAM_GB             = 12
!endif

  #
  # 0 = SM8550-AB
  # 1 = SM8550-AC
  #
  SOC_TYPE                       = 0

!include KailuaPkg/KailuaPkg.dsc.inc

!if ($(USE_CUSTOM_DISPLAY_DRIVER) == 1) && ($(FUXI_VENDOR_HW) == 0)
  !error The stock DisplayDxe chain needs FUXI_VENDOR_HW = 1
!endif

[PcdsFixedAtBuild]
  #
  # DDR Memory
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0xA760D000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Xiaomi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"13"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"fuxi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"13_fuxi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"13"

  #
  # Simple Frame Buffer
  #
  # Xiaomi 13 (fuxi) panel: 1080x2400, 32-bit framebuffer left scanning out by ABL at 0xB8000000.
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|1080
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|2400
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferFontScale|2
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferDelay|0

  #
  # Platform PEI & Timer
  #
  gArmTokenSpaceGuid.PcdArmArchTimerHypIntrNum|28
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"
!if $(FUXI_VENDOR_HW) == 0
  gQcomPkgTokenSpaceGuid.PcdBuildXblHobs|FALSE
!endif

[LibraryClasses]
  #
  # Memory & SEC Libraries
  #
  MemoryMapLib|fuxiPkg/Library/MemoryMapLib/MemoryMapLib.inf
  PlatformSecLib|fuxiPkg/Library/PlatformSecLib/PlatformSecLib.inf

  #
  # QCOM & UniXNU Libraries
  #
  ConfigurationMapLib|fuxiPkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf
  FdtLib|MdePkg/Library/BaseFdtLib/BaseFdtLib.inf

[Components]
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  fuxiPkg/Drivers/FuxiPayloadRamDiskDxe/FuxiPayloadRamDiskDxe.inf
  fuxiPkg/Drivers/FuxiKeyInputDxe/FuxiKeyInputDxe.inf
  DarwinBootPkg/Driver/DarwinBoot.inf

[BuildOptions]
!if $(FUXI_RAM_GB) == 16
  *_*_AARCH64_CC_FLAGS = -DFUXI_16GB_MEMORY_MAP=1
!elseif $(FUXI_RAM_GB) == 12
  *_*_AARCH64_CC_FLAGS = -DFUXI_12GB_MEMORY_MAP=1
!elseif $(FUXI_RAM_GB) == 8
  *_*_AARCH64_CC_FLAGS = -DFUXI_8GB_MEMORY_MAP=1
!else
  !error FUXI_RAM_GB must be 8, 12, or 16
!endif
