#ifndef SOUND_H
#define SOUND_H
#include <stdint.h>

typedef struct{
    const uint8_t *notes;
    uint16_t len;
    uint16_t idx;
    uint32_t phase;
    uint32_t step;
    uint8_t enable;
} sound;

extern sound sounds[3];             // defined in Sound.c

// Sound effect voice for the console games (set by ConsoleBoard.c). The 16 kHz TIMG7
// interrupt mixes it on top of the three voices above.
extern volatile uint32_t Sound_SfxStep;   // phase step, stepTable[note]; 0 = silent
extern volatile uint8_t Sound_SfxGain;    // loudness in eighths: 8 = same as one voice
extern const uint32_t stepTable[128];     // phase step for each MIDI note at 16 kHz

void Sound_Init(void);

#endif
