#include <ti/devices/msp/msp.h>
#include "../inc/Clock.h"
#include "../inc/Timer.h"

#define POCI_PIN 37 // also MISO (PA16) [PINCM 38]
#define PICO_PIN 39 // also MOSI (PA18) [PINCM 40]
#define CS_PIN 58 // PA26 [PINCM 59]
#define SCLK_PIN 38 // PA17 [PINCM 39]

void DAC_Init(){
  // assumes GPIOA and GPIOB are reset and powered previously
  SPI1->GPRCM.RSTCTL = 0xB1000003;
  SPI1->GPRCM.PWREN = 0x26000001;
  GPIOA->GPRCM.RSTCTL = 0xB1000003;   // only if GPIOA isn't already powered elsewhere
  GPIOA->GPRCM.PWREN  = 0x26000001;
  // Configure pins for SPI1
  IOMUX->SECCFG.PINCM[SCLK_PIN] = 0x00000083;  // SPI1 SCLK
  IOMUX->SECCFG.PINCM[58]  = 0x00000081;  // SPI1 CS0
  IOMUX->SECCFG.PINCM[PICO_PIN] = 0x00000083;  // SPI1 PICO MOSI
  Clock_Delay(24); // time for gpio to power up
  SPI1->CLKSEL = 8; // SYSCLK
  SPI1->CLKDIV = 2; // divide by 1
// SCR is in bits 2-0 (0 to 7), divide by SCR+1
  SPI1->CLKCTL = 4; // 8 MHz = 32MHz/((4 + 1) * 2)
  GPIOA->DOUTSET31_0 = 1u<<26;
  GPIOA->DOE31_0  = 1u<<26;
  SPI1->CTL0 = 0x022F;
// bit 14 CSCLR=0 not cleared
// bits 13-12 CSSEL=0 CS0
// bit 9 SPH = 0
// bit 8 SPO = 0
// bits 6-5 FRF = 01 (4 wire)
// bits 4-0 n=15, data size is n+1 (16-bit data)
  SPI1->CTL1 = 0x0015;
// bits 29-24 RXTIMEOUT=0
// bits 23-16 REPEATX=0 disabled
// bits 15-12 CDMODE=0 manual
// bit 11 CDENABLE=0 CS3
// bit 7-5 =0 no parity
// bit 4=1 MSB first
// bit 3=0 POD (not used, not peripheral)
// bit 2=1 CP controller mode
// bit 1=0 LBM disable loop back
// bit 0=1 enable SPI
}

// This sends 16-bit words

void DAC_Out(uint16_t data){
  GPIOA->DOUTCLR31_0 = (1u<<26);
  SPI1->TXDATA = data;
  while(SPI1->STAT & 0x10){};              
  GPIOA->DOUTSET31_0 = (1u<<26);
}

/*
#define DAC_CS 

void DAC_Out(uint16_t data){  
  GPIOB->DOUTCLR31_0 = DAC_CS;
  SPI0->TXDATA = data;
  while(SPI0->STAT & 0x04){};  
  SPI0->RXDATA;               
  GPIOB->DOUTSET31_0 = DAC_CS;
} 

void DAC_Init(){ 
    // assumes GPIOA and GPIOB are reset and powered previously
  SPI0->GPRCM.RSTCTL = 0xB1000003;
  SPI0->GPRCM.PWREN = 0x26000001;
  // Configure SPI0 clock/data and PB4 as GPIO chip select.
  IOMUX->SECCFG.PINCM[PB18INDEX] = 0x00000083;  // SPI0 SCLK
  IOMUX->SECCFG.PINCM[PB4INDEX]  = 0x00000081;  // GPIO chip select
  IOMUX->SECCFG.PINCM[PB17INDEX] = 0x00000083;  // SPI0 PICO
  Clock_Delay(24); // time for gpio to power up
  SPI0->CLKSEL = 8; // SYSCLK
  SPI0->CLKDIV = 7; // divide by 1
// SCR is in bits 2-0 (0 to 7), divide by SCR+1
  SPI0->CLKCTL = 4; // 8 MHz = 80MHz/((4 + 1) * 2)
  GPIOB->DOUTSET31_0 = DAC_CS;
  GPIOB->DOESET31_0  = DAC_CS;
  SPI0->CTL0 = 0x022F;
// bit 14 CSCLR=0 not cleared
// bits 13-12 CSSEL=0 CS0
// bit 9 SPH = 0
// bit 8 SPO = 0
// bits 6-5 FRF = 01 (4 wire)
// bits 4-0 n=15, data size is n+1 (16-bit data)
  SPI0->CTL1 = 0x0015;
// bits 29-24 RXTIMEOUT=0
// bits 23-16 REPEATX=0 disabled
// bits 15-12 CDMODE=0 manual
// bit 11 CDENABLE=0 CS3
// bit 7-5 =0 no parity
// bit 4=1 MSB first
// bit 3=0 POD (not used, not peripheral)
// bit 2=1 CP controller mode
// bit 1=0 LBM disable loop back
// bit 0=1 enable SPI
}
*/