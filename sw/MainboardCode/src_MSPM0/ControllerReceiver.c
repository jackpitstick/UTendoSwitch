#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/UART.h"
#include "../../common/controller_packet_stream.h"
#include "ControllerReceiver.h"

#define CONTROLLER_TIMEOUT_MS 150u
#define RX_RING_SIZE 64u

static ControllerPacketStream incoming;
static ControllerPacket states[2];
static uint32_t last_packet_ms[2];
static uint8_t valid[2];
static uint8_t rx_ring[RX_RING_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;

void UART1_IRQHandler(void)
{
    uint32_t status = UART1->CPU_INT.IIDX; /* acknowledges the interrupt */
    if (status == 1u || status == 0x0bu) {
        while ((UART1->STAT & 0x04u) == 0u) {
            uint8_t byte = (uint8_t)UART1->RXDATA;
            uint8_t next = (uint8_t)((rx_head + 1u) & (RX_RING_SIZE - 1u));
            if (next != rx_tail) {
                rx_ring[rx_head] = byte;
                rx_head = next;
            }
        }
    }
}

void ControllerReceiver_Init(void)
{
    unsigned int id;
    UART1_Init(); /* PA8 TX, PA9 RX, 115200 8N1. */
    rx_head = 0;
    rx_tail = 0;
    UART1->CPU_INT.IMASK = 0x0401u; /* receive FIFO and receive timeout */
    NVIC->ICPR[0] = 1u << 13;
    NVIC->ISER[0] = 1u << 13; /* UART1 IRQ 13 */
    controller_packet_stream_init(&incoming);
    for (id = 0; id < 2; ++id) {
        states[id].controller_id = (uint8_t)id;
        states[id].buttons = 0;
        states[id].joystick_click = 0;
        states[id].sequence = 0;
        states[id].x = 128;
        states[id].y = 128;
        last_packet_ms[id] = 0;
        valid[id] = 0;
    }
}

void ControllerReceiver_Poll(uint32_t now_ms)
{
    ControllerPacket packet;
    unsigned int id;

    while (rx_tail != rx_head) {
        uint8_t byte = rx_ring[rx_tail];
        rx_tail = (uint8_t)((rx_tail + 1u) & (RX_RING_SIZE - 1u));
        if (controller_packet_stream_push(&incoming, byte, &packet, 0)) {
            id = packet.controller_id;
            states[id] = packet;
            last_packet_ms[id] = now_ms;
            valid[id] = 1;
        }
    }

    for (id = 0; id < 2; ++id) {
        if (valid[id] && (uint32_t)(now_ms - last_packet_ms[id]) >
                         CONTROLLER_TIMEOUT_MS) {
            valid[id] = 0;
            states[id].buttons = 0;
            states[id].joystick_click = 0;
            states[id].x = 128;
            states[id].y = 128;
        }
    }
}

const ControllerPacket *ControllerReceiver_State(uint8_t id)
{
    return id < 2u ? &states[id] : 0;
}

uint8_t ControllerReceiver_Valid(uint8_t id)
{
    return id < 2u ? valid[id] : 0;
}
