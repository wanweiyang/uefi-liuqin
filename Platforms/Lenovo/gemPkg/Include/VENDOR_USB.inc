# gem: minimal vendor subset for the USB device-mode stack.
# The full vendor set asserts in CoreDispatcher (EFI_NOT_FOUND), so only the pieces the
# USB function path needs are included here. Add one at a time when something is missing.

# --- platform services the vendor drivers sit on ---
  INF Binaries/gem/Modules/ChipInfo/ChipInfo.inf
  INF Binaries/gem/Modules/PlatformInfoDxeDriver/PlatformInfoDxeDriver.inf
  INF Binaries/gem/Modules/EnvDxe/EnvDxe.inf
  INF Binaries/gem/Modules/DALSys/DALSys.inf
  INF Binaries/gem/Modules/HWIODxeDriver/HWIODxeDriver.inf
  INF Binaries/gem/Modules/SmemDxe/SmemDxe.inf
  INF Binaries/gem/Modules/RpmhDxe/RpmhDxe.inf
  INF Binaries/gem/Modules/ClockDxe/ClockDxe.inf
  INF Binaries/gem/Modules/PmicDxe/PmicDxe.inf
  INF Binaries/gem/Modules/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/gem/Modules/GlinkDxe/GlinkDxe.inf
  INF Binaries/gem/Modules/IPCCDxe/IPCCDxe.inf
  INF Binaries/gem/Modules/NpaDxe/NpaDxe.inf
  INF Binaries/gem/Modules/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/gem/Modules/ULogDxe/ULogDxe.inf
  INF Binaries/gem/Modules/ScmDxeLA/ScmDxeLA.inf
  INF Binaries/gem/Modules/TzDxeLA/TzDxeLA.inf
  INF Binaries/gem/Modules/ShmBridgeDxe/ShmBridgeDxe.inf
  INF Binaries/gem/Modules/QcomWDogDxe/QcomWDogDxe.inf
  INF Binaries/gem/Modules/SPMI/SPMI.inf
  INF Binaries/gem/Modules/GpiDxe/GpiDxe.inf
  INF Binaries/gem/Modules/I2C/I2C.inf
  INF Binaries/gem/Modules/DALTLMM/DALTLMM.inf
  INF Binaries/gem/Modules/TsensDxe/TsensDxe.inf
  INF Binaries/gem/Modules/HALIOMMU/HALIOMMU.inf

# --- the USB function stack itself ---
  INF Binaries/gem/Modules/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/gem/Modules/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/gem/Modules/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/gem/Modules/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/gem/Modules/UsbInitDxe/UsbInitDxe.inf

# --- display chain: GOP + text console so BDS and the boot manager can draw ---
  INF Binaries/gem/Modules/DisplayDxe/DisplayDxe.inf
  INF Binaries/gem/Modules/FontDxe/FontDxe.inf
  INF Binaries/gem/Modules/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
  INF Binaries/gem/Modules/ConPlatformDxe/ConPlatformDxe.inf
  INF Binaries/gem/Modules/ConSplitterDxe/ConSplitterDxe.inf
  INF Binaries/gem/Modules/EnglishDxe/EnglishDxe.inf
  INF Binaries/gem/Modules/PrintDxe/PrintDxe.inf
  INF Binaries/gem/Modules/FeatureEnablerDxe/FeatureEnablerDxe.inf
