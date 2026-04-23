#include "cfdp_core.h"
#include "test_filestore.h"
#include "test_transport.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * The modular checksum walks the file in 32-bit big-endian words and
 * packs the final 1-3 trailing bytes into the MSBs of a last word.
 * A file size that is not a multiple of four exercises that tail path;
 * if it regressed (off-by-one, wrong byte order in the tail, missing
 * chunk boundary) the sender-produced checksum would disagree with
 * what the receiver recomputes after reassembly, and python-cfdp would
 * reject the EOF PDU with a File checksum fault. File size is also
 * larger than one segment (FILE_SEGMENT_BUFFER_SIZE = 4098) so both
 * segment boundary handling and checksum tail handling are exercised.
 */
#define SOURCE_PATH "test/files/generated/checksum_non_aligned.bin"
#define SOURCE_SIZE 8191
#define TARGET_PATH "test/test_checksum_non_aligned/target/received.bin"

static bool generate_source_file(void)
{
	mkdir("test/files/generated", 0755);
	FILE *f = fopen(SOURCE_PATH, "wb");
	if (!f) {
		return false;
	}
	for (unsigned i = 0; i < SOURCE_SIZE; ++i) {
		/* 1..255, never zero — isolates the checksum path from the
		 * strncpy null-byte corruption fixed in a separate branch. */
		unsigned char byte = (unsigned char)((i % 255) + 1);
		if (fwrite(&byte, 1, 1, f) != 1) {
			fclose(f);
			return false;
		}
	}
	fclose(f);
	return true;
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

static int compare_files(const char *a, const char *b)
{
	FILE *fa = fopen(a, "rb");
	FILE *fb = fopen(b, "rb");
	if (!fa || !fb) {
		if (fa)
			fclose(fa);
		if (fb)
			fclose(fb);
		return -1;
	}
	int result = 0, ca, cb;
	while (1) {
		ca = fgetc(fa);
		cb = fgetc(fb);
		if (ca != cb) {
			result = 1;
			break;
		}
		if (ca == EOF)
			break;
	}
	fclose(fa);
	fclose(fb);
	return result;
}

static int error_count;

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
	error_count++;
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
		printf("FAIL: could not generate %s\n", SOURCE_PATH);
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

	if (error_count != 0) {
		printf("FAIL: sender reported %d error(s)\n", error_count);
		return -1;
	}

	if (!file_exists(TARGET_PATH)) {
		printf("FAIL: receiver did not produce %s\n", TARGET_PATH);
		return -1;
	}

	if (compare_files(SOURCE_PATH, TARGET_PATH) != 0) {
		printf("FAIL: received content does not match source\n");
		return -1;
	}

	printf("OK: %d-byte non-4-aligned file round-tripped with correct "
	       "modular checksum\n",
	       SOURCE_SIZE);
	return 0;
}
