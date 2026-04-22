#ifndef FILE_SIZE_H
#define FILE_SIZE_H

#include <stdint.h>

/*
 * Integer type used to store a file's size and a transfer offset in the
 * transaction state. Width defaults to uint32_t, matching the 32-bit ACN
 * encoding of FileSize in dataview.asn / dataview.acn. Define
 * CFDP_LARGE_FILE_SUPPORT=1 at build time to widen to uint64_t; the
 * end-to-end large-file path only works once dataview.asn/.acn are
 * regenerated with 64-bit FileSize encoding (requires asn1scc).
 */

#if defined(CFDP_LARGE_FILE_SUPPORT) && CFDP_LARGE_FILE_SUPPORT
typedef uint64_t cfdp_file_size_t;
#define CFDP_FILE_SIZE_MAX UINT64_MAX
#else
typedef uint32_t cfdp_file_size_t;
#define CFDP_FILE_SIZE_MAX UINT32_MAX
#endif

#endif
