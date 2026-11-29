#ifndef UTENDO_CONTROLLER_RECEIVER_H
#define UTENDO_CONTROLLER_RECEIVER_H

#include <stdint.h>
#include "../../common/controller_packet.h"

/* Call Poll frequently with a monotonically increasing millisecond count.
 * A controller becomes invalid and its buttons release after 150 ms silence.
 */
void ControllerReceiver_Init(void);
void ControllerReceiver_Poll(uint32_t now_ms);
const ControllerPacket *ControllerReceiver_State(uint8_t id);
uint8_t ControllerReceiver_Valid(uint8_t id);

#endif
