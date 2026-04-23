#include "mock_transport.h"

static uint32_t pdu_count;

uint32_t mock_transport_pdu_count(void) { return pdu_count; }

void mock_transport_reset(void) { pdu_count = 0; }

bool mock_transport_send_pdu(void *user_data, const uint8_t pdu[],
			     const int size)
{
	(void)user_data;
	(void)pdu;
	(void)size;
	pdu_count++;
	return true;
}

bool mock_transport_is_ready(void *user_data)
{
	(void)user_data;
	return true;
}
