#include "cfdp_core.h"
#include "test_filestore.h"
#include "test_transport.h"
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#define SOURCE_PATH "test/files/generated/oversized.bin"
#define OVERSIZED_FILE_SIZE ((off_t)UINT32_MAX + 1024) /* 4 GB + 1 KB */
#define TARGET_PATH "test/test_send_oversized_file/target/received.bin"

static bool generate_source_file(void)
{
	mkdir("test/files/generated", 0755);
	int fd = open(SOURCE_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0644);
	if (fd < 0) {
		return false;
	}
	int rc = ftruncate(fd, OVERSIZED_FILE_SIZE);
	close(fd);
	return rc == 0;
}

static bool file_exists(const char *path)
{
	FILE *f = fopen(path, "r");
	if (!f) {
		return false;
	}
	fclose(f);
	return true;
}

static unsigned filestore_error_count;

void indication_callback(struct cfdp_core *core,
			 const enum IndicationType indication_type,
			 const struct transaction_id transaction_id)
{
	printf("cfdp indication type=%d source_entity_id = %d seq_number = "
	       "%d\n",
	       indication_type, transaction_id.source_entity_id,
	       transaction_id.seq_number);
}

void error_callback(struct cfdp_core *core, const enum ErrorType error_type,
		    const uint32_t error_code)
{
	printf("cfdp error type=%d error_code = %d\n", error_type, error_code);
	if (error_type == FILESTORE_ERROR) {
		filestore_error_count++;
	}
}

bool test_timer_restart(void *user_data, const uint32_t timeout,
			void expired(struct receiver_timer *))
{
	return true;
}

bool test_timer_stop(void *user_data) { return true; }

int main(int argc, char *argv[])
{
	if (!generate_source_file()) {
		printf("FAIL: could not generate sparse file %s (size %lld)\n",
		       SOURCE_PATH, (long long)OVERSIZED_FILE_SIZE);
		return -1;
	}

	CFDP_DATA_BUFFER(cfdp_data_buffer);

	struct filestore_cfg filestore = {
	    .filestore_data = NULL,
	    .filestore_delete_file = test_delete_file,
	    .filestore_get_file_size = test_filestore_get_file_size,
	    .filestore_read = test_filestore_read_file,
	    .filestore_write = test_filestore_write_to_file,
	};

	struct transport transport = {
	    .transport_data = NULL,
	    .transport_send_pdu = test_transport_send_pdu,
	    .transport_is_ready = test_transport_is_ready,
	};

	struct receiver_timer timer = {
	    .timer_data = NULL,
	    .timer_restart = test_timer_restart,
	    .timer_stop = test_timer_stop,
	};

	struct cfdp_core core;
	cfdp_core_init(&core, &filestore, &transport, 6, CHECKSUM_TYPE_MODULAR,
		       &timer, 30, cfdp_data_buffer);
	cfdp_core_register_indication_callback(&core, indication_callback);
	cfdp_core_register_error_callback(&core, error_callback);
	test_transport_init_and_bind(&core);

	cfdp_core_put(&core, 13, SOURCE_PATH, "received.bin", 0, NULL);

	while (!cfdp_core_is_done(&core)) {
		usleep(1000 * 100);
	}

	sleep(1);
	test_transport_close();

	if (filestore_error_count == 0) {
		printf("FAIL: expected FILESTORE_ERROR, got none\n");
		return -1;
	}

	if (file_exists(TARGET_PATH)) {
		printf("FAIL: receiver produced an output file for a "
		       "rejected transfer\n");
		return -1;
	}

	printf("OK: sender rejected oversized file (%lld bytes) with "
	       "FILESTORE_ERROR (count=%u)\n",
	       (long long)OVERSIZED_FILE_SIZE, filestore_error_count);
	return 0;
}
