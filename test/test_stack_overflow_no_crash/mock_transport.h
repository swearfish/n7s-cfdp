#ifndef MOCK_TRANSPORT_H
#define MOCK_TRANSPORT_H

#include <stdbool.h>
#include <stdint.h>

uint32_t mock_transport_pdu_count(void);
void mock_transport_reset(void);
bool mock_transport_send_pdu(void *user_data, const uint8_t pdu[],
			     const int size);
bool mock_transport_is_ready(void *user_data);

#endif
