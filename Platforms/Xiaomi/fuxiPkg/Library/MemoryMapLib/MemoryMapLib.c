// SPDX-License-Identifier: BSD-2-Clause-Patent
// Xiaomi 13 (fuxi, SM8550): dynamic FDT-driven memory map with static 8/12/16 GiB fallbacks.
// Preserves ABL display framebuffer (0xB8000000), BootShim (0xA8000000), UEFI FD (0xA8001000),
// UNXNRDK1 mailbox page (0xA70FF000), and HyperOS 3 carveouts.
#include <Library/MemoryMapLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/FdtLib.h>
#include "FuxiMemoryMap.h"

#if (defined(FUXI_8GB_MEMORY_MAP) + defined(FUXI_12GB_MEMORY_MAP) + defined(FUXI_16GB_MEMORY_MAP)) > 1
#error "Select at most one of FUXI_8GB_MEMORY_MAP, FUXI_12GB_MEMORY_MAP, or FUXI_16GB_MEMORY_MAP"
#endif

// Per-SKU static fallback extents and hardware SEA hole ceilings (default 12 GiB):
//   8 GiB:  bank 1 low 0x880000000..0x8BB300000, bank 1 high 0x8C0000000..0x9FA000000
//   12 GiB: bank 1 low 0x880000000..0x8B9D00000, bank 1 high 0x8C0000000..0xAC0200000 (verified 8 GiB + 2 MiB)
//   16 GiB: bank 1 low 0x880000000..0x8B8700000, bank 1 high 0x8C0000000..0xBFA000000
#if defined(FUXI_16GB_MEMORY_MAP)
#define FUXI_BANK1_LOW_SIZE   0x38700000ULL
#define FUXI_BANK1_HIGH_SIZE  0x33A000000ULL
#elif defined(FUXI_8GB_MEMORY_MAP)
#define FUXI_BANK1_LOW_SIZE   0x3B300000ULL
#define FUXI_BANK1_HIGH_SIZE  0x13A000000ULL
#else
#define FUXI_BANK1_LOW_SIZE   0x39D00000ULL
#define FUXI_BANK1_HIGH_SIZE  0x200200000ULL
#endif

#ifndef FUXI_RD_MAILBOX_ADDR
#define FUXI_RD_MAILBOX_ADDR  0xA70FF000ULL
#endif

#define FUXI_RANGE_LIMIT      MAX_ARM_MEMORY_REGION_DESCRIPTOR_COUNT
#define FUXI_PAGE_MASK        0xFFFULL
// Reserve the top 96 MiB of the high DRAM bank to cover size-only dynamic
// reservations (mem_dump_region 52 MiB + demura_heap_region 40 MiB + debug_kinfo_region 4 KiB).
#define FUXI_HIGH_TAIL_GUARD  0x06000000ULL

STATIC EFI_MEMORY_REGION_DESCRIPTOR mFuxiRegions[] = {
  // Name, physical base, size, HOB policy, resource, capabilities, EFI type, ARM attributes
  {"IPC_ROUTER_TOP",                  0x00400000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"SECURITY CONTROL",                0x00780000, 0x00007000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"QUP",                             0x00800000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"PRNG_CFG_PRNG",                   0x010C0000, 0x0000C000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"CRYPTO0 CRYPTO",                  0x01DC0000, 0x00040000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"CORE_TOP_CSR",                    0x01F00000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"PERIPH_SS",                       0x08800000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"USB",                             0x0A600000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"AOSS",                            0x0B000000, 0x04000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"TLMM",                            0x0F000000, 0x01000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"IMEM Base",                       0x14680000, 0x0002A000, NoHob, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IMEM Cookie Base",                0x146AA000, 0x00016000, AddDev, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"SMMU",                            0x15000000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"APSS_HM",                         0x17000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"NOMAP",                           0x80000000, 0x01200000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"RSRV0",                           0x81200000, 0x00800000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"XBL DT",                          0x81A00000, 0x00040000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"XBL Ramdump",                     0x81A40000, 0x001C0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"AOP",                             0x81C00000, 0x000A0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"aop_config_merged_region",        0x81CA0000, 0x00044000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"UEFI Log",                        0x81CE4000, 0x00010000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"SMEM",                            0x81D00000, 0x00200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"adsp_mhi_region",                 0x81F00000, 0x00020000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"global_sync_region",              0x82600000, 0x00100000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tz_stat_region",                  0x82700000, 0x00100000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"RSRV1",                           0x86E00000, 0x02A00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  // PIL Reserved spans 0x89800000..0xA3080000 (covers adspslpi_region@9ea00000 + 0x4680000).
  {"PIL Reserved",                    0x89800000, 0x19880000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Display Demura",                  0xA3080000, 0x02500000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"RSRV2",                           0xA5580000, 0x00B80000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"DBI Dump",                        0xA6100000, 0x00F00000, NoHob, MMAP_IO, INITIALIZED, Conv, UNCACHED_UNBUFFERED_XN},
  {"ramoops",                         0xA7000000, 0x000FF000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Payload Mailbox",                 0xA70FF000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"ramoops hi",                      0xA7100000, 0x00300000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"UEFI FD Reserved",                0xA7400000, 0x00200000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"CPU Vectors",                     0xA7600000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"Info Blk",                        0xA7601000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"MMU PageTables",                  0xA7602000, 0x00003000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Log Buffer",                      0xA7605000, 0x00008000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"UEFI Stack",                      0xA760D000, 0x00040000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"SEC Heap",                        0xA764D000, 0x0008C000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Sched Heap",                      0xA76D9000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FV Region",                       0xA7AD9000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"UEFI RESV",                       0xA7ED9000, 0x00127000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"BootShim",                        0xA8000000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"UEFI FD",                         0xA8001000, 0x00300000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK},
  {"Kernel",                          0xA8301000, 0x0FCFF000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"Display Reserved",                0xB8000000, 0x02B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  {"DXE Heap",                        0xBAB00000, 0x0D1C0000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"mpss_dsm_region",                 0xD4D00000, 0x03300000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tz_reserved_region",              0xD8000000, 0x00100000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"xbl_sc_region",                   0xD8100000, 0x00040000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"cpucp_fw_region",                 0xD8140000, 0x001C0000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"qtee_region",                     0xD8300000, 0x00500000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"TZApps Reserved",                 0xD8800000, 0x08A00000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tz_tags_region",                  0xE1200000, 0x02740000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"hwfence-shmem",                   0xE6440000, 0x002DD000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"HyperOS3 VM Reserved",            0xE7CB0000, 0x17B50000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"NOMAP",                           0xFF800000, 0x00800000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  // Static fallback high DRAM banks (replaced dynamically from live ABL FDT when available).
  {"DRAM bank 1 low",                 0x880000000, FUXI_BANK1_LOW_SIZE, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM bank 1",                     0x8C0000000, FUXI_BANK1_HIGH_SIZE, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
};

STATIC_ASSERT (ARRAY_SIZE (mFuxiRegions) < MAX_ARM_MEMORY_REGION_DESCRIPTOR_COUNT,
               "MemoryPeim needs a terminating MMU descriptor");

typedef struct {
  UINT64 Base;
  UINT64 End;
} FUXI_RAM_RANGE;

STATIC EFI_MEMORY_REGION_DESCRIPTOR mPrepared[FUXI_RANGE_LIMIT];
STATIC UINTN mPreparedCount;

STATIC BOOLEAN
FuxiEnabled (
  IN CONST VOID *Fdt,
  IN INT32       Node
  )
{
  INT32 Length;
  CONST CHAR8 *Status = FdtGetProp (Fdt, Node, "status", &Length);
  return Status == NULL ||
    (Length == 3 && CompareMem (Status, "ok", 3) == 0) ||
    (Length == 5 && CompareMem (Status, "okay", 5) == 0);
}

STATIC BOOLEAN
FuxiRanges (
  IN     CONST VOID     *Fdt,
  IN     INT32           Node,
  IN OUT FUXI_RAM_RANGE *Ranges,
  IN OUT UINTN          *Count
  )
{
  INT32 Length;
  CONST UINT8 *Reg = FdtGetProp (Fdt, Node, "reg", &Length);
  if (Reg == NULL) {
    return TRUE;
  }
  if (Length < 0 || (Length % 16) != 0) {
    return FALSE;
  }
  for (INT32 At = 0; At < Length; At += 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 (Reg + At));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 (Reg + At + 8));
    if (Size == 0) {
      continue;
    }
    if (Size > MAX_UINT64 - Base || *Count == FUXI_RANGE_LIMIT) {
      return FALSE;
    }
    Ranges[(*Count)++] = (FUXI_RAM_RANGE){ Base, Base + Size };
  }
  return TRUE;
}

STATIC BOOLEAN
FuxiTwoCells (
  IN CONST VOID  *Fdt,
  IN INT32        Node,
  IN CONST CHAR8 *Name
  )
{
  INT32 Length;
  CONST VOID *Value = FdtGetProp (Fdt, Node, Name, &Length);
  return Value != NULL && Length == 4 && Fdt32ToCpu (ReadUnaligned32 (Value)) == 2;
}

STATIC BOOLEAN
FuxiCut (
  IN OUT FUXI_RAM_RANGE *Ranges,
  IN OUT UINTN          *Count,
  IN     FUXI_RAM_RANGE  Cut
  )
{
  FUXI_RAM_RANGE Out[FUXI_RANGE_LIMIT];
  UINTN Used = 0;
  if (Cut.End <= Cut.Base) {
    return TRUE;
  }
  for (UINTN I = 0; I < *Count; I++) {
    FUXI_RAM_RANGE R = Ranges[I];
    if (R.End <= Cut.Base || R.Base >= Cut.End) {
      if (Used == FUXI_RANGE_LIMIT) {
        return FALSE;
      }
      Out[Used++] = R;
    } else {
      if (R.Base < Cut.Base) {
        if (Used == FUXI_RANGE_LIMIT) {
          return FALSE;
        }
        Out[Used++] = (FUXI_RAM_RANGE){ R.Base, Cut.Base };
      }
      if (R.End > Cut.End) {
        if (Used == FUXI_RANGE_LIMIT) {
          return FALSE;
        }
        Out[Used++] = (FUXI_RAM_RANGE){ Cut.End, R.End };
      }
    }
  }
  CopyMem (Ranges, Out, Used * sizeof (*Out));
  *Count = Used;
  return TRUE;
}

STATIC BOOLEAN
FuxiAppend (
  IN     EFI_MEMORY_REGION_DESCRIPTOR  Descriptor,
  IN     UINT64                        Base,
  IN     UINT64                        End,
  IN OUT UINTN                        *Count
  )
{
  if (End <= Base) {
    return TRUE;
  }
  if ((Base | End) & FUXI_PAGE_MASK) {
    return FALSE;
  }
  if (*Count > 0) {
    EFI_MEMORY_REGION_DESCRIPTOR *Prev = &mPrepared[*Count - 1];
    if (Prev->Address + Prev->Length == Base &&
        Prev->MemoryType == Conv && Descriptor.MemoryType == Conv &&
        Prev->ResourceType == Descriptor.ResourceType &&
        Prev->ResourceAttribute == Descriptor.ResourceAttribute &&
        Prev->HobOption == Descriptor.HobOption &&
        Prev->ArmAttributes == Descriptor.ArmAttributes) {
      Prev->Length += End - Base;
      return TRUE;
    }
  }
  if (*Count >= FUXI_RANGE_LIMIT - 1) {
    return FALSE;
  }
  Descriptor.Address = Base;
  Descriptor.Length  = End - Base;
  mPrepared[(*Count)++] = Descriptor;
  return TRUE;
}

STATIC EFI_MEMORY_REGION_DESCRIPTOR
FuxiFreeDescriptor (
  VOID
  )
{
  EFI_MEMORY_REGION_DESCRIPTOR Result = {
    "FDT RAM", 0, 0, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN
  };
  return Result;
}

STATIC BOOLEAN
FuxiInitrd (
  IN  CONST VOID     *Fdt,
  OUT FUXI_RAM_RANGE *Range,
  OUT BOOLEAN        *UsingMailbox
  )
{
  *UsingMailbox = FALSE;
#if FUXI_RD_MAILBOX_ADDR != 0
  CONST UINT64 *Mailbox = (CONST UINT64 *)(UINTN)FUXI_RD_MAILBOX_ADDR;
  if (Mailbox[0] == 0x314B44524E584E55ULL && Mailbox[1] != 0 && Mailbox[2] >= 24 &&
      Mailbox[2] <= (256ULL * 1024 * 1024) && Mailbox[1] <= MAX_UINT64 - Mailbox[2] &&
      *(CONST UINT64 *)(UINTN)Mailbox[1] == 0x315441464E584E55ULL) {
    Range->Base = Mailbox[1];
    Range->End  = Mailbox[1] + Mailbox[2];
    if (Range->Base < Range->End && Range->End <= MAX_UINT64 - FUXI_PAGE_MASK) {
      *UsingMailbox = TRUE;
      return TRUE;
    }
  }
#endif
  INT32 Chosen = FdtPathOffset (Fdt, "/chosen");
  if (Chosen >= 0) {
    INT32 StartLength, EndLength;
    CONST VOID *Start = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &StartLength);
    CONST VOID *End   = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &EndLength);
    if (Start != NULL && End != NULL &&
        (StartLength == 4 || StartLength == 8) &&
        (EndLength == 4 || EndLength == 8)) {
      Range->Base = StartLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (Start)) :
        Fdt64ToCpu (ReadUnaligned64 (Start));
      Range->End = EndLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (End)) :
        Fdt64ToCpu (ReadUnaligned64 (End));
      return Range->Base < Range->End && Range->End <= MAX_UINT64 - FUXI_PAGE_MASK;
    }
  }
  return FALSE;
}

VOID
FuxiPrepareMemoryMap (
  IN CONST VOID *Fdt
  )
{
  FUXI_RAM_RANGE Free[FUXI_RANGE_LIMIT];
  FUXI_RAM_RANGE Reserved[FUXI_RANGE_LIMIT];
  FUXI_RAM_RANGE Inputs[2];
  UINTN FreeCount = 0, ReservedCount = 0, Count = 0, InputCount = 0;
  INT32 Root, Res, Node;
  BOOLEAN UsingMailbox = FALSE;

  mPreparedCount = 0;
  if (Fdt == NULL || ((UINTN)Fdt & 3) != 0 || FdtCheckHeader (Fdt) != 0) {
    return;
  }

  Root = FdtPathOffset (Fdt, "/");
  Res  = FdtPathOffset (Fdt, "/reserved-memory");
  if (Root < 0 || Res < 0 ||
      !FuxiTwoCells (Fdt, Root, "#address-cells") || !FuxiTwoCells (Fdt, Root, "#size-cells") ||
      !FuxiTwoCells (Fdt, Res, "#address-cells") || !FuxiTwoCells (Fdt, Res, "#size-cells")) {
    return;
  }

  // Collect all enabled memory nodes (handles /memory, /memory@80000000, or multiple nodes).
  for (Node = FdtFirstSubnode (Fdt, Root); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
    INT32 TypeLen;
    CONST CHAR8 *Type = FdtGetProp (Fdt, Node, "device_type", &TypeLen);
    if (Type != NULL && TypeLen >= 7 && CompareMem (Type, "memory", 7) == 0) {
      if (FuxiEnabled (Fdt, Node) && !FuxiRanges (Fdt, Node, Free, &FreeCount)) {
        return;
      }
    }
  }
  if (FreeCount == 0) {
    return;
  }

  // Validate RAM ranges within SM8550 36-bit physical address space and derive per-SKU high ceiling.
  UINT64 HighBankBytes = 0;
  UINT64 HighMaxEnd = 0;
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = Free[I].Base;
    UINT64 End  = Free[I].End;
    if (!((Base >= 0x80000000ULL && End <= 0x100000000ULL) ||
          (Base >= 0x880000000ULL && End <= 0x1000000000ULL))) {
      return;
    }
    if (Base >= 0x880000000ULL) {
      HighBankBytes += End - Base;
      if (End > HighMaxEnd) {
        HighMaxEnd = End;
      }
    }
    for (UINTN J = 0; J < I; J++) {
      if (Base < Free[J].End && End > Free[J].Base) {
        return;
      }
    }
  }
  if (HighBankBytes < 0x40000000ULL || HighMaxEnd <= 0x8C0000000ULL + FUXI_HIGH_TAIL_GUARD) {
    return;
  }

  // Derive SM8550 bank-1-low SEA hole ceiling directly from live DRAM capacity (8/12/16 GiB).
  UINT64 Bank1LowEnd;
  if (HighMaxEnd > 0xB00000000ULL) {
    Bank1LowEnd = 0x8B8700000ULL; // 16 GiB
  } else if (HighMaxEnd > 0xA00000000ULL) {
    Bank1LowEnd = 0x8B9D00000ULL; // 12 GiB
  } else {
    Bank1LowEnd = 0x8BB300000ULL; // 8 GiB
  }

  // Collect all enabled /reserved-memory subnode reg extents (including mem_dump_region,
  // demura_heap_region, debug_kinfo_region when ABL populates fixed reg properties).
  for (Node = FdtFirstSubnode (Fdt, Res); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
    if (FuxiEnabled (Fdt, Node) && !FuxiRanges (Fdt, Node, Reserved, &ReservedCount)) {
      return;
    }
  }

  // Preserve the FDT /memreserve/ block entries.
  UINT32 Total = FdtTotalSize (Fdt);
  UINT32 Offset = Fdt32ToCpu (ReadUnaligned32 ((CONST UINT8 *)Fdt + 16));
  BOOLEAN Terminated = FALSE;
  if (Total < 40 || Total > SIZE_4MB || Offset < 40 || (Offset & 7) != 0) {
    return;
  }
  while (Offset <= Total && Total - Offset >= 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset + 8));
    Offset += 16;
    if (Base == 0 && Size == 0) {
      Terminated = TRUE;
      break;
    }
    if (Size > MAX_UINT64 - Base || ReservedCount == FUXI_RANGE_LIMIT) {
      return;
    }
    Reserved[ReservedCount++] = (FUXI_RAM_RANGE){ Base, Base + Size };
  }
  if (!Terminated) {
    return;
  }

  for (UINTN I = 0; I < ReservedCount; I++) {
    if (!FuxiCut (Free, &FreeCount, Reserved[I])) {
      return;
    }
  }

  // Cut hardware-locked SM8550 & HyperOS 3 carveouts, per-SKU bank-1-low SEA ceiling,
  // and top-of-high-bank guard for size-only mem_dump/demura_heap/debug_kinfo regions.
  if (!FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ 0xD0000000ULL, 0xD0010000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ 0xD4D00000ULL, 0xE1200000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ 0xE1200000ULL, 0xE3940000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ 0xE6440000ULL, 0xE671D000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ 0xE7CB0000ULL, 0xFF800000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ 0xFF800000ULL, 0x100000000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ Bank1LowEnd, 0x8C0000000ULL }) ||
      !FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){ HighMaxEnd - FUXI_HIGH_TAIL_GUARD, HighMaxEnd }) ||
      (UINT64)(UINTN)Fdt > MAX_UINT64 - Total - FUXI_PAGE_MASK) {
    return;
  }

  if (FuxiInitrd (Fdt, &Inputs[InputCount], &UsingMailbox)) {
    InputCount++;
  }
  Inputs[InputCount++] = (FUXI_RAM_RANGE){ (UINT64)(UINTN)Fdt, (UINT64)(UINTN)Fdt + Total };

  for (UINTN I = 0; I < InputCount; I++) {
    if (!((Inputs[I].Base >= 0x80000000ULL && Inputs[I].End <= 0x100000000ULL) ||
          (Inputs[I].Base >= 0x880000000ULL && Inputs[I].End <= 0x1000000000ULL))) {
      return;
    }
    Inputs[I].Base &= ~FUXI_PAGE_MASK;
    Inputs[I].End   = (Inputs[I].End + FUXI_PAGE_MASK) & ~FUXI_PAGE_MASK;
    if (!FuxiCut (Free, &FreeCount, Inputs[I])) {
      return;
    }
  }

  for (UINTN I = 0; I < ARRAY_SIZE (mFuxiRegions); I++) {
    EFI_MEMORY_REGION_DESCRIPTOR D = mFuxiRegions[I];
    // High-bank DRAM (>= 0x880000000) is derived dynamically from live FDT Free[] below.
    if (D.Address >= 0x880000000ULL && D.MemoryType == Conv && D.ResourceType == SYS_MEM) {
      continue;
    }
    // Reclaim unused pages inside Kernel (0xA8301000..0xB8000000) only when the exact
    // embedded UNXNFAT1 payload bounds are known via the UNXNRDK1 mailbox.
    BOOLEAN Reclaim = UsingMailbox &&
      (D.Address == 0xA8301000ULL && AsciiStrCmp (D.Name, "Kernel") == 0);
    BOOLEAN ExistingFree = (D.MemoryType == Conv && D.ResourceType == SYS_MEM);
    if (!Reclaim && !ExistingFree) {
      if (!FuxiAppend (D, D.Address, D.Address + D.Length, &Count)) {
        return;
      }
      continue;
    }
    FUXI_RAM_RANGE Keep[FUXI_RANGE_LIMIT] = {{ D.Address, D.Address + D.Length }};
    UINTN KeepCount = 1;
    for (UINTN J = 0; J < FreeCount; J++) {
      UINT64 Base = MAX (D.Address, Free[J].Base);
      UINT64 End  = MIN (D.Address + D.Length, Free[J].End);
      Base = (Base + FUXI_PAGE_MASK) & ~FUXI_PAGE_MASK;
      End &= ~FUXI_PAGE_MASK;
      if (Base >= End) {
        continue;
      }
      EFI_MEMORY_REGION_DESCRIPTOR Available = ExistingFree ? D : FuxiFreeDescriptor ();
      if (!FuxiAppend (Available, Base, End, &Count) ||
          !FuxiCut (Keep, &KeepCount, (FUXI_RAM_RANGE){ Base, End })) {
        return;
      }
    }
    for (UINTN J = 0; J < KeepCount; J++) {
      EFI_MEMORY_REGION_DESCRIPTOR Held = D;
      if (ExistingFree) {
        Held.ResourceType = MEM_RES;
        Held.MemoryType   = Reserv;
        Held.HobOption    = HobOnlyNoCacheSetting;
        for (UINTN K = 0; K < InputCount; K++) {
          if (Inputs[K].Base < Keep[J].End && Inputs[K].End > Keep[J].Base) {
            Held.HobOption = AddMem;
            break;
          }
        }
      }
      if (!FuxiAppend (Held, Keep[J].Base, Keep[J].End, &Count)) {
        return;
      }
    }
  }

  // Map ABL handoff inputs (payload & FDT) if any span lies outside static descriptors.
  for (UINTN I = 0; I < InputCount; I++) {
    FUXI_RAM_RANGE Missing[FUXI_RANGE_LIMIT] = { Inputs[I] };
    UINTN MissingCount = 1;
    for (UINTN J = 0; J < Count; J++) {
      if (!FuxiCut (Missing, &MissingCount, (FUXI_RAM_RANGE){
            mPrepared[J].Address, mPrepared[J].Address + mPrepared[J].Length })) {
        return;
      }
    }
    EFI_MEMORY_REGION_DESCRIPTOR Held = {
      "ABL input", 0, 0, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN
    };
    for (UINTN J = 0; J < MissingCount; J++) {
      if (!FuxiAppend (Held, Missing[J].Base, Missing[J].End, &Count)) {
        return;
      }
    }
  }

  // Append all remaining proven-free DRAM fragments (low-bank gaps + full high bank).
  for (UINTN I = 0; I < Count; I++) {
    if (!FuxiCut (Free, &FreeCount, (FUXI_RAM_RANGE){
          mPrepared[I].Address, mPrepared[I].Address + mPrepared[I].Length })) {
      return;
    }
  }
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = (Free[I].Base + FUXI_PAGE_MASK) & ~FUXI_PAGE_MASK;
    UINT64 End  = Free[I].End & ~FUXI_PAGE_MASK;
    if (!FuxiAppend (FuxiFreeDescriptor (), Base, End, &Count)) {
      return;
    }
  }

  mPreparedCount = Count;
}

VOID
GetMemoryMap (
  OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor,
  OUT UINT8                         *MemoryDescriptorCount
  )
{
  *MemoryDescriptor      = mPreparedCount ? mPrepared : mFuxiRegions;
  *MemoryDescriptorCount = mPreparedCount ? (UINT8)mPreparedCount : (UINT8)ARRAY_SIZE (mFuxiRegions);
}
