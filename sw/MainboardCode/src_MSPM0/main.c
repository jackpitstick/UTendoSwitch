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
//#include "../inc/LaunchPad.h"
#include "../inc/Clock.h"
/*
#include "../inc/Timer.h"
#include "../inc/UART.h"
*/
#include "ScreenDriver.h"
#include "Sound.h"
#include "uiassets.h"
#include "ControllerReceiver.h"
#include "DAC.h"
#include "ConsoleBoard.h"

#define POCI_PIN 37 // also MISO (PA16) [PINCM 38]
#define PICO_PIN 39 // also MOSI (PA18) [PINCM 40]
#define CS_PIN 58 // PA26 [PINCM 59]
#define SCLK_PIN 38 // PA17 [PINCM 39]


void startUpSequence(){
  sounds[0].notes = voice0;
  sounds[0].len = 140;
  sounds[0].idx = 0;
  sounds[0].phase = 0;
  sounds[0].step = 0;

  sounds[1].notes = voice1;
  sounds[1].len = 140;
  sounds[1].idx = 0;
  sounds[1].phase = 0;
  sounds[1].step = 0;

  sounds[2].notes = voice2;
  sounds[2].len = 140;
  sounds[2].idx = 0;
  sounds[2].phase = 0;
  sounds[2].step = 0;

  sounds[0].enable = 1;
  sounds[1].enable = 1;
  sounds[2].enable = 1;

  Draw_RLEImage(0,0,480,272,companylogoRLE);
  Clock_Delay1ms(2000);
  Draw_RLEImage(0,0,480,272,utendoswitchRLE);
  Clock_Delay1ms(2000);
  Draw_RLEImage(0, 0, 480, 272, mainscreenRLE);
  
  sounds[0].enable = 0;
  sounds[1].enable = 0;
  sounds[2].enable = 0;
}

int main(void){
  __disable_irq(); 
  ControllerReceiver_Init();
  //LaunchPad_Init();
  Clock_Init(0); //runs at 32 MHz 1% accuracy without the crystal
  screenDriverInit();
  Sound_Init();
  ConsoleBoard_Init(); // 1 kHz SysTick (game clock, controller polling, sound effects), MODE/VOL buttons
  __enable_irq(); 
  startUpSequence();

  // The console: its boot screen, the home screen and every game. Never returns.
  // To run a single game instead, use pong_run(...) or racer_run(...).
  utendo_run(ConsoleBoard_Millis());
  while(1){}             // not reached
}



