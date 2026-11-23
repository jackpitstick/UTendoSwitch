#include <ti/devices/msp/msp.h>
#include "../inc/SPI.h"
#include "../inc/Clock.h"
#include "../inc/Timer.h"
#include "../inc/LaunchPad.h"

#define DAC_CS (1U << 4) // PB4

void DAC_Out(uint16_t data){  
  GPIOB->DOUTCLR31_0 = DAC_CS;
  SPI0->TXDATA = data;
  while(SPI0->STAT & 0x04){};  
  SPI0->RXDATA;               
  GPIOB->DOUTSET31_0 = DAC_CS;
} 

void DAC_Init(uint16_t data){ 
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
    DAC_Out(data);
}
