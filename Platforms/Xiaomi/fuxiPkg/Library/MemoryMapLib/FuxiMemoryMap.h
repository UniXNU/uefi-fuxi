// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef FUXI_MEMORY_MAP_H
#define FUXI_MEMORY_MAP_H

// SEC calls this before constructing the MMU tables and resource HOBs.
VOID FuxiPrepareMemoryMap (IN CONST VOID *Fdt);

#endif
