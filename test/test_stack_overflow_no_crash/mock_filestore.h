#ifndef MOCK_FILESTORE_H
#define MOCK_FILESTORE_H

#include <stdbool.h>
#include <stdint.h>

void mock_filestore_set_size(uint64_t size);

uint64_t mock_filestore_get_file_size(void *user_data, const char *filepath);
bool mock_filestore_read(void *user_data, const char *filepath,
			 uint32_t offset, char *data, const uint32_t length);
bool mock_filestore_write(void *user_data, const char *filepath,
			  uint32_t offset, const uint8_t *data,
			  const uint32_t length);
bool mock_filestore_delete(void *user_data, const char *filepath);
bool mock_filestore_dump_directory_listing(void *user_data, const char *dirpath,
					   uint8_t *listing_data,
					   uint32_t length);

#endif
