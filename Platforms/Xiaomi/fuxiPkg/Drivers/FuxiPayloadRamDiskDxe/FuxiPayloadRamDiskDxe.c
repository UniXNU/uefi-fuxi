// SPDX-License-Identifier: BSD-2-Clause-Patent
// Fallback publisher for an uncompressed raw FAT payload placed immediately
// after the UEFI FD in RAM. When an embedded UNXNFAT1 payload is active
// (via the 0xA70FF000 UNXNRDK1 mailbox or UNXNFAT1 header), UniXNURamDiskDxe
// handles decompression and block publication instead.

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/BlockIo.h>
#include <Protocol/DevicePath.h>

#define FUXI_RAM_BLOCK_SIZE   512
#define FUXI_MAX_PAYLOAD_SIZE 0x0FCFF000ULL
#define FUXI_RD_MAILBOX_ADDR  0xA70FF000ULL
#define FUXI_RD_MAILBOX_MAGIC 0x314B44524E584E55ULL
#define FUXI_PACKED_MAGIC     0x315441464E584E55ULL

#pragma pack(1)
typedef struct {
  VENDOR_DEVICE_PATH          Vendor;
  EFI_DEVICE_PATH_PROTOCOL    End;
} FUXI_PAYLOAD_DEVICE_PATH;
#pragma pack()

STATIC FUXI_PAYLOAD_DEVICE_PATH  mDevicePath = {
  {
    { HARDWARE_DEVICE_PATH, HW_VENDOR_DP, { (UINT8)sizeof (VENDOR_DEVICE_PATH), (UINT8)(sizeof (VENDOR_DEVICE_PATH) >> 8) } },
    { 0x6F9D8B31, 0x4E2C, 0x4F7A, { 0x91, 0x35, 0x7E, 0xB2, 0x19, 0xA4, 0x0C, 0x58 } }
  },
  { END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { sizeof (EFI_DEVICE_PATH_PROTOCOL), 0 } }
};

STATIC UINT8               *mPayloadBase;
STATIC EFI_BLOCK_IO_MEDIA  mMedia;

STATIC
EFI_STATUS
EFIAPI
PayloadReset (
  IN EFI_BLOCK_IO_PROTOCOL  *This,
  IN BOOLEAN                ExtendedVerification
  )
{
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
PayloadRead (
  IN  EFI_BLOCK_IO_PROTOCOL  *This,
  IN  UINT32                 MediaId,
  IN  EFI_LBA                Lba,
  IN  UINTN                  BufferSize,
  OUT VOID                   *Buffer
  )
{
  if (Buffer == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  if (MediaId != mMedia.MediaId) {
    return EFI_MEDIA_CHANGED;
  }
  if ((BufferSize % FUXI_RAM_BLOCK_SIZE) != 0) {
    return EFI_BAD_BUFFER_SIZE;
  }
  if ((Lba > mMedia.LastBlock) || ((BufferSize / FUXI_RAM_BLOCK_SIZE) > (mMedia.LastBlock + 1 - Lba))) {
    return EFI_INVALID_PARAMETER;
  }

  CopyMem (Buffer, mPayloadBase + (UINTN)Lba * FUXI_RAM_BLOCK_SIZE, BufferSize);
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
PayloadWrite (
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
PayloadFlush (
  IN EFI_BLOCK_IO_PROTOCOL  *This
  )
{
  return EFI_SUCCESS;
}

STATIC EFI_BLOCK_IO_PROTOCOL  mBlockIo = {
  EFI_BLOCK_IO_PROTOCOL_REVISION,
  &mMedia,
  PayloadReset,
  PayloadRead,
  PayloadWrite,
  PayloadFlush
};

EFI_STATUS
EFIAPI
FuxiPayloadRamDiskDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  CONST UINT64  *Mailbox;
  UINT64        BaseAddress;
  UINT8         *Base;
  UINT16        BytesPerSector;
  UINT32        TotalSectors;
  UINT64        TotalBytes;
  EFI_HANDLE    Handle;
  EFI_STATUS    Status;

  Mailbox = (CONST UINT64 *)(UINTN)FUXI_RD_MAILBOX_ADDR;
  if ((Mailbox[0] == FUXI_RD_MAILBOX_MAGIC) && (Mailbox[1] != 0) && (Mailbox[2] >= 24)) {
    DEBUG ((DEBUG_INFO, "FUXIPAYLOAD: embedded UNXNFAT1 mailbox active, deferring to UniXNURamDiskDxe\n"));
    return EFI_SUCCESS;
  }

  BaseAddress = FixedPcdGet64 (PcdFdBaseAddress) + (UINT64)FixedPcdGet32 (PcdFdSize);
  Base        = (UINT8 *)(UINTN)BaseAddress;

  if (ReadUnaligned64 ((CONST UINT64 *)Base) == FUXI_PACKED_MAGIC) {
    DEBUG ((DEBUG_INFO, "FUXIPAYLOAD: UNXNFAT1 payload at 0x%lx, deferring to UniXNURamDiskDxe\n", BaseAddress));
    return EFI_SUCCESS;
  }

  if (((Base[0] != 0xEB) && (Base[0] != 0xE9)) || (Base[510] != 0x55) || (Base[511] != 0xAA)) {
    DEBUG ((DEBUG_WARN, "FUXIPAYLOAD: no FAT signature at 0x%lx\n", BaseAddress));
    return EFI_SUCCESS;
  }

  BytesPerSector = ReadUnaligned16 ((CONST UINT16 *)(Base + 11));
  TotalSectors   = ReadUnaligned16 ((CONST UINT16 *)(Base + 19));
  if (TotalSectors == 0) {
    TotalSectors = ReadUnaligned32 ((CONST UINT32 *)(Base + 32));
  }

  TotalBytes = (UINT64)TotalSectors * BytesPerSector;
  if ((BytesPerSector != FUXI_RAM_BLOCK_SIZE) || (TotalSectors == 0) || (TotalBytes > FUXI_MAX_PAYLOAD_SIZE)) {
    DEBUG ((DEBUG_ERROR, "FUXIPAYLOAD: invalid FAT geometry bytes=%u sectors=%u\n", BytesPerSector, TotalSectors));
    return EFI_SUCCESS;
  }

  mPayloadBase            = Base;
  mMedia.MediaId          = 1;
  mMedia.RemovableMedia   = FALSE;
  mMedia.MediaPresent     = TRUE;
  mMedia.LogicalPartition = FALSE;
  mMedia.ReadOnly         = TRUE;
  mMedia.WriteCaching     = FALSE;
  mMedia.BlockSize        = FUXI_RAM_BLOCK_SIZE;
  mMedia.IoAlign          = 1;
  mMedia.LastBlock        = (EFI_LBA)TotalSectors - 1;

  Handle = NULL;
  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEfiDevicePathProtocolGuid,
                  &mDevicePath,
                  &gEfiBlockIoProtocolGuid,
                  &mBlockIo,
                  NULL
                  );
  DEBUG ((DEBUG_ERROR, "FUXIPAYLOAD: published FAT block device at 0x%lx (%lu bytes): %r\n", BaseAddress, TotalBytes, Status));
  return EFI_SUCCESS;
}
