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

// Screen Driver Testing Functions -----------------------------------------------------------------------------------------

volatile uint8_t sentLog[16], gotLog[16];
volatile uint32_t errors, total;


/*
void spiStressTest(uint32_t iterations){
    errors = 0; total = 0;
    for(uint32_t i = 0; i < iterations; i++){
        uint8_t v = (uint8_t)(i * 37 + 11);    // varying pattern
        Write_Dir(0x30, v);
        uint8_t r = LCD_readReg(0x30);
        total++;
        if(r != v) errors++;
    }
}
*/


void spiStressTest(uint32_t iterations){
    errors = 0; total = 0;
    for(uint32_t i = 0; i < iterations; i++){
        uint8_t v = (uint8_t)(i * 37 + 11);
        Write_Dir(0x30, v);
        uint8_t r = LCD_readReg(0x30);
        if(i < 16){ sentLog[i] = v; gotLog[i] = r; }
        total++;
        if(r != v) errors++;
    }
}

volatile uint8_t rd[20];

void readOnlyTest(void){
    Write_Dir(0x30, 0x55);          // write once
    for(int i = 0; i < 20; i++){
        rd[i] = LCD_readReg(0x30);      // read repeatedly, nothing else
    }
}

volatile uint8_t t10, t31, t88, st;

void whichIsIt(void){
    t10 = LCD_readReg(0x10);
    t31 = LCD_readReg(0x31);
    t88 = LCD_readReg(0x88);
    st  = LCD_StatusRead() & 0xFF;     // 0xC000 status read
}

volatile uint32_t firstChange, changes;
volatile uint8_t  newVal;

void resetWatch(void){
    Write_Dir(0x30, 0x55);
    firstChange = 0; changes = 0;
    for(uint32_t i = 0; i < 2000; i++){
        uint8_t r = LCD_readReg(0x30);
        if(r != 0x55){
            if(changes == 0){ firstChange = i; newVal = r; }
            changes++;
        }
    }
}

volatile uint8_t d88, d89, d63, d64, d65;

void readDefaults(void){
    d88 = LCD_readReg(0x88);   // PLLC1, default 0x07
    d89 = LCD_readReg(0x89);   // PLLC2, default 0x03
    d63 = LCD_readReg(0x63);   // FGCR0, default 0x1F
    d64 = LCD_readReg(0x64);   // FGCR1, default 0x3F
    d65 = LCD_readReg(0x65);   // FGCR2, default 0x1F
}

volatile uint32_t ok88, ok89, ok63, firstBad88, firstBad63;

void repeatRead(void){
    ok88 = ok89 = ok63 = 0; firstBad88 = firstBad63 = 0xFFFFFFFF;
    for(uint32_t i = 0; i < 500; i++){
        if(LCD_readReg(0x88) == 0x07) ok88++; else if(firstBad88 == 0xFFFFFFFF) firstBad88 = i;
    }
    for(uint32_t i = 0; i < 500; i++){
        if(LCD_readReg(0x89) == 0x03) ok89++;
    }
    for(uint32_t i = 0; i < 500; i++){
        if(LCD_readReg(0x63) == 0x1F) ok63++; else if(firstBad63 == 0xFFFFFFFF) firstBad63 = i;
    }
}

void gapTest(uint32_t gap_ms){
    ok88 = 0; firstBad88 = 0xFFFFFFFF;
    for(uint32_t i = 0; i < 200; i++){
        if(LCD_readReg(0x88) == 0x07){
          ok88++;
        }
        else if(firstBad88 == 0xFFFFFFFF){
          firstBad88 = i;
        }
        Clock_Delay1ms(gap_ms);          // pause between transactions
    }
}
// reset the chip, then call gapTest(1), then repeat with gapTest(10)

typedef struct { uint8_t reg; uint8_t expect; } RegCheck;

const RegCheck checks[] = {
    {0x10, 0x0C}, {0x04, 0x82},
    {0x88, 0x0A}, {0x89, 0x02},
    {0x8A, 0x81}, {0x8B, 0xFF},
    {0x14, 0x3B},
    {0x19, 0x0F}, {0x1A, 0x01},
    {0x01, 0x80},
    {0x34, 0xDF}, {0x35, 0x01}
};
#define NCHECKS (sizeof(checks)/sizeof(checks[0]))

volatile uint8_t  got[NCHECKS];        // look at this in the debugger
volatile uint32_t mismatches;          // number of wrong registers

void verifyRegs(void){
    mismatches = 0;
    for(uint32_t i = 0; i < NCHECKS; i++){
        got[i] = LCD_readReg(checks[i].reg);
        if(got[i] != checks[i].expect) mismatches++;
    }
}

volatile uint32_t perr[3];
const uint8_t pats[3] = {0xFF, 0x55, 0xAA};   // skip 0x00: it's the register default, so a lost write looks correct

void patternErrors(void){
    for(int p = 0; p < 3; p++){
        perr[p] = 0;
        for(uint32_t i = 0; i < 500; i++){
            Write_Dir(0x30, pats[p]);
            if(LCD_readReg(0x30) != pats[p]) perr[p]++;
        }
    }
}


// -------------------------------------------------------------------------------------------------------------------------



int main(void){
  __disable_irq(); 

  LaunchPad_Init();
  Clock_Init_HFXT_40_80MHz(0);  // 0.005% accurate running off external crystal oscillator
  screenDriverInit();
  __enable_irq(); 
  verifyRegs();
  Test();
  
  while(1){     
    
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