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
#include "../inc/SPI.h"
#include "../inc/ST7735_SDC.h"
#include "../inc/Timer.h"
#include "../inc/UART.h"
#include "ScreenDriver.h"
#include "ControllerReceiver.h"

int main(void){
  uint32_t elapsed_ms = 0;
  __disable_irq(); 

  LaunchPad_Init();
  Clock_Init80MHz(0);  // custom board: use internal oscillator
  ControllerReceiver_Init();
  screenDriverInit();
  __enable_irq(); 
  Test();
  
  while(1){
    ControllerReceiver_Poll(elapsed_ms);
    /* Game logic can read ControllerReceiver_State(0/1) here. */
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
