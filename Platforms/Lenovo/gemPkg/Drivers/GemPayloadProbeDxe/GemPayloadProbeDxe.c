/** @file
  gem payload discovery probe (diagnostic, temporary).

  Writes plain ASCII to the DEBUG frame-buffer console (SiliciumPkg
  FrameBufferSerialPortLib, the same renderer the UEFI DEBUG log uses), clears
  the screen first, prints the entry-argument FDT facts, the /chosen properties,
  the 0xA70FF000 mailbox and a scan of the Kernel window for the UNXNFAT1
  payload, then halts so the screen keeps the text.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtLib.h>
#include <Library/HobLib.h>
#include <Library/PrintLib.h>
#include <Library/SerialPortLib.h>
#include <Library/UefiBootServicesTableLib.h>

#define GEM_MAILBOX_ADDR    0xA70FF000ULL
#define GEM_PACKED_HEADER   24U
#define GEM_SCAN_BASE       0xA8000000ULL
#define GEM_SCAN_SIZE       0x10000000ULL

STATIC
VOID
Out (
  IN CONST CHAR8  *Format,
  ...
  )
{
  VA_LIST  Marker;
  CHAR8    Buffer[300];

  VA_START (Marker, Format);
  AsciiVSPrint (Buffer, sizeof (Buffer), Format, Marker);
  VA_END (Marker);
  SerialPortWrite ((UINT8 *)Buffer, AsciiStrLen (Buffer));
}

STATIC
VOID
CopyAscii (
  OUT CHAR8        *Dst,
  IN  UINTN        DstSize,
  IN  CONST UINT8  *Src,
  IN  UINTN        SrcLen
  )
{
  UINTN  Index;

  for (Index = 0; (Index + 1 < DstSize) && (Index < SrcLen); Index++) {
    UINT8  C = Src[Index];
    if (C == 0) {
      break;
    }

    Dst[Index] = ((C >= 0x20) && (C < 0x7F)) ? (CHAR8)C : '.';
  }

  Dst[Index] = 0;
}

STATIC
UINT64
ReadCell (
  IN CONST VOID  *Value,
  IN INT32        Len
  )
{
  if (Len == 8) {
    return Fdt64ToCpu (ReadUnaligned64 (Value));
  }

  return (UINT64)Fdt32ToCpu (ReadUnaligned32 (Value));
}

EFI_STATUS
EFIAPI
GemPayloadProbeDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_HOB_GUID_TYPE   *Hob;
  UINT64              Dtb;
  VOID                *Fdt;
  CHAR8               Text[80];
  INT32               Len;
  CONST VOID          *Value;
  INT32               Chosen;
  INT32               PropOffset;
  INT32               PropLen;
  INT32               Index;
  CONST FDT_PROPERTY  *Prop;
  CONST CHAR8         *Name;
  CONST UINT64        *Mailbox;
  UINT64              Start;
  UINT64              End;
  UINT64              Addr;
  UINT32              Found;

  SerialPortWrite ((UINT8 *)"\f", 1);
  Out ("=== GEMPROBE payload ===\n");

  Hob = GetFirstGuidHob (&gSiliciumEntryArgHobGuid);
  if (Hob == NULL) {
    Out ("no entry-arg HOB\n");
    CpuDeadLoop ();
  }

  Dtb = ReadUnaligned64 ((CONST UINT64 *)GET_GUID_HOB_DATA (Hob));
  Out ("dtb=0x%lx hob=%u\n", Dtb, (UINT32)GET_GUID_HOB_DATA_SIZE (Hob));

  if ((Dtb == 0) || ((Dtb & 3) != 0) || (FdtCheckHeader ((VOID *)(UINTN)Dtb) != 0)) {
    Out ("FdtCheckHeader failed, first8=%02x%02x%02x%02x%02x%02x%02x%02x\n",
      ((CONST UINT8 *)(UINTN)Dtb)[0], ((CONST UINT8 *)(UINTN)Dtb)[1], ((CONST UINT8 *)(UINTN)Dtb)[2], ((CONST UINT8 *)(UINTN)Dtb)[3],
      ((CONST UINT8 *)(UINTN)Dtb)[4], ((CONST UINT8 *)(UINTN)Dtb)[5], ((CONST UINT8 *)(UINTN)Dtb)[6], ((CONST UINT8 *)(UINTN)Dtb)[7]);
    CpuDeadLoop ();
  }

  Fdt = (VOID *)(UINTN)Dtb;
  Out ("fdt ok total=%u ver=%u\n", (UINT32)FdtTotalSize (Fdt), (UINT32)FdtVersion (Fdt));

  Len   = 0;
  Value = FdtGetProp (Fdt, 0, "model", &Len);
  if (Value != NULL) {
    CopyAscii (Text, sizeof (Text), Value, (UINTN)Len);
    Out ("model=%a\n", Text);
  }

  Len   = 0;
  Value = FdtGetProp (Fdt, 0, "compatible", &Len);
  if (Value != NULL) {
    CopyAscii (Text, sizeof (Text), Value, (UINTN)Len);
    Out ("compat=%a\n", Text);
  }

  Chosen = FdtPathOffset (Fdt, "/chosen");
  if (Chosen < 0) {
    Out ("no /chosen node\n");
  } else {
    Out ("/chosen off=0x%x:\n", Chosen);
    PropOffset = FdtFirstPropertyOffset (Fdt, Chosen);
    while (PropOffset >= 0) {
      PropLen = 0;
      Prop    = FdtGetPropertyByOffset (Fdt, PropOffset, &PropLen);
      if (Prop != NULL) {
        Name = FdtGetString (Fdt, (INT32)Fdt32ToCpu (Prop->NameOffset), NULL);
        if (Name == NULL) {
          Name = "?";
        }

        if (PropLen == 4) {
          Out ("%a len=4 val=0x%x\n", Name, Fdt32ToCpu (ReadUnaligned32 (Prop->Data)));
        } else if (PropLen == 8) {
          Out ("%a len=8 val=0x%lx\n", Name, Fdt64ToCpu (ReadUnaligned64 (Prop->Data)));
        } else if ((PropLen > 0) && (PropLen <= 16)) {
          Out ("%a len=%u ", Name, PropLen);
          for (Index = 0; Index < PropLen; Index++) {
            Out ("%02x", Prop->Data[Index]);
          }

          Out ("\n");
        } else {
          CopyAscii (Text, sizeof (Text), (CONST UINT8 *)Prop->Data, (UINTN)((PropLen > 0) ? PropLen : 0));
          Out ("%a len=%u text=%a\n", Name, PropLen, Text);
        }
      }

      PropOffset = FdtNextPropertyOffset (Fdt, PropOffset);
    }
  }

  Mailbox = (CONST UINT64 *)(UINTN)GEM_MAILBOX_ADDR;
  Out ("mbox: 0x%lx 0x%lx 0x%lx\n", Mailbox[0], Mailbox[1], Mailbox[2]);

  Start = 0;
  End   = 0;
  if (Chosen >= 0) {
    Len   = 0;
    Value = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &Len);
    if (Value != NULL) {
      Start = ReadCell (Value, Len);
      Out ("initrd-start len=%d 0x%lx\n", Len, Start);
    } else {
      Out ("no linux,initrd-start\n");
    }

    Len   = 0;
    Value = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &Len);
    if (Value != NULL) {
      End = ReadCell (Value, Len);
      Out ("initrd-end len=%d 0x%lx\n", Len, End);
    } else {
      Out ("no linux,initrd-end\n");
    }
  }

  if ((Start != 0) && (End > Start)) {
    Out ("initrd size=0x%lx\n", End - Start);
    Out ("bytes@start=%02x%02x%02x%02x%02x%02x%02x%02x\n",
      ((CONST UINT8 *)(UINTN)Start)[0], ((CONST UINT8 *)(UINTN)Start)[1],
      ((CONST UINT8 *)(UINTN)Start)[2], ((CONST UINT8 *)(UINTN)Start)[3],
      ((CONST UINT8 *)(UINTN)Start)[4], ((CONST UINT8 *)(UINTN)Start)[5],
      ((CONST UINT8 *)(UINTN)Start)[6], ((CONST UINT8 *)(UINTN)Start)[7]);
  }

  Out ("scan 0x%lx..0x%lx for UNXNFAT1:\n", GEM_SCAN_BASE, GEM_SCAN_BASE + GEM_SCAN_SIZE);
  Found = 0;
  for (Addr = GEM_SCAN_BASE; Addr + 32 <= GEM_SCAN_BASE + GEM_SCAN_SIZE; Addr += 0x1000) {
    CONST UINT8  *P = (CONST UINT8 *)(UINTN)Addr;

    if (CompareMem (P, "UNXNFAT1", 8) == 0) {
      Out ("FOUND UNXNFAT1 at 0x%lx logical=0x%lx chunk=%u count=%u\n",
        Addr,
        ReadUnaligned64 ((CONST UINT64 *)(P + 8)),
        ReadUnaligned32 ((CONST UINT32 *)(P + 16)),
        ReadUnaligned32 ((CONST UINT32 *)(P + 20))
        );
      Found++;
      if (Found >= 4) {
        break;
      }
    }
  }

  if (Found == 0) {
    Out ("no UNXNFAT1 in scan window\n");
  }

  Out ("=== end ===\n");
  CpuDeadLoop ();
  return EFI_SUCCESS;
}
