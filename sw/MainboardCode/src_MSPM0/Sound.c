// Speaker driver code, mono speakers, but two speaker output, uses SPI1

#include <ti/devices/msp/msp.h>
#include "../inc/Timer.h"
#include "DAC.h"
#include "Sound.h"

const uint32_t stepTable[128] = {
  0, 2325176, 2463439, 2609922, 2765116, 2929539, 3103738, 3288296, 3483828, 3690988, 3910465, 4142993, 4389349, 4650353, 4926877, 5219845,
  5530233, 5859077, 6207476, 6576592, 6967657, 7381975, 7820930, 8285987, 8778697, 9300706, 9853754, 10439689, 11060465, 11718155, 12414953, 13153184,
  13935313, 14763950, 15641860, 16571974, 17557394, 18601411, 19707509, 20879378, 22120931, 23436310, 24829905, 26306368, 27870626, 29527900, 31283720, 33143947,
  35114789, 37202823, 39415018, 41758757, 44241862, 46872620, 49659811, 52612737, 55741253, 59055800, 62567441, 66287895, 70229578, 74405646, 78830036, 83517514,
  88483724, 93745240, 99319622, 105225474, 111482506, 118111601, 125134882, 132575789, 140459156, 148811292, 157660072, 167035027, 176967447, 187490479, 198639243, 210450947,
  222965012, 236223201, 250269764, 265151578, 280918312, 297622584, 315320144, 334070055, 353934894, 374980958, 397278486, 420901894, 445930023, 472446403, 500539528, 530303157,
  561836623, 595245168, 630640287, 668140110, 707869788, 749961916, 794556973, 841803789, 891860047, 944892805, 1001079055, 1060606313, 1123673247, 1190490335, 1261280574, 1336280220,
  1415739577, 1499923833, 1589113945, 1683607578, 1783720094, 1889785610, 2002158110, 2121212627, 2247346494, 2380980670, 2522561148, 2672560440, 2831479154, 2999847666, 3178227890, 3367215155
};

// This sine table is set up for a gain of 2 from the dac, and it assumes we can run 3 non-clipping sounds simuntaneously
const uint16_t sineLookupTable[] = {
160, 191, 221, 249, 273, 293, 308, 317,
320, 317, 308, 293, 273, 249, 221, 191,
160, 129, 99, 71, 47, 27, 12, 3,
0, 3, 12, 27, 47, 71, 99, 129};

uint16_t lookUpIndex = 0;

sound sounds[3];

volatile uint32_t Sound_SfxStep;      // console sound effects (ConsoleBoard.c)
volatile uint8_t Sound_SfxGain = 14;
static uint32_t sfxPhase;

void Sound_Init(){
  DAC_Init();
  TimerG7_IntArm(1999, 1, 1); // 16 Khz sample rate
  TimerG0_IntArm(31999, 100, 1);
}

void TIMG7_IRQHandler(void){
  if(TIMG7->CPU_INT.IIDX == 1){
    int32_t mix = 0;
    for(uint8_t i = 0; i < 3; i++){
      if(sounds[i].enable && sounds[i].step){
        mix += (int32_t)sineLookupTable[sounds[i].phase >> 27] - 160;
        sounds[i].phase += sounds[i].step;
      }
    }
    uint32_t sfxStep = Sound_SfxStep;
    if(sfxStep){
      mix += (((int32_t)sineLookupTable[sfxPhase >> 27] - 160) * Sound_SfxGain) >> 3;
      sfxPhase += sfxStep;
    }
    DAC_Out(2048 + mix);
  }
}

void TIMG0_IRQHandler(void){// runs every 1ms
  if((TIMG0->CPU_INT.IIDX) == 1){ // this will acknowledge
    for(uint8_t i = 0; i < 3; i++){
      if(sounds[i].enable){
        if(sounds[i].idx >= sounds[i].len){
          sounds[i].enable = 0;
        }
        else{
          uint8_t note = sounds[i].notes[sounds[i].idx++] & 0x7F;
          if(note == 0){
            sounds[i].step = 0;
          }
          else{
            sounds[i].step = stepTable[note];
          }
        }
      }
    }
  }
}

void TIMG12_IRQHandler(void){
  if(TIMG12->CPU_INT.IIDX == 1){ // reading IIDX acknowledges the zero event

  }
}


