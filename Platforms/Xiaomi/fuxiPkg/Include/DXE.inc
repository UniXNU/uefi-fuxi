  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/EnvDxe/EnvDxe.inf
!endif

  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
  INF Binaries/fuxi/QcomPkg/Drivers/TzDxe/ScmDxeCompat.inf
  INF Binaries/fuxi/QcomPkg/Drivers/TzDxe/TzDxeLA.inf
!endif

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf
  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/IPCCDxe/IPCCDxe.inf
  #INF Binaries/fuxi/QcomPkg/Drivers/GLinkDxe/GLinkDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/ProjectInfoDxe/ProjectInfoDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/HWIODxe/HWIODxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf
!endif

  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf
  INF UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  INF fuxiPkg/Drivers/FuxiPayloadRamDiskDxe/FuxiPayloadRamDiskDxe.inf
  INF DarwinBootPkg/Driver/DarwinBoot.inf
  INF MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  INF FatPkg/EnhancedFatDxe/Fat.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/UFSDxe/UFSDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/ClockDxe/ClockDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
!endif
  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/RscDxe/RscDxe.inf
!endif

  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
!if $(FUXI_VENDOR_HW) == 0
  # Power/volume keys as console input while FUXI_VENDOR_HW = 0: the stock
  # ButtonsDxe needs the vendor PMIC stack, this reads the same PMIC registers.
  INF fuxiPkg/Drivers/FuxiKeyInputDxe/FuxiKeyInputDxe.inf
!endif
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf

!if $(FUXI_VENDOR_HW) == 1
!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/CPRDxe/CPRDxe.inf
!endif
  INF Binaries/fuxi/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/SPIDxe/SPIDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/SdccDxe/SdccDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf
!endif

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/DisplayDxe/DisplayDxe.inf
!else
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/PmicGlinkDxe/PmicGlinkDxe.inf
  #INF Binaries/fuxi/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLA.inf
  INF Binaries/fuxi/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/TsensDxe/TsensDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/LimitsDxe/LimitsDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/XhciDxe/XhciDxe.inf
!endif

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbMassStorageDxe/UsbMassStorageDxe.inf

!if $(FUXI_VENDOR_HW) == 1
  INF Binaries/fuxi/QcomPkg/Drivers/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/UCDxe/UCDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/RNGDxe/RngDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/PILDxe/PILDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/fuxi/QcomPkg/Drivers/SPSSDxe/SPSSDxe.inf
!endif
