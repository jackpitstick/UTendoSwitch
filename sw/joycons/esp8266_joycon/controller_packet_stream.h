#ifndef UTENDO_CONTROLLER_PACKET_STREAM_H
#define UTENDO_CONTROLLER_PACKET_STREAM_H

#include "controller_packet.h"

/* Fixed-size byte-stream parser for either MSPM0 UART or ESP8266 Serial.
 * A complete, validated packet is returned once per call to push().
 */
typedef struct {
    uint8_t bytes[CONTROLLER_PACKET_SIZE];
    uint8_t count;
} ControllerPacketStream;

static inline void controller_packet_stream_init(ControllerPacketStream *stream)
{
    stream->count = 0;
}

static inline int controller_packet_stream_push(ControllerPacketStream *stream,
                                                uint8_t byte,
                                                ControllerPacket *packet,
                                                uint8_t raw[CONTROLLER_PACKET_SIZE])
{
    unsigned int i;

    stream->bytes[stream->count++] = byte;
    if (stream->count < CONTROLLER_PACKET_SIZE) {
        return 0;
    }
    if (ctrl_unpack(stream->bytes, CONTROLLER_PACKET_SIZE, packet)) {
        if (raw != NULL) {
            for (i = 0; i < CONTROLLER_PACKET_SIZE; ++i) {
                raw[i] = stream->bytes[i];
            }
        }
        stream->count = 0;
        return 1;
    }

    /* Keep the last six bytes: a new sync pair may begin inside bad data. */
    for (i = 1; i < CONTROLLER_PACKET_SIZE; ++i) {
        stream->bytes[i - 1] = stream->bytes[i];
    }
    stream->count = CONTROLLER_PACKET_SIZE - 1u;
    return 0;
}

#endif
