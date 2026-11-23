// This is the 5 in screen driver code for the RA8875 Chip

// This is using SPI0

// Below is likely pins for BOARDCHIP not LAUNCHPAD
#define SDO_PIN 13 // also POCI (PA4)
#define SDI_PIN 12 // also PICO (PA5)
#define CS_PIN 9 // PA2
#define SCLK_PIN 13 // PA6

void screenDriverInit(){
      // assumes GPIOA and GPIOB are reset and powered previously
  SPI0->GPRCM.RSTCTL = 0xB1000003;
  SPI0->GPRCM.PWREN = 0x26000001;
  // Configure pins for SPI0
  IOMUX->SECCFG.PINCM[PA6INDEX] = 0x00000083;  // SPI0 SCLK
  IOMUX->SECCFG.PINCM[PA2INDEX]  = 0x00000083;  // SPI0 CS0
  IOMUX->SECCFG.PINCM[PA5INDEX] = 0x00000083;  // SPI0 PICO
  IOMUX->SECCFG.PINCM[PA4INDEX] = 0x00040083;  // SPI0 POCI
  Clock_Delay(24); // time for gpio to power up
  SPI0->CLKSEL = 8; // SYSCLK
  SPI0->CLKDIV = 0; // divide by 1
// SCR is in bits 2-0 (0 to 7), divide by SCR+1
  SPI0->CLKCTL = 4; // 8 MHz = 80MHz/((4 + 1) * 2)
  SPI0->CTL0 = 0x002F;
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

void screenOut(uint16_t data){
  while((SPI0->STAT&0x02) == 0x00){}; // spin if TxFifo full
  SPI0->TXDATA = data;
}