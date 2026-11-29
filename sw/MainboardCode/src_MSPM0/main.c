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
<<<<<<< HEAD
#include "Sound.h"
#include "uiassets.h"

void startUpSequence(){
  Draw_RLEImage(0,0,480,272,companylogoRLE);
  Clock_Delay1ms(7000);
  Draw_RLEImage(0,0,480,272,utendoswitchRLE);
  Clock_Delay1ms(8000);
  Draw_RLEImage(0, 0, 480, 272, mainscreenRLE);
  
}
=======
#include "ControllerReceiver.h"
>>>>>>> 0ea24252f4fb985e859dc5453e0325a6d836162f

int main(void){
  uint32_t elapsed_ms = 0;
  __disable_irq(); 
<<<<<<< HEAD
=======

  LaunchPad_Init();
  ControllerReceiver_Init();
  //LaunchPad_Init();
>>>>>>> 0ea24252f4fb985e859dc5453e0325a6d836162f
  Clock_Init(0); //runs at 32 MHz 1% accuracy without the crystal
  screenDriverInit();
  //Sound_Init();
  __enable_irq(); 
  startUpSequence();
  
<<<<<<< HEAD
  while(1){     

=======
  while(1){
    ControllerReceiver_Poll(elapsed_ms);
    /* Game logic can read ControllerReceiver_State(0/1) here. */
    Clock_Delay1ms(5);
    elapsed_ms += 5;
>>>>>>> 0ea24252f4fb985e859dc5453e0325a6d836162f
  }

}



<<<<<<< HEAD
=======
  }
}

void TIMG7_IRQHandler(void){
  if(TIMG7->CPU_INT.IIDX == 1){

    
  }
}
>>>>>>> 0ea24252f4fb985e859dc5453e0325a6d836162f
