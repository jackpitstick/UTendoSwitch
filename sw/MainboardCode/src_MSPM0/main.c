// Lab4Fmain.c
// Runs on MSPM0
// Uses ST7735.c to display the clock
// patterns to the LCD.
//    16-bit color, 128 wide by 160 high LCD
// Mark McDermott, Daniel Valvano and Jonathan Valvano
// June 27, 2026

// Specify your hardware connections, feel free to change
// PB4 is squarewave output to speaker
// PA18 is mode select (on Launchpad)
// PA27 is left
// PA15 is right
// PA28 is up
// PA16 is down
// if alarm is sounding, any button will quiet the alarm

#include <ti/devices/msp/msp.h>
#include <stdio.h>
#include <stdlib.h>
#include "../inc/LaunchPad.h"
#include "../inc/Clock.h"
/*
#include "../inc/Timer.h"
#include "../inc/UART.h"
*/
#include "ScreenDriver.h"
#include "ControllerReceiver.h"

#define JOYCON_TEST
#ifdef JOYCON_TEST
/* Keep the raw X/Y values visible so axis polarity can be checked on hardware. */
#ifndef JOYCON_TEST_X_LEFT_WHEN_LOW
#define JOYCON_TEST_X_LEFT_WHEN_LOW 1
#endif
#ifndef JOYCON_TEST_Y_UP_WHEN_LOW
#define JOYCON_TEST_Y_UP_WHEN_LOW 1
#endif

static int JoyconTest_Axis(uint8_t value, int low_is_negative)
{
  if(value < 96u) return low_is_negative ? -1 : 1;
  if(value > 159u) return low_is_negative ? 1 : -1;
  return 0;
}

static void JoyconTest_Line(uint16_t y, const char *text)
{
  char row[57]; /* 56 characters at 8 pixels each, starting at x=16. */
  unsigned int i = 0;
  while(text[i] && i < 56u){ row[i] = text[i]; ++i; }
  while(i < 56u){ row[i++] = ' '; }
  row[56] = 0;
  ScreenDriver_TextAt(16, y, row);
}

static void JoyconTest_RenderController(uint8_t id, uint16_t top)
{
  static const char *directions[3][3] = {
    {"UP LEFT", "UP", "UP RIGHT"},
    {"LEFT", "CENTER", "RIGHT"},
    {"DOWN LEFT", "DOWN", "DOWN RIGHT"}
  };
  const char *side = id == 0u ? "LEFT" : "RIGHT";
  const ControllerPacket *packet = ControllerReceiver_State(id);
  char line[57];
  int x, y;

  if(ControllerReceiver_PacketsAccepted[id] == 0u){
    snprintf(line, sizeof(line), "%s: WAITING FOR PACKETS", side);
    JoyconTest_Line(top, line);
    snprintf(line, sizeof(line), "%s JOYSTICK: --", side);
    JoyconTest_Line(top + 24u, line);
    snprintf(line, sizeof(line), "%s BUTTONS: --", side);
    JoyconTest_Line(top + 48u, line);
    snprintf(line, sizeof(line), "%s STICK CLICK: --", side);
    JoyconTest_Line(top + 72u, line);
    return;
  }

  x = JoyconTest_Axis(packet->x, JOYCON_TEST_X_LEFT_WHEN_LOW);
  y = JoyconTest_Axis(packet->y, JOYCON_TEST_Y_UP_WHEN_LOW);
  snprintf(line, sizeof(line), "%s: %s  SEQ %u", side,
           ControllerReceiver_Valid(id) ? "RECEIVING" : "STALE",
           (unsigned)packet->sequence);
  JoyconTest_Line(top, line);
  snprintf(line, sizeof(line), "%s JOYSTICK: %s  X=%u Y=%u", side,
           directions[y + 1][x + 1], (unsigned)packet->x,
           (unsigned)packet->y);
  JoyconTest_Line(top + 24u, line);
  snprintf(line, sizeof(line), "%s BUTTONS: %s%s%s%s", side,
           packet->buttons & CONTROLLER_BUTTON_UP ? "UP " : "",
           packet->buttons & CONTROLLER_BUTTON_DOWN ? "DOWN " : "",
           packet->buttons & CONTROLLER_BUTTON_RIGHT ? "RIGHT " : "",
           packet->buttons & CONTROLLER_BUTTON_LEFT ? "LEFT" : "");
  if(packet->buttons == 0u){
    snprintf(line, sizeof(line), "%s BUTTONS: NONE", side);
  }
  JoyconTest_Line(top + 48u, line);
  snprintf(line, sizeof(line), "%s STICK CLICK: %s", side,
           packet->joystick_click ? "PRESSED" : "RELEASED");
  JoyconTest_Line(top + 72u, line);
}

static void JoyconTest_Render(void)
{
  char line[57];
  JoyconTest_Line(8, "JOYCON INPUT TEST");
  JoyconTest_RenderController(0, 32);
  JoyconTest_RenderController(1, 136);
  snprintf(line, sizeof(line), "UART BYTES %lu  DROPS %lu",
           (unsigned long)ControllerReceiver_BytesSeen,
           (unsigned long)ControllerReceiver_RingDrops);
  JoyconTest_Line(224, line);
  snprintf(line, sizeof(line), "PACKETS L %lu R %lu POLLED %lu",
           (unsigned long)ControllerReceiver_PacketsAccepted[0],
           (unsigned long)ControllerReceiver_PacketsAccepted[1],
           (unsigned long)ControllerReceiver_PolledBytes);
  JoyconTest_Line(240, line);
  snprintf(line, sizeof(line), "FRM %lu OVR %lu SYNC %lu BAD %lu",
           (unsigned long)ControllerReceiver_FramingErrors,
           (unsigned long)ControllerReceiver_Overruns,
           (unsigned long)ControllerReceiver_FrameCandidates,
           (unsigned long)ControllerReceiver_RejectedFrames);
  JoyconTest_Line(256, line);
}
#endif

int main(void){
  uint32_t elapsed_ms = 0;
  __disable_irq(); 

  LaunchPad_Init();
  Clock_Init(0); //runs at 32 MHz 1% accuracy without the crystal
  ControllerReceiver_Init();
  screenDriverInit();
#ifdef JOYCON_TEST
  ScreenDriver_TextInit();
#endif
  __enable_irq(); 
#ifndef JOYCON_TEST
  Test();
#endif
  
  while(1){
    ControllerReceiver_Poll(elapsed_ms);
#ifdef JOYCON_TEST
    if(elapsed_ms % 100u == 0u){ JoyconTest_Render(); }
#else
    /* Game logic can read ControllerReceiver_State(0/1) here. */
#endif
    Clock_Delay1ms(5);
    elapsed_ms += 5;
  }

}

void TIMG0_IRQHandler(void){// runs every 1ms
  if((TIMG0->CPU_INT.IIDX) == 1){ // this will acknowledge
    
    
  }
}

void TIMG12_IRQHandler(void){
  if(TIMG12->CPU_INT.IIDX == 1){ // reading IIDX acknowledges the zero event

  }
}

void TIMG7_IRQHandler(void){
  if(TIMG7->CPU_INT.IIDX == 1){

    
  }
}
