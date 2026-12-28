/**
  Copyright (c) 2011-2012, ARM Limited. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Base.h>
#include "../MemoryMapLib/GemMemoryMap.h"
#include <Library/PlatformSecLib.h>
#include <Library/ArmSmmuDetachLib.h>
extern UINT64 gSecEntryArg0;

VOID
PlatformInitialize ()
{
  // gem: the memory map is now a static table (reference build);
  // there is no runtime preparation step.
  (VOID)gSecEntryArg0;

  // Set MDP SIDs
  CONST UINT16 MdpStreams[] = { 0x1C00, 0x1C01, 0x1C03, 0x1C04, 0x2801, 0x2C01 };

  // gem bring-up: the first geometry-fixed SEC boot stopped right after
  // stage 0 ("00 00000000") and never painted stage 1.  That puts the stall
  // between SecBand(0)/SecHold(2) and SecBand(1), where the only work is
  // ArmSmmuDetach below.  Bypass it for this diagnostic build to see whether
  // the rest of SEC can proceed; restore it once the SMMU base/sequence has
  // been verified against the stock UEFI driver.
  (VOID)MdpStreams;
}
