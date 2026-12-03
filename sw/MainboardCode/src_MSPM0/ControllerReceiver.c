#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "../inc/Clock.h"
#include "../inc/LaunchPad.h"
#include "../../common/controller_packet_stream.h"
#include "ControllerReceiver.h"

#define CONTROLLER_TIMEOUT_MS 750u
#define RX_RING_SIZE 256u

static ControllerPacketStream incoming;
static ControllerPacket states[2];
static uint32_t last_packet_ms[2];
static uint8_t valid[2];
static uint8_t rx_ring[RX_RING_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
volatile uint32_t ControllerReceiver_BytesSeen;
volatile uint32_t ControllerReceiver_RingDrops;
volatile uint32_t ControllerReceiver_PacketsAccepted[2];
volatile uint32_t ControllerReceiver_FramingErrors;
volatile uint32_t ControllerReceiver_Overruns;
volatile uint32_t ControllerReceiver_FrameCandidates;
volatile uint32_t ControllerReceiver_RejectedFrames;
volatile uint32_t ControllerReceiver_PolledBytes;

/* The crossed wires connect ESP UART0 TX to PA9/UART1 RX.
 * PA8 reaches ESP UART0 RX and is unused by this one-way link. */
static void ControllerUART_Init(void)
{
    IOMUX->SECCFG.PINCM[PA8INDEX] = 0x00040081;
    GPIOA->DOE31_0 &= ~(1u << 8);
    GPIOA->DOE31_0 &= ~(1u << 9);
    IOMUX->SECCFG.PINCM[PA22INDEX] = 0x00040081;
    GPIOA->DOE31_0 &= ~(1u << 22); /* Unused GPIO2 path stays an input. */

    UART1->GPRCM.RSTCTL = 0xB1000003;
    UART1->GPRCM.PWREN = 0x26000001;
    Clock_Delay(24);
    IOMUX->SECCFG.PINCM[PA9INDEX] = 0x00040082; /* UART1 RX */
    UART1->CLKSEL = 0x08;
    UART1->CLKDIV = 0;
    UART1->CTL0 = 0x00020008; /* FIFO and receiver; transmitter disabled */
    if (Clock_Freq() == 32000000) {
        UART1->IBRD = 17;
        UART1->FBRD = 23;
    } else if (Clock_Freq() == 80000000) {
        UART1->IBRD = 21;
        UART1->FBRD = 45;
    } else if (Clock_Freq() == 40000000) {
        UART1->IBRD = 10;
        UART1->FBRD = 54;
    } else {
        return;
    }
    UART1->LCRH = 0x30; /* 8N1 */
    UART1->CPU_INT.IMASK = 0;
    UART1->IFLS = 0x0422;
    UART1->CTL0 |= 1u;
}

static void ControllerUART_DrainRx(uint8_t polled)
{
    while ((UART1->STAT & 0x04u) == 0u) {
        uint32_t received = UART1->RXDATA;
        uint8_t byte = (uint8_t)received;
        uint8_t next = (uint8_t)((rx_head + 1u) & (RX_RING_SIZE - 1u));
        ++ControllerReceiver_BytesSeen;
        if (polled) ++ControllerReceiver_PolledBytes;
        if (received & 0x100u) ++ControllerReceiver_FramingErrors;
        if (next != rx_tail) {
            rx_ring[rx_head] = byte;
            rx_head = next;
        } else {
            ++ControllerReceiver_RingDrops;
        }
    }
}

void UART1_IRQHandler(void)
{
    uint32_t status = UART1->CPU_INT.IIDX; /* acknowledges the interrupt */
    if (status == 5u) ++ControllerReceiver_Overruns;
    ControllerUART_DrainRx(0);
}

void ControllerReceiver_Init(void)
{
    unsigned int id;
    /* PA25 is the ESP8266 reset line; drive it high without a low glitch. */
    GPIOA->DOUTSET31_0 = 1u << 25;
    IOMUX->SECCFG.PINCM[PA25INDEX] = 0x00000081;
    GPIOA->DOE31_0 |= 1u << 25;
    ControllerUART_Init(); /* PA9/UART1 RX only, 115200 8N1. */
    rx_head = 0;
    rx_tail = 0;
    ControllerReceiver_BytesSeen = 0;
    ControllerReceiver_RingDrops = 0;
    ControllerReceiver_FramingErrors = 0;
    ControllerReceiver_Overruns = 0;
    ControllerReceiver_FrameCandidates = 0;
    ControllerReceiver_RejectedFrames = 0;
    ControllerReceiver_PolledBytes = 0;
    UART1->CPU_INT.IMASK = 0x0411u; /* receive, timeout, overrun */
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
        ControllerReceiver_PacketsAccepted[id] = 0;
    }
}

void ControllerReceiver_Poll(uint32_t now_ms)
{
    ControllerPacket packet;
    unsigned int id;

    /* A foreground drain distinguishes a quiet RX pin from a missed IRQ.
     * Pause the ISR so this remains a single-producer ring buffer. */
    NVIC->ICER[0] = 1u << 13;
    ControllerUART_DrainRx(1);
    NVIC->ISER[0] = 1u << 13;

    while (rx_tail != rx_head) {
        uint8_t byte = rx_ring[rx_tail];
        uint8_t candidate = incoming.count == CONTROLLER_PACKET_SIZE - 1u &&
                            incoming.bytes[0] == 0xa5u &&
                            incoming.bytes[1] == 0x5au;
        rx_tail = (uint8_t)((rx_tail + 1u) & (RX_RING_SIZE - 1u));
        if (candidate) ++ControllerReceiver_FrameCandidates;
        if (controller_packet_stream_push(&incoming, byte, &packet, 0)) {
            id = packet.controller_id;
            states[id] = packet;
            ++ControllerReceiver_PacketsAccepted[id];
            last_packet_ms[id] = now_ms;
            valid[id] = 1;
        } else if (candidate) {
            ++ControllerReceiver_RejectedFrames;
        }
    }

    for (id = 0; id < 2; ++id) {
        if (valid[id] && (uint32_t)(now_ms - last_packet_ms[id]) >
                         CONTROLLER_TIMEOUT_MS) {
            valid[id] = 0;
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
