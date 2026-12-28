/** @file
  gem payload discovery probe (diagnostic, temporary).

  Prints the entry-argument FDT address, the /chosen properties, the 0xA70FF000
  mailbox and the packed payload header facts to the UEFI console (which is the
  boot framebuffer, since gem has no serial console), then halts so the screen
  keeps the text for a photo.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtLib.h>
#include <Library/HobLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/Decompress.h>
#include <Protocol/SimpleTextOut.h>

#define GEM_MAILBOX_ADDR    0xA70FF000ULL
#define GEM_PACKED_HEADER   24U

STATIC EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL  *mOut;

STATIC
VOID
Print (
  IN CONST CHAR16  *Format,
  ...
  )
{
  VA_LIST  Marker;
  CHAR16   Buffer[300];

  if (mOut == NULL) {
    return;
  }

  VA_START (Marker, Format);
  UnicodeVSPrint (Buffer, sizeof (Buffer), Format, Marker);
  VA_END (Marker);
  mOut->OutputString (mOut, Buffer);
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
  EFI_HOB_GUID_TYPE        *Hob;
  UINT64                   Dtb;
  VOID                     *Fdt;
  CHAR8                    Text[80];
  INT32                    Len;
  CONST VOID               *Value;
  INT32                    Chosen;
  INT32                    PropOffset;
  INT32                    PropLen;
  INT32                    Index;
  CONST FDT_PROPERTY       *Prop;
  CONST CHAR8              *Name;
  CONST UINT64             *Mailbox;
  CONST UINT8              *Raw;
  UINT64                   Start;
  UINT64                   End;
  EFI_DECOMPRESS_PROTOCOL  *Decompress;
  EFI_STATUS               Status;
  UINT32                   DestBytes;
  UINT32                   ScratchBytes;

  mOut = gST->ConOut;
  if (mOut == NULL) {
    UINTN       Count;
    EFI_HANDLE  *Handles;

    Count   = 0;
    Handles = NULL;
    if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleTextOutProtocolGuid, NULL, &Count, &Handles)) && (Count > 0)) {
      gBS->HandleProtocol (Handles[0], &gEfiSimpleTextOutProtocolGuid, (VOID **)&mOut);
      FreePool (Handles);
    }
  }

  Print (L"=== GEMPROBE payload ===\r\n");

  Hob = GetFirstGuidHob (&gSiliciumEntryArgHobGuid);
  if (Hob == NULL) {
    Print (L"no entry-arg HOB\r\n");
    CpuDeadLoop ();
  }

  Dtb = ReadUnaligned64 ((CONST UINT64 *)GET_GUID_HOB_DATA (Hob));
  Print (L"dtb=0x%lx hob=%u\r\n", Dtb, (UINT32)GET_GUID_HOB_DATA_SIZE (Hob));

  if ((Dtb == 0) || ((Dtb & 3) != 0) || (FdtCheckHeader ((VOID *)(UINTN)Dtb) != 0)) {
    Print (L"FdtCheckHeader failed\r\n");
    CpuDeadLoop ();
  }

  Fdt = (VOID *)(UINTN)Dtb;
  Print (L"fdt ok total=%u ver=%u\r\n", (UINT32)FdtTotalSize (Fdt), (UINT32)FdtVersion (Fdt));

  Len   = 0;
  Value = FdtGetProp (Fdt, 0, "model", &Len);
  if (Value != NULL) {
    CopyAscii (Text, sizeof (Text), Value, (UINTN)Len);
    Print (L"model=%a\r\n", Text);
  }

  Len   = 0;
  Value = FdtGetProp (Fdt, 0, "compatible", &Len);
  if (Value != NULL) {
    CopyAscii (Text, sizeof (Text), Value, (UINTN)Len);
    Print (L"compat=%a\r\n", Text);
  }

  Chosen = FdtPathOffset (Fdt, "/chosen");
  if (Chosen < 0) {
    Print (L"no /chosen node\r\n");
  } else {
    Print (L"/chosen off=0x%x:\r\n", Chosen);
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
          Print (L" %a len=4 val=0x%x\r\n", Name, Fdt32ToCpu (ReadUnaligned32 (Prop->Data)));
        } else if (PropLen == 8) {
          Print (L" %a len=8 val=0x%lx\r\n", Name, Fdt64ToCpu (ReadUnaligned64 (Prop->Data)));
        } else if ((PropLen > 0) && (PropLen <= 16)) {
          Print (L" %a len=%d ", Name, PropLen);
          for (Index = 0; Index < PropLen; Index++) {
            Print (L"%02x", Prop->Data[Index]);
          }

          Print (L"\r\n");
        } else {
          CopyAscii (Text, sizeof (Text), (CONST UINT8 *)Prop->Data, (UINTN)((PropLen > 0) ? PropLen : 0));
          Print (L" %a len=%d text=%a\r\n", Name, PropLen, Text);
        }
      }

      PropOffset = FdtNextPropertyOffset (Fdt, PropOffset);
    }
  }

  Mailbox = (CONST UINT64 *)(UINTN)GEM_MAILBOX_ADDR;
  Print (L"mbox: 0x%lx 0x%lx 0x%lx\r\n", Mailbox[0], Mailbox[1], Mailbox[2]);

  Start = 0;
  End   = 0;
  Raw   = NULL;
  if (Chosen >= 0) {
    Len   = 0;
    Value = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &Len);
    if (Value != NULL) {
      Start = ReadCell (Value, Len);
      Print (L"initrd-start len=%d 0x%lx\r\n", Len, Start);
    } else {
      Print (L"no linux,initrd-start\r\n");
    }

    Len   = 0;
    Value = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &Len);
    if (Value != NULL) {
      End = ReadCell (Value, Len);
      Print (L"initrd-end len=%d 0x%lx\r\n", Len, End);
    } else {
      Print (L"no linux,initrd-end\r\n");
    }
  }

  if ((Start != 0) && (End > Start)) {
    Print (L"initrd size=0x%lx\r\n", End - Start);
    Raw = (CONST UINT8 *)(UINTN)Start;
    Print (L"bytes@start: ");
    for (Index = 0; Index < 16; Index++) {
      Print (L"%02x", Raw[Index]);
    }

    Print (L"\r\n");
    if (CompareMem ((CONST VOID *)Start, "UNXNFAT1", 8) == 0) {
      Print (
        L"UNXNFAT1 logical=0x%lx chunk=%u count=%u\r\n",
        ReadUnaligned64 ((CONST UINT64 *)(Raw + 8)),
        ReadUnaligned32 ((CONST UINT32 *)(Raw + 16)),
        ReadUnaligned32 ((CONST UINT32 *)(Raw + 20))
        );
    } else {
      Print (L"not UNXNFAT1\r\n");
    }
  }

  Status = gBS->LocateProtocol (&gEfiDecompressProtocolGuid, NULL, (VOID **)&Decompress);
  Print (L"decompress=%r\r\n", Status);
  if (!EFI_ERROR (Status) && (Raw != NULL) && (CompareMem ((CONST VOID *)Start, "UNXNFAT1", 8) == 0)) {
    UINT32  Count;
    UINT32  Off;
    UINT32  CLen;

    Count = ReadUnaligned32 ((CONST UINT32 *)(Raw + 20));
    if (Count > 0) {
      Off          = ReadUnaligned32 ((CONST UINT32 *)(Raw + GEM_PACKED_HEADER));
      CLen         = ReadUnaligned32 ((CONST UINT32 *)(Raw + GEM_PACKED_HEADER + 4));
      DestBytes    = 0;
      ScratchBytes = 0;
      Status       = Decompress->GetInfo (Decompress, (VOID *)(Raw + Off), CLen, &DestBytes, &ScratchBytes);
      Print (L"chunk0 off=%u len=%u info=%r dest=%u scr=%u\r\n", Off, CLen, Status, DestBytes, ScratchBytes);
    }
  }

  Print (L"=== end ===\r\n");
  CpuDeadLoop ();
  return EFI_SUCCESS;
}
