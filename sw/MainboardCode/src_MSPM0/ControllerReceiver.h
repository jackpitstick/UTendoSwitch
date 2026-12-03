#ifndef UTENDO_CONTROLLER_RECEIVER_H
#define UTENDO_CONTROLLER_RECEIVER_H

#include <stdint.h>
#include "../../common/controller_packet.h"

/* Call Poll frequently with a monotonically increasing millisecond count.
 * A controller becomes invalid after 750 ms silence. The last decoded state
 * remains available for diagnostics; game logic must check Valid before use.
 */
void ControllerReceiver_Init(void);
void ControllerReceiver_Poll(uint32_t now_ms);
const ControllerPacket *ControllerReceiver_State(uint8_t id);
uint8_t ControllerReceiver_Valid(uint8_t id);

/* SWD watch variables for the mainboard UART receive path. */
extern volatile uint32_t ControllerReceiver_BytesSeen;
extern volatile uint32_t ControllerReceiver_RingDrops;
extern volatile uint32_t ControllerReceiver_PacketsAccepted[2];
extern volatile uint32_t ControllerReceiver_FramingErrors;
extern volatile uint32_t ControllerReceiver_Overruns;
extern volatile uint32_t ControllerReceiver_FrameCandidates;
extern volatile uint32_t ControllerReceiver_RejectedFrames;
extern volatile uint32_t ControllerReceiver_PolledBytes;

#endif
