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
# gem (Lenovo ThinkBook Plus Gen 5 Tab / TB610FU, SM8475) UEFI platform package.
# SCAFFOLD 2026-12-27: derived from uefi-liuqin Platforms/Xiaomi/liuqinPkg (same SM8475 family, WaipioPkg inc).
# Changes so far: names/gem; SMBIOS Lenovo/TB610FU; framebuffer 1800x2880 (same as liuqin N81A, matches gem);
# FdtBlob/gem.dtb = stock base DTB "CapeP SoC" (vendor_boot of ZUI 17.1.079).
# TODO: gem stock UEFI memory map (MemoryMapLib), panel/touch GPIOs, Dispcc panel init for Dual Samsung wqxga,
#       key input pins, boot guard, real device verification.
[Defines]
  PLATFORM_NAME                  = gem
  PLATFORM_GUID                  = 7C1B2E52-9E4A-4C6B-9E6B-2F5A8C0D6A31
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/gemPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = gemPkg/gem.fdf
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = Mu drivers only. The previous stage's display keeps scanning out, so
  #     the boot manager is visible without any vendor hardware driver.
  # 1 = also load the stock vendor hardware drivers (SMEM, clocks, RPMh, UFS,
  #     USB, charger, ...). Their initialization currently blanks the panel.
  #
  GEM_VENDOR_HW                = 0
  DEFINE GEM_VENDOR_USB        = 0
  # Our own DWC3 device-mode CDC-ACM driver. Off by default: it currently hangs
  # the board (an MMIO read to DWC3 stalls the bus), so it needs on-device work.
  DEFINE GEM_USB_DEVICE        = 0
!ifndef GEM_BOOT_GUARD
  DEFINE GEM_BOOT_GUARD         = 0
!endif


!include WaipioPkg/WaipioPkg.dsc.inc

!if ($(USE_CUSTOM_DISPLAY_DRIVER) == 1) && ($(GEM_VENDOR_HW) == 0)
  !error The stock DisplayDxe chain needs GEM_VENDOR_HW = 1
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
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Lenovo"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"ThinkBook Plus Gen 5 Tab"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"TB610FU"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"TB610FU_ROW"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"TB610FU"

  #
  # Simple Frame Buffer
  #
  # Active size from the stock N81A panel XML (HorizontalActive 1800,
  # VerticalActive 2880). Without these the DEBUG frame-buffer log draws
  # nothing after SEC clears "Display Reserved", leaving a black screen.
  # ABL's scan-out stride is assumed equal to the width; unverified.
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|1800
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|2880
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32
  # Scale 3 gives 56 lines. The log wraps, so the screen always shows the
  # newest lines; the platform debug level is left unchanged.
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferFontScale|3
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferDelay|0


  #
  # Platform PEI
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"
!if ($(GEM_VENDOR_HW) == 0) && ($(GEM_VENDOR_USB) == 0)
  # Only skip the XBL HOBs when there are no vendor drivers at all: the vendor
  # platform drivers (SMEM/clock/PMIC/display/UFS/USB) read them.
  # Intermittent stall right after "MMU: enabled" (int-103 photos): PlatformPeim scanned the stock UEFI's leftover FD window and
  # called into its scheduler protocol. Without the stock vendor drivers nothing reads those HOBs.
  gQcomPkgTokenSpaceGuid.PcdBuildXblHobs|FALSE
!endif


[LibraryClasses]
!if $(GEM_BOOT_GUARD) == 1
  PlatformSecLib|gemPkg/Library/GemPlatformSecLib/GemPlatformSecLib.inf
!endif
  #
  # Memory Libraries
  #
  MemoryMapLib|gemPkg/Library/MemoryMapLib/MemoryMapLib.inf
!if $(GEM_VENDOR_HW) == 0
!if $(GEM_BOOT_GUARD) == 0
  PlatformSecLib|gemPkg/Library/PlatformSecLib/PlatformSecLib.inf
!endif
!endif

  #
  # QCOM Libraries
  #
  ConfigurationMapLib|gemPkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf

[Components]


!if $(GEM_BOOT_GUARD) == 1
  gemPkg/Drivers/GemBootGuardDxe/GemBootGuardDxe.inf
!endif
  #
  # ACPI Tables
  #
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  gemPkg/Drivers/GemDisplayDepexDxe/GemDisplayDepexDxe.inf
  gemPkg/Drivers/GemGopLogDxe/GemGopLogDxe.inf
  gemPkg/Drivers/GemDxeProbeDxe/GemDxeProbeDxe.inf
  gemPkg/Drivers/GemIntfProbeDxe/GemIntfProbeDxe.inf
# BISECT-OFF GemDispccDxe
# BISECT-OFF GemConsoleDxe
!if $(GEM_USB_DEVICE) == 1
  gemPkg/Drivers/GemUsbDeviceDxe/GemUsbDeviceDxe.inf
!endif
  gemPkg/Drivers/GemBootMemoryDxe/GemBootMemoryDxe.inf
  UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  gemPkg/Drivers/GemKeyInputDxe/GemKeyInputDxe.inf
  DarwinBootPkg/Driver/DarwinBoot.inf

[LibraryClasses]
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf
  FdtLib|MdePkg/Library/BaseFdtLib/BaseFdtLib.inf

#
# Build options for this board.
# clang's format / incompatible-pointer diagnostics fire on EDK2's own unchanged
# BasePrintLib and DevicePathToText code; relax that class here rather than patching
# shared MdePkg sources.
#
[BuildOptions]
  *_CLANGPDB_AARCH64_CC_FLAGS = -Wno-format -Wno-incompatible-pointer-types

