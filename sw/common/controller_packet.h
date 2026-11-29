#ifndef UTENDO_CONTROLLER_PACKET_H
#define UTENDO_CONTROLLER_PACKET_H

#include <stddef.h>
#include <stdint.h>

/* One packet is one controller state sample. The same seven bytes are the
 * payload of one binary WebSocket message or one UART record. UART receivers
 * search for the two sync bytes and accept a record only when its CRC passes.
 *
 * Byte 0: 0xA5 (sync)
 * Byte 1: 0x5A (sync)
 * Byte 2: bits 0..3 buttons, bit 4 joystick click, bit 5 controller ID,
 *         bits 6..7 reserved (zero)
 * Byte 3: sequence number, incremented for every sample, wraps at 255
 * Byte 4: joystick X, unsigned 0..255 (about 128 at center)
 * Byte 5: joystick Y, unsigned 0..255 (about 128 at center)
 * Byte 6: CRC-8/ATM of bytes 0..5 (polynomial 0x07, init 0)
 *
 * A button bit is 1 while pressed. Multiple button bits may be set together.
 * The receiver should also time out old controller states independently.
 */
#define CONTROLLER_PACKET_SIZE 7u
#define CONTROLLER_BUTTON_UP    0x01u
#define CONTROLLER_BUTTON_DOWN  0x02u
#define CONTROLLER_BUTTON_RIGHT 0x04u
#define CONTROLLER_BUTTON_LEFT  0x08u

typedef struct {
    uint8_t controller_id;  /* 0 or 1 */
    uint8_t buttons;        /* low four bits */
    uint8_t joystick_click; /* 0 or 1 */
    uint8_t sequence;
    uint8_t x;
    uint8_t y;
} ControllerPacket;

/* Convert a 12-bit ADC result to the 8-bit value used on the wire. */
static inline uint8_t ctrl_12to8(uint16_t raw)
{
    return raw > 4095u ? 255u : (uint8_t)(raw >> 4);
}

static inline uint8_t ctrl_packet_crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0;
    size_t i;
    unsigned int bit;

    for (i = 0; i < len; ++i) {
        crc ^= data[i];
        for (bit = 0; bit < 8u; ++bit) {
            crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0x07u)
                                : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

/* Returns 1 on success, 0 for invalid arguments or out-of-range fields. */
static inline int ctrl_pack(const ControllerPacket *packet,
                                           uint8_t out[CONTROLLER_PACKET_SIZE])
{
    if (packet == NULL || out == NULL || packet->controller_id > 1u ||
        packet->buttons > 0x0fu || packet->joystick_click > 1u) {
        return 0;
    }

    out[0] = 0xa5u;
    out[1] = 0x5au;
    out[2] = (uint8_t)(packet->buttons |
                       (packet->joystick_click << 4) |
                       (packet->controller_id << 5));
    out[3] = packet->sequence;
    out[4] = packet->x;
    out[5] = packet->y;
    out[6] = ctrl_packet_crc8(out, CONTROLLER_PACKET_SIZE - 1u);
    return 1;
}

/* len must be exactly seven. Returns 1 only for a valid complete packet. */
static inline int ctrl_unpack(const uint8_t *data, size_t len,
                                           ControllerPacket *packet)
{
    if (data == NULL || packet == NULL || len != CONTROLLER_PACKET_SIZE ||
        data[0] != 0xa5u || data[1] != 0x5au || (data[2] & 0xc0u) != 0u ||
        ctrl_packet_crc8(data, CONTROLLER_PACKET_SIZE - 1u) != data[6]) {
        return 0;
    }

    packet->buttons = data[2] & 0x0fu;
    packet->joystick_click = (data[2] >> 4) & 1u;
    packet->controller_id = (data[2] >> 5) & 1u;
    packet->sequence = data[3];
    packet->x = data[4];
    packet->y = data[5];
    return 1;
}

#endif
