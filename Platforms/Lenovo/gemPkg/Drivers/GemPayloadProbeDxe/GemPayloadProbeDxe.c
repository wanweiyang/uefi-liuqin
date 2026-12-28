/** @file
  gem payload discovery: publish the boot.img UNXNFAT1 payload as a read-only
  BlockIo device and print what was found to the DEBUG frame-buffer console.

  UniXNURamDiskDxe only reads /chosen linux,initrd-start/end (or the
  0xA70FF000 mailbox); on gem neither is populated, so the menu falls back to
  "no boot entry found".  This opens the payload in another way:
    1. 0xA70FF000 mailbox (magic UNXNRDK1)
    2. /chosen linux,initrd-start/end
    3. scan the Kernel window 0xA8000000+0x10000000 for a UNXNFAT1 header
  The found packed FAT is exposed through EFI_BLOCK_IO_PROTOCOL exactly like
  UniXNURamDiskDxe does, so DiskIoDxe + FAT publish \EFI\UniXNU\unixnu.toml.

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
#include <Library/SerialPortLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/BlockIo.h>
#include <Protocol/Decompress.h>
#include <Protocol/DevicePath.h>

#define GEM_MAILBOX_ADDR    0xA70FF000ULL
#define GEM_PACKED_HEADER   24U
#define GEM_PACKED_CHUNK    (1024 * 1024)
#define RAM_BLOCK_SIZE      512
#define GEM_SCAN_BASE       0xA8000000ULL
#define GEM_SCAN_SIZE       0x10000000ULL
#define GEM_MAX_PAYLOAD     (256ULL * 1024 * 1024)
#define GEM_MAX_INITRD      (512ULL * 1024 * 1024)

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


#pragma pack(1)
typedef struct {
  VENDOR_DEVICE_PATH          Vendor;
  EFI_DEVICE_PATH_PROTOCOL    End;
} RAM_BLOCK_DEVICE_PATH;
#pragma pack()

STATIC RAM_BLOCK_DEVICE_PATH  mDevicePath = {
  {
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { (UINT8)sizeof (VENDOR_DEVICE_PATH), (UINT8)(sizeof (VENDOR_DEVICE_PATH) >> 8) } },
    { 0xB3C3A7E1, 0x2D14, 0x4F55, { 0x9A, 0x47, 0x6C, 0x31, 0xA2, 0x6E, 0x57, 0xC9 } }
  },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 } }
};

STATIC UINT8                    *mRamBase;
STATIC EFI_BLOCK_IO_MEDIA       mMedia;
STATIC EFI_DECOMPRESS_PROTOCOL  *mDecompress;
STATIC UINTN                    mSourceBytes;
STATIC UINT64                   mLogicalBytes;
STATIC UINT32                   mChunkCount;
STATIC UINT8                    *mChunkCache;
STATIC VOID                     *mScratch;
STATIC UINT32                   mScratchBytes;
STATIC UINT32                   mCachedChunk = MAX_UINT32;

STATIC
EFI_STATUS
ReadPackedChunk (
  IN UINT32  Index
  )
{
  EFI_STATUS  Status;
  UINT32      Offset;
  UINT32      Length;
  UINT32      DestinationBytes;
  UINT32      ScratchBytes;
  UINT32      Expected;

  if (Index == mCachedChunk) {
    return EFI_SUCCESS;
  }

  if (Index >= mChunkCount) {
    return EFI_INVALID_PARAMETER;
  }

  Offset = ReadUnaligned32 ((CONST UINT32 *)(mRamBase + GEM_PACKED_HEADER + Index * 8));
  Length = ReadUnaligned32 ((CONST UINT32 *)(mRamBase + GEM_PACKED_HEADER + Index * 8 + 4));
  if ((Offset < GEM_PACKED_HEADER + mChunkCount * 8) || (Length < 8) || ((UINT64)Offset + Length > mSourceBytes)) {
    return EFI_COMPROMISED_DATA;
  }

  Status = mDecompress->GetInfo (mDecompress, mRamBase + Offset, Length, &DestinationBytes, &ScratchBytes);
  Expected = (UINT32)MIN ((UINT64)GEM_PACKED_CHUNK, mLogicalBytes - (UINT64)Index * GEM_PACKED_CHUNK);
  if (EFI_ERROR (Status) || (DestinationBytes != Expected)) {
    return EFI_COMPROMISED_DATA;
  }

  if (ScratchBytes > mScratchBytes) {
    if (mScratch != NULL) {
      FreePool (mScratch);
    }

    mScratch      = AllocatePool (ScratchBytes);
    mScratchBytes = (mScratch == NULL) ? 0 : ScratchBytes;
    if (mScratch == NULL) {
      return EFI_OUT_OF_RESOURCES;
    }
  }

  Status = mDecompress->Decompress (mDecompress, mRamBase + Offset, Length, mChunkCache, DestinationBytes, mScratch, ScratchBytes);
  if (!EFI_ERROR (Status)) {
    mCachedChunk = Index;
  }

  return Status;
}

STATIC
EFI_STATUS
EFIAPI
RamBlockReset (
  IN EFI_BLOCK_IO_PROTOCOL  *This,
  IN BOOLEAN                ExtendedVerification
  )
{
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
RamBlockRead (
  IN  EFI_BLOCK_IO_PROTOCOL  *This,
  IN  UINT32                 MediaId,
  IN  EFI_LBA                Lba,
  IN  UINTN                  BufferSize,
  OUT VOID                   *Buffer
  )
{
  UINT64      Position;
  UINTN       Copied;
  EFI_STATUS  Status;

  if (Buffer == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (MediaId != mMedia.MediaId) {
    return EFI_MEDIA_CHANGED;
  }

  if ((BufferSize % RAM_BLOCK_SIZE) != 0) {
    return EFI_BAD_BUFFER_SIZE;
  }

  if ((Lba > mMedia.LastBlock) || ((BufferSize / RAM_BLOCK_SIZE) > (mMedia.LastBlock + 1 - Lba))) {
    return EFI_INVALID_PARAMETER;
  }

  if (mDecompress == NULL) {
    return EFI_NOT_READY;
  }

  Position = Lba * RAM_BLOCK_SIZE;
  Copied   = 0;
  while (Copied < BufferSize) {
    UINT32  Index = (UINT32)(Position / GEM_PACKED_CHUNK);
    UINTN   Offset = (UINTN)(Position % GEM_PACKED_CHUNK);
    UINTN   Bytes = MIN (BufferSize - Copied, GEM_PACKED_CHUNK - Offset);

    Status = ReadPackedChunk (Index);
    if (EFI_ERROR (Status)) {
      return Status;
    }

    CopyMem ((UINT8 *)Buffer + Copied, mChunkCache + Offset, Bytes);
    Copied   += Bytes;
    Position += Bytes;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
RamBlockWrite (
  IN EFI_BLOCK_IO_PROTOCOL  *This,
  IN UINT32                 MediaId,
  IN EFI_LBA                Lba,
  IN UINTN                  BufferSize,
  IN VOID                   *Buffer
  )
{
  return EFI_WRITE_PROTECTED;
}

STATIC
EFI_STATUS
EFIAPI
RamBlockFlush (
  IN EFI_BLOCK_IO_PROTOCOL  *This
  )
{
  return EFI_SUCCESS;
}

STATIC EFI_BLOCK_IO_PROTOCOL  mBlockIo = {
  EFI_BLOCK_IO_PROTOCOL_REVISION,
  &mMedia,
  RamBlockReset,
  RamBlockRead,
  RamBlockWrite,
  RamBlockFlush
};

//
// Validate a packed UNXNFAT1 header at Addr and return the source byte span.
//
STATIC
BOOLEAN
CheckPackedAt (
  IN  UINT64  Addr,
  IN  UINT64  Bound,
  OUT UINT64  *Span
  )
{
  CONST UINT8  *Raw = (CONST UINT8 *)(UINTN)Addr;
  UINT64       Logical;
  UINT32       Chunk;
  UINT32       Count;
  UINT64       End;
  UINT32       Index;
  UINT32       Offset;
  UINT32       Length;

  if (CompareMem (Raw, "UNXNFAT1", 8) != 0) {
    return FALSE;
  }

  Logical = ReadUnaligned64 ((CONST UINT64 *)(Raw + 8));
  Chunk   = ReadUnaligned32 ((CONST UINT32 *)(Raw + 16));
  Count   = ReadUnaligned32 ((CONST UINT32 *)(Raw + 20));
  if ((Chunk != GEM_PACKED_CHUNK) || (Logical == 0) || (Logical > (1024ULL * 1024 * 1024)) ||
      ((Logical % RAM_BLOCK_SIZE) != 0) ||
      (Count != (Logical + GEM_PACKED_CHUNK - 1) / GEM_PACKED_CHUNK))
  {
    return FALSE;
  }

  End = GEM_PACKED_HEADER + (UINT64)Count * 8;
  for (Index = 0; Index < Count; Index++) {
    Offset = ReadUnaligned32 ((CONST UINT32 *)(Raw + GEM_PACKED_HEADER + Index * 8));
    Length = ReadUnaligned32 ((CONST UINT32 *)(Raw + GEM_PACKED_HEADER + Index * 8 + 4));
    if ((Offset < GEM_PACKED_HEADER + (UINT64)Count * 8) || (Length < 8) ||
        ((UINT64)Offset + Length > GEM_MAX_PAYLOAD) || (Addr + Offset + Length > Bound))
    {
      return FALSE;
    }

    if ((UINT64)Offset + Length > End) {
      End = (UINT64)Offset + Length;
    }
  }

  *Span = End;
  return TRUE;
}

#define GEM_MAGIC_LE  0x315441464E584E55ULL   // "UNXNFAT1" little-endian

STATIC
UINT64
FindPackedIn (
  IN UINT64  RegionStart,
  IN UINT64  RegionEnd
  )
{
  UINT64  Addr;
  UINT64  Span;

  if ((RegionEnd <= RegionStart) || (RegionEnd - RegionStart < GEM_PACKED_HEADER)) {
    return 0;
  }

  for (Addr = RegionStart; Addr + GEM_PACKED_HEADER <= RegionEnd; Addr += 4) {
    if ((ReadUnaligned64 ((CONST UINT64 *)(UINTN)Addr) == GEM_MAGIC_LE) && CheckPackedAt (Addr, RegionEnd, &Span)) {
      return Addr;
    }
  }

  return 0;
}

STATIC
EFI_STATUS
PublishPayload (
  IN UINT64  Start,
  IN UINT64  Span
  )
{
  EFI_STATUS  Status;
  EFI_HANDLE  Handle;

  mRamBase     = (UINT8 *)(UINTN)Start;
  mSourceBytes = (UINTN)Span;
  mLogicalBytes = ReadUnaligned64 ((CONST UINT64 *)(mRamBase + 8));
  mChunkCount  = ReadUnaligned32 ((CONST UINT32 *)(mRamBase + 20));

  Status = gBS->LocateProtocol (&gEfiDecompressProtocolGuid, NULL, (VOID **)&mDecompress);
  Out ("decompress=%r\n", Status);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  mChunkCache = AllocatePool (GEM_PACKED_CHUNK);
  if (mChunkCache == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = ReadPackedChunk (0);
  Out ("chunk0=%r\n", Status);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  mMedia.MediaId          = 1;
  mMedia.RemovableMedia   = FALSE;
  mMedia.MediaPresent     = TRUE;
  mMedia.LogicalPartition = FALSE;
  mMedia.ReadOnly         = TRUE;
  mMedia.WriteCaching     = FALSE;
  mMedia.BlockSize        = RAM_BLOCK_SIZE;
  mMedia.IoAlign          = 1;
  mMedia.LastBlock        = mLogicalBytes / RAM_BLOCK_SIZE - 1;

  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEfiDevicePathProtocolGuid,
                  &mDevicePath,
                  &gEfiBlockIoProtocolGuid,
                  &mBlockIo,
                  NULL
                  );
  Out ("blockio=%r lastblk=0x%lx\n", Status, (UINT64)mMedia.LastBlock);
  return Status;
}

EFI_STATUS
EFIAPI
GemPayloadProbeDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_HOB_GUID_TYPE  *Hob;
  UINT64             Dtb;
  VOID               *Fdt;
  INT32              Len;
  CONST VOID         *Value;
  INT32              Chosen;
  CONST UINT64       *Mailbox;
  UINT64             Start;
  UINT64             End;
  UINT64             Addr;
  UINT64             Span;
  BOOLEAN            FdtOk;
  CONST CHAR8        *Source;
  EFI_STATUS         Status;

  SerialPortWrite ((UINT8 *)"\f", 1);
  Out ("=== GEMPROBE v2 ===\n");

  Fdt    = NULL;
  FdtOk  = FALSE;
  Chosen = -1;

  Hob = GetFirstGuidHob (&gSiliciumEntryArgHobGuid);
  if (Hob != NULL) {
    Dtb = ReadUnaligned64 ((CONST UINT64 *)GET_GUID_HOB_DATA (Hob));
    Out ("dtb=0x%lx\n", Dtb);
    if ((Dtb != 0) && ((Dtb & 3) == 0) && (FdtCheckHeader ((VOID *)(UINTN)Dtb) == 0)) {
      Fdt   = (VOID *)(UINTN)Dtb;
      FdtOk = TRUE;
      Out ("fdt ok total=%u\n", (UINT32)FdtTotalSize (Fdt));
    } else {
      Out ("fdt check failed\n");
    }
  } else {
    Out ("no entry-arg HOB\n");
  }

  Start  = 0;
  End    = 0;
  Source = "none";

  // 1. mailbox
  Mailbox = (CONST UINT64 *)(UINTN)GEM_MAILBOX_ADDR;
  Out ("mbox=0x%lx 0x%lx 0x%lx\n", Mailbox[0], Mailbox[1], Mailbox[2]);
  if ((Mailbox[0] == 0x314B44524E584E55ULL) && (Mailbox[1] != 0) && (Mailbox[2] >= GEM_PACKED_HEADER) &&
      (Mailbox[2] <= GEM_MAX_PAYLOAD) && (CompareMem ((CONST VOID *)(UINTN)Mailbox[1], "UNXNFAT1", 8) == 0))
  {
    Start  = Mailbox[1];
    End    = Mailbox[1] + Mailbox[2];
    Source = "mbox";
  }

  // 2. /chosen
  if (FdtOk) {
    Chosen = FdtPathOffset (Fdt, "/chosen");
    if (Chosen >= 0) {
      Len   = 0;
      Value = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &Len);
      if ((Value != NULL) && ((Len == 4) || (Len == 8))) {
        Start = ReadCell (Value, Len);
      }

      Len   = 0;
      Value = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &Len);
      if ((Value != NULL) && ((Len == 4) || (Len == 8))) {
        End = ReadCell (Value, Len);
      }

      Out ("chosen initrd=0x%lx..0x%lx\n", Start, End);
      if ((Start != 0) && (End > Start) && (End - Start <= GEM_MAX_INITRD)) {
        UINT64  Hit = FindPackedIn (Start, End);

        if (Hit != 0) {
          Out ("found UNXNFAT1 in initrd at 0x%lx\n", Hit);
          Start  = Hit;
          Source = "chosen";
        } else {
          Out ("no UNXNFAT1 in chosen initrd\n");
          Start = 0;
          End   = 0;
        }
      } else {
        Out ("chosen range unusable\n");
        Start = 0;
        End   = 0;
      }
    }
  }

  // 3. scan the Kernel window
  if (Start == 0) {
    for (Addr = GEM_SCAN_BASE; Addr + GEM_PACKED_HEADER < GEM_SCAN_BASE + GEM_SCAN_SIZE; Addr += 0x1000) {
      if (CheckPackedAt (Addr, GEM_SCAN_BASE + GEM_SCAN_SIZE, &Span)) {
        Start  = Addr;
        End    = Addr + Span;
        Source = "scan";
        break;
      }
    }
  }

  if (Start == 0) {
    Out ("PAYLOAD NOT FOUND\n");
    CpuDeadLoop ();
  }

  Out ("payload=%a 0x%lx..0x%lx\n", Source, Start, End);

  Status = PublishPayload (Start, End - Start);
  Out ("publish=%r\n", Status);

  if (EFI_ERROR (Status)) {
    CpuDeadLoop ();
  }

  Out ("=== continue boot ===\n");
  return EFI_SUCCESS;
}
