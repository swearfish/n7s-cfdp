#include "cfdp_core.h"
#include "mock_filestore.h"
#include "mock_transport.h"
#include <stdio.h>
#include <unistd.h>

/*
 * Target file size is chosen well above the pre-fix crash threshold.
 * Before the recursion->iteration fix, the sender recursed once per
 * segment; main-thread stack exhausted after ~30 K segments (~125 MB
 * transferred on an 8 MB macOS stack). 150 MB is safely past that
 * point without being so large that the test takes noticeable time.
 */
#define VIRTUAL_FILE_SIZE ((uint64_t)150 * 1024 * 1024)
#define MIN_EXPECTED_PDUS 30000

void indication_callback(struct cfdp_core *core,
			 const enum IndicationType indication_type,
			 const struct transaction_id transaction_id)
{
	(void)core;
	(void)indication_type;
	(void)transaction_id;
}

void error_callback(struct cfdp_core *core, const enum ErrorType error_type,
		    const uint32_t error_code)
{
	(void)core;
	printf("cfdp error type=%d error_code = %d\n", error_type, error_code);
}

bool mock_timer_restart(void *user_data, const uint32_t timeout,
			void expired(struct receiver_timer *))
{
	(void)user_data;
	(void)timeout;
	(void)expired;
	return true;
}

bool mock_timer_stop(void *user_data)
{
	(void)user_data;
	return true;
}

int main(int argc, char *argv[])
{
	(void)argc;
	(void)argv;

	mock_filestore_set_size(VIRTUAL_FILE_SIZE);
	mock_transport_reset();

	CFDP_DATA_BUFFER(cfdp_data_buffer);

	struct filestore_cfg filestore = {
	    .filestore_data = NULL,
	    .filestore_delete_file = mock_filestore_delete,
	    .filestore_get_file_size = mock_filestore_get_file_size,
	    .filestore_read = mock_filestore_read,
	    .filestore_write = mock_filestore_write,
	    .filestore_dump_directory_listing =
		mock_filestore_dump_directory_listing,
	};

	struct transport transport = {
	    .transport_data = NULL,
	    .transport_send_pdu = mock_transport_send_pdu,
	    .transport_is_ready = mock_transport_is_ready,
	};

	struct receiver_timer timer = {
	    .timer_data = NULL,
	    .timer_restart = mock_timer_restart,
	    .timer_stop = mock_timer_stop,
	};

	struct cfdp_core core;
	cfdp_core_init(&core, &filestore, &transport, 6, CHECKSUM_TYPE_MODULAR,
		       &timer, 30, cfdp_data_buffer);
	cfdp_core_register_indication_callback(&core, indication_callback);
	cfdp_core_register_error_callback(&core, error_callback);

	cfdp_core_put(&core, 13, "mock://virtual_big_file", "received.bin", 0,
		      NULL);

	while (!cfdp_core_is_done(&core)) {
		usleep(1000);
	}

	uint32_t sent = mock_transport_pdu_count();
	printf("PDUs sent: %u\n", sent);

	if (sent < MIN_EXPECTED_PDUS) {
		printf("FAIL: sent only %u PDUs, expected at least %u\n", sent,
		       MIN_EXPECTED_PDUS);
		return -1;
	}

	printf("OK: sender completed %llu byte transfer via state machine "
	       "without stack overflow (%u PDUs)\n",
	       (unsigned long long)VIRTUAL_FILE_SIZE, sent);
	return 0;
}
