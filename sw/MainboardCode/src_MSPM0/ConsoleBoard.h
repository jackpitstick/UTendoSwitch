// ConsoleBoard.h - runs the UTendo console (sw/Console) on the main board.
//
// In main(), after ControllerReceiver_Init(), screenDriverInit() and Sound_Init():
//   ConsoleBoard_Init();          // 1 kHz SysTick, MODE/VOL buttons
//   __enable_irq();
//   utendo_run(seed);             // boot screen, home screen, all games; never returns
// or pong_run(seed) / racer_run(seed) for a single game.
#ifndef CONSOLEBOARD_H
#define CONSOLEBOARD_H
#include <stdint.h>

void ConsoleBoard_Init(void);
uint32_t ConsoleBoard_Millis(void);   // milliseconds since ConsoleBoard_Init()

// in sw/Console/platform/mspm0/
void utendo_run(uint32_t seed);       // console_main.c: the whole console
void pong_run(uint32_t seed);         // pong_main.c: just Pong
void racer_run(uint32_t seed);        // racer_main.c: just Turbo Rally

#endif
