#include "test_filestore.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Unit test for test_filestore_write_to_file. The sender-side state
 * machine happens to emit file segments in ascending offset order so
 * the receive-side filestore bug (fopen mode "a" — append-only, where
 * fseek is ignored for writes) happens to be invisible in the
 * existing integration tests. This test calls the filestore function
 * directly with descending offsets and asserts each chunk landed at
 * the offset it was given.
 *
 * Pre-fix (append mode): every fwrite goes to EOF. With writes in the
 * order (offset=200, 100, 0) each of length 100, the file ends up as
 * [segment@200, segment@100, segment@0] — same bytes, wrong order.
 * Post-fix (r+b with w+b fallback) the writes seek and overwrite.
 */

#define TARGET_PATH "test/files/generated/out_of_order_write.bin"
#define SEG_LEN 100
#define TOTAL_LEN 300

int main(int argc, char *argv[])
{
	(void)argc;
	(void)argv;

	mkdir("test/files/generated", 0755);
	remove(TARGET_PATH);

	uint8_t expected[TOTAL_LEN];
	for (unsigned i = 0; i < TOTAL_LEN; ++i) {
		expected[i] = (uint8_t)(i & 0xff);
	}

	struct {
		uint32_t offset;
	} order[] = {{200}, {100}, {0}};

	for (unsigned k = 0; k < 3; ++k) {
		uint32_t off = order[k].offset;
		if (!test_filestore_write_to_file(NULL, TARGET_PATH, off,
						  expected + off, SEG_LEN)) {
			printf("FAIL: write at offset %u failed\n", off);
			return -1;
		}
	}

	FILE *f = fopen(TARGET_PATH, "rb");
	if (!f) {
		printf("FAIL: cannot reopen %s\n", TARGET_PATH);
		return -1;
	}
	uint8_t actual[TOTAL_LEN];
	size_t read = fread(actual, 1, TOTAL_LEN + 1, f);
	fclose(f);

	if (read != TOTAL_LEN) {
		printf("FAIL: expected %d bytes back, got %zu\n", TOTAL_LEN,
		       read);
		return -1;
	}

	if (memcmp(actual, expected, TOTAL_LEN) != 0) {
		printf("FAIL: bytes do not match the offsets they were "
		       "written at.\n");
		unsigned first_diff = 0;
		for (; first_diff < TOTAL_LEN; ++first_diff) {
			if (actual[first_diff] != expected[first_diff])
				break;
		}
		printf("  first difference at byte %u: expected 0x%02x got "
		       "0x%02x\n",
		       first_diff, expected[first_diff], actual[first_diff]);
		return -1;
	}

	printf("OK: 3 out-of-order writes (offsets 200, 100, 0) each landed "
	       "at the requested offset\n");
	return 0;
}
