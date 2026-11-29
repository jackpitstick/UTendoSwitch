// Speaker driver code, mono speakers, but two speaker output, uses SPI1

#include <ti/devices/msp/msp.h>
#include "../inc/Timer.h"
#include "DAC.h"
#include "Sound.h"


// This sine table is set up for a gain of 2 from the dac, and it assumes we can run 3 non-clipping sounds simuntaneously
const uint16_t sineLookupTable[] = {
160, 191, 221, 249, 273, 293, 308, 317,
320, 317, 308, 293, 273, 249, 221, 191,
160, 129, 99, 71, 47, 27, 12, 3,
0, 3, 12, 27, 47, 71, 99, 129};

uint16_t lookUpIndex = 0;

void Sound_Init(){
  DAC_Init();
  TimerG7_IntArm(1999, 1, 1); // 16 Khz sample rate
}

void TIMG7_IRQHandler(void){
  if(TIMG7->CPU_INT.IIDX == 1){
    DAC_Out(sineLookupTable[lookUpIndex]);
      if(lookUpIndex < 32){
        lookUpIndex++;
      }
      else{
        lookUpIndex = 0;
      }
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


