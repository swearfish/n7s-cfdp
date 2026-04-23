#include "mock_filestore.h"
#include <string.h>

/*
 * Virtual filestore that reports a configurable file size and serves
 * read requests from a deterministic byte pattern (offset & 0xff) without
 * touching disk. Write/delete/listing are unused by the stack-overflow
 * test and stubbed to succeed.
 */

static uint64_t virtual_size;

void mock_filestore_set_size(uint64_t size) { virtual_size = size; }

uint64_t mock_filestore_get_file_size(void *user_data, const char *filepath)
{
	(void)user_data;
	(void)filepath;
	return virtual_size;
}

bool mock_filestore_read(void *user_data, const char *filepath,
			 uint32_t offset, char *data, const uint32_t length)
{
	(void)user_data;
	(void)filepath;
	for (uint32_t i = 0; i < length; ++i) {
		data[i] = (char)((offset + i) & 0xff);
	}
	return true;
}

bool mock_filestore_write(void *user_data, const char *filepath,
			  uint32_t offset, const uint8_t *data,
			  const uint32_t length)
{
	(void)user_data;
	(void)filepath;
	(void)offset;
	(void)data;
	(void)length;
	return true;
}

bool mock_filestore_delete(void *user_data, const char *filepath)
{
	(void)user_data;
	(void)filepath;
	return true;
}

bool mock_filestore_dump_directory_listing(void *user_data, const char *dirpath,
					   uint8_t *listing_data,
					   uint32_t length)
{
	(void)user_data;
	(void)dirpath;
	if (length > 0) {
		listing_data[0] = '\0';
	}
	return true;
}
