// Generated from this unit's vendor UEFI image by import-gem-uefi.py.

  INF MdeModulePkg/Core/Dxe/DxeMain.inf

  # gem: the Mu console chain plus a GOP over the ABL splash framebuffer.
  # The vendor console drivers are prebuilt against the vendor DisplayDxe and expect
  # its GOP; these Mu drivers work with SimpleFbDxe instead.
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
  INF gemPkg/Drivers/GemIntfProbeDxe/GemIntfProbeDxe.inf

  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf
  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf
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

!if $(GEM_VENDOR_HW) == 1
  INF Binaries/gem/Modules/EnvDxe/EnvDxe.inf
  INF Binaries/gem/Modules/VerifiedBootDxe/VerifiedBootDxe.inf
  INF Binaries/gem/Modules/ShmBridgeDxe/ShmBridgeDxe.inf
  INF Binaries/gem/Modules/ScmDxeLA/ScmDxeLA.inf
  INF Binaries/gem/Modules/TzDxeLA/TzDxeLA.inf
  INF Binaries/gem/Modules/QcomWDogDxe/QcomWDogDxe.inf
  INF Binaries/gem/Modules/ChipInfo/ChipInfo.inf
  INF Binaries/gem/Modules/IPCCDxe/IPCCDxe.inf
  INF Binaries/gem/Modules/GlinkDxe/GlinkDxe.inf
  INF Binaries/gem/Modules/PlatformInfoDxeDriver/PlatformInfoDxeDriver.inf
  INF Binaries/gem/Modules/ProjectInfoDxe/ProjectInfoDxe.inf
  INF Binaries/gem/Modules/DALSys/DALSys.inf
  INF Binaries/gem/Modules/HALIOMMU/HALIOMMU.inf
  INF Binaries/gem/Modules/HWIODxeDriver/HWIODxeDriver.inf
  INF Binaries/gem/Modules/I2C/I2C.inf
  INF Binaries/gem/Modules/DALTLMM/DALTLMM.inf
  INF Binaries/gem/Modules/PmicDxe/PmicDxe.inf
  INF Binaries/gem/Modules/DevicePathDxe/DevicePathDxe.inf
  INF Binaries/gem/Modules/DiskIoDxe/DiskIoDxe.inf
  INF Binaries/gem/Modules/PartitionDxe/PartitionDxe.inf
  INF Binaries/gem/Modules/Fat/Fat.inf
  INF Binaries/gem/Modules/EnglishDxe/EnglishDxe.inf
  INF Binaries/gem/Modules/FvSimpleFileSystem/FvSimpleFileSystem.inf
  INF Binaries/gem/Modules/UFSDxe/UFSDxe.inf
  INF Binaries/gem/Modules/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/gem/Modules/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/gem/Modules/RpmhDxe/RpmhDxe.inf
  INF Binaries/gem/Modules/NpaDxe/NpaDxe.inf
  INF Binaries/gem/Modules/ULogDxe/ULogDxe.inf
  INF Binaries/gem/Modules/VcsDxe/VcsDxe.inf
  INF Binaries/gem/Modules/ClockDxe/ClockDxe.inf
  INF Binaries/gem/Modules/SPMI/SPMI.inf
  INF Binaries/gem/Modules/ICBDxe/ICBDxe.inf
  INF Binaries/gem/Modules/SmemDxe/SmemDxe.inf
  INF Binaries/gem/Modules/QcomBds/QcomBds.inf
  INF Binaries/gem/Modules/QcomChargerApp/QcomChargerApp.inf
  INF Binaries/gem/Modules/MiTokenDxe/MiTokenDxe.inf
  INF Binaries/gem/Modules/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF Binaries/gem/Modules/PrintDxe/PrintDxe.inf
# replaced by the Mu console chain below: ConPlatformDxe
# replaced by the Mu console chain below: ConSplitterDxe
# replaced by the Mu console chain below: GraphicsConsoleDxe
  INF Binaries/gem/Modules/CPRDxe/CPRDxe.inf
  INF Binaries/gem/Modules/GpiDxe/GpiDxe.inf
  INF Binaries/gem/Modules/SPI/SPI.inf
  INF Binaries/gem/Modules/SdccDxe/SdccDxe.inf
  INF Binaries/gem/Modules/FeatureEnablerDxe/FeatureEnablerDxe.inf
  INF Binaries/gem/Modules/DisplayDxe/DisplayDxe.inf
  INF Binaries/gem/Modules/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/gem/Modules/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/gem/Modules/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/gem/Modules/QcomChargerDxeLA/QcomChargerDxeLA.inf
  INF Binaries/gem/Modules/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/gem/Modules/TsensDxe/TsensDxe.inf
  INF Binaries/gem/Modules/LimitsDxe/LimitsDxe.inf
  INF Binaries/gem/Modules/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/gem/Modules/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/gem/Modules/XhciPciEmulation/XhciPciEmulation.inf
  INF Binaries/gem/Modules/XhciDxe/XhciDxe.inf
  INF Binaries/gem/Modules/UsbBusDxe/UsbBusDxe.inf
  INF Binaries/gem/Modules/UsbKbDxe/UsbKbDxe.inf
  INF Binaries/gem/Modules/UsbMassStorageDxe/UsbMassStorageDxe.inf
  INF Binaries/gem/Modules/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/gem/Modules/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/gem/Modules/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/gem/Modules/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/gem/Modules/UCDxe/UCDxe.inf
  INF Binaries/gem/Modules/RngDxe/RngDxe.inf
  INF Binaries/gem/Modules/PILDxe/PILDxe.inf
  INF Binaries/gem/Modules/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/gem/Modules/SecRSADxe/SecRSADxe.inf
  INF Binaries/gem/Modules/ASN1X509Dxe/ASN1X509Dxe.inf
  INF Binaries/gem/Modules/SPSSDxe/SPSSDxe.inf
  INF Binaries/gem/Modules/FvDxe/FvDxe.inf
  INF Binaries/gem/Modules/ParserDxe/ParserDxe.inf
  INF Binaries/gem/Modules/SerialPortDxe/SerialPortDxe.inf
!endif
