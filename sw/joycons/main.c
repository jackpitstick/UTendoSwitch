/* Joycon MSPM0G3507: sample inputs and send binary packets to the ESP8266.
 * Set CONTROLLER_ID to CONTROLLER_LEFT or CONTROLLER_RIGHT in CCS.
 */
#include <stdint.h>
#include <ti/devices/msp/msp.h>
#include "inc/ADC.h"
#include "inc/Clock.h"
#include "inc/LaunchPad.h"
#include "inc/UART.h"
#include "../common/controller_packet.h"

#define CONTROLLER_LEFT  0
#define CONTROLLER_RIGHT 1
#ifndef CONTROLLER_ID
#define CONTROLLER_ID CONTROLLER_LEFT
#endif
#if CONTROLLER_ID != CONTROLLER_LEFT && CONTROLLER_ID != CONTROLLER_RIGHT
#error CONTROLLER_ID must select CONTROLLER_LEFT or CONTROLLER_RIGHT
#endif

#define INPUT_MASK ((1u << 25) | (1u << 22) | (1u << 23) | \
                    (1u << 15) | (1u << 24))

static void Inputs_Init(void)
{
    GPIOA->GPRCM.RSTCTL = 0xB1000003;
    GPIOA->GPRCM.PWREN = 0x26000001;
    Clock_Delay(24);

    /* External resistors set idle levels; enable inputs without internal pulls.
     * Direction buttons are pressed-high; stick click is pressed-low. */
    IOMUX->SECCFG.PINCM[PA25INDEX] = 0x00040081; /* up */
    IOMUX->SECCFG.PINCM[PA22INDEX] = 0x00040081; /* down */
    IOMUX->SECCFG.PINCM[PA23INDEX] = 0x00040081; /* right */
    IOMUX->SECCFG.PINCM[PA15INDEX] = 0x00040081; /* left */
    IOMUX->SECCFG.PINCM[PA24INDEX] = 0x00040081; /* stick click */
    IOMUX->SECCFG.PINCM[PA17INDEX] = 0x00000081; /* active-high LED */
    GPIOA->DOE31_0 |= 1u << 17;
    GPIOA->DOUTCLR31_0 = 1u << 17;

    /* Keep ESP8266 reset deasserted after the MSPM0 starts. */
    GPIOA->DOUTSET31_0 = 1u << 7;
    IOMUX->SECCFG.PINCM[PA7INDEX] = 0x00000081;
    GPIOA->DOE31_0 |= 1u << 7;

    /* PA26/PA27 are ADC0 channels 1/0. Leave their digital paths off. */
    IOMUX->SECCFG.PINCM[PA26INDEX] = 0;
    IOMUX->SECCFG.PINCM[PA27INDEX] = 0;
}

static uint8_t Buttons_Read(uint32_t pins)
{
    uint8_t buttons = 0;
#if CONTROLLER_ID == CONTROLLER_RIGHT
    /* The right board is the left board rotated 180 degrees. */
    if (pins & (1u << 25)) buttons |= CONTROLLER_BUTTON_DOWN;
    if (pins & (1u << 22)) buttons |= CONTROLLER_BUTTON_UP;
    if (pins & (1u << 23)) buttons |= CONTROLLER_BUTTON_LEFT;
    if (pins & (1u << 15)) buttons |= CONTROLLER_BUTTON_RIGHT;
#else
    if (pins & (1u << 25)) buttons |= CONTROLLER_BUTTON_UP;
    if (pins & (1u << 22)) buttons |= CONTROLLER_BUTTON_DOWN;
    if (pins & (1u << 23)) buttons |= CONTROLLER_BUTTON_RIGHT;
    if (pins & (1u << 15)) buttons |= CONTROLLER_BUTTON_LEFT;
#endif
    return buttons;
}

int main(void)
{
    uint8_t sequence = 0;
    uint8_t bytes[CONTROLLER_PACKET_SIZE];
    uint32_t x, y, pins;
    unsigned int i;
    ControllerPacket packet;

    __disable_irq();
    Inputs_Init();
    Clock_Init80MHz(0); /* Internal oscillator; no LaunchPad crystal needed. */
    ADC_InitDual(ADC0, 1, 0, ADCVREF_VDDA);
    UART1_Init();       /* PA8 TX -> ESP RxD, PA9 RX <- ESP TxD, 115200 8N1. */
    __enable_irq();

    packet.controller_id = CONTROLLER_ID;
    for (;;) {
        ADC_InDual(ADC0, &x, &y);
        pins = GPIOA->DIN31_0 & INPUT_MASK;
        packet.buttons = Buttons_Read(pins);
        packet.joystick_click = (pins & (1u << 24)) == 0;
        packet.sequence = sequence++;
        packet.x = ctrl_12to8((uint16_t)x);
        packet.y = ctrl_12to8((uint16_t)y);
#if CONTROLLER_ID == CONTROLLER_RIGHT
        packet.x = (uint8_t)(255u - packet.x);
        packet.y = (uint8_t)(255u - packet.y);
#endif
        ctrl_pack(&packet, bytes);
        for (i = 0; i < CONTROLLER_PACKET_SIZE; ++i) {
            UART1_OutChar((char)bytes[i]);
        }
        Clock_Delay1ms(20); /* 50 input samples per second. */
    }
}
