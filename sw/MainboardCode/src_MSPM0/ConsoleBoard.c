// ConsoleBoard.c - connects the UTendo console (sw/Console) to this board's drivers.
//
// The console code only needs a few things from the board (see sw/Console/core/hal.h and
// sw/Console/platform/mspm0/console_main.c). This file provides them:
//   g_ticks30              30 Hz game clock, from a 1 kHz SysTick interrupt
//   read_controllers()     the two Joy-Cons, from ControllerReceiver (ESP8266 over UART1)
//   read_system_buttons()  MODE (PA24) = HOME, VOL+ (PA15), VOL- (PA27)
//   hal_sound()            short tones on the DAC, through the sound effect voice in Sound.c
//   hal_set_volume()       0..10, from the console's volume buttons
// Drawing goes through sw/Console/platform/mspm0/hal_ra8875.c and ScreenDriver.c.
//
// Things to check on the real hardware (the Controller Test app shows all of them):
//   - push each stick up: y should go positive. If it goes negative, flip STICK_INVERT_Y.
//   - push each stick right: x should go positive. If not, flip STICK_INVERT_X.
//   - a stick at rest should read 0; widen STICK_DEAD if it drifts.
#include <ti/devices/msp/msp.h>
#include "ControllerReceiver.h"
#include "Sound.h"
#include "ConsoleBoard.h"
#include "../../Console/core/pad.h"
#include "../../Console/core/sfx.h"

#define STICK_INVERT_X 0    // 1 if pushing the stick right gives a smaller ADC value
#define STICK_INVERT_Y 1    // Ryan's Joy-Con decode: pushing up gives a smaller packet Y
#define STICK_DEAD     12   // raw counts around the centre (128) that read as 0
#define BUTTON_SETTLE_MS 20 // MODE/VOL must read the same for this long before a change counts

// Main board buttons: external 10k pull-downs, so they read high while pressed.
#define PIN_MODE    (1u << 24)   // PA24
#define PIN_VOL_UP  (1u << 15)   // PA15
#define PIN_VOL_DN  (1u << 27)   // PA27
#define PA15_PINCM  36           // IOMUX index (PINCM number - 1), as in inc/LaunchPad.h
#define PA24_PINCM  53
#define PA27_PINCM  59

extern uint32_t volatile BusFreq;          // inc/Clock.c

volatile uint32_t g_ticks30;               // read by console_main.c
static volatile uint32_t ms;
static uint32_t acc30;
static volatile uint8_t sys_stable;        // MODE/VOL after debouncing (BTN_* bits)
static uint8_t sys_raw, sys_count;

// ---------------------------------------------------------------- sound effects
// Each effect is up to four (MIDI note, milliseconds) steps; note 0 is a rest.
// Sweeps are approximated with a few steps, since the mixer plays sine tones.
typedef struct { uint8_t note; uint16_t ms; } Step;
static const Step SFX_STEPS[SFX_COUNT][4] = {
  [SFX_SHOTGUN]      = {{50, 30}, {43, 40}, {36, 70}},
  [SFX_PUNCH]        = {{45, 40}, {40, 40}},
  [SFX_DOOR]         = {{38, 250}, {36, 250}},
  [SFX_SIGHT]        = {{50, 150}, {46, 150}, {43, 150}},
  [SFX_FIREBALL]     = {{72, 80}, {79, 80}, {84, 120}},
  [SFX_EXPLODE]      = {{45, 100}, {38, 150}, {33, 250}, {28, 300}},
  [SFX_PLAYER_PAIN]  = {{63, 70}, {58, 70}, {51, 80}},
  [SFX_MONSTER_PAIN] = {{57, 60}, {52, 60}, {45, 60}},
  [SFX_MONSTER_DIE]  = {{60, 150}, {52, 150}, {43, 150}, {36, 150}},
  [SFX_PICKUP]       = {{76, 60}, {83, 80}},
  [SFX_SWITCH]       = {{81, 120}},
  [SFX_BITE]         = {{45, 70}, {40, 80}},
  [SFX_PLAYER_DIE]   = {{62, 200}, {55, 200}, {47, 250}, {38, 250}},
  [SFX_MENU]         = {{72, 50}},
  [SFX_BLIP]         = {{69, 50}},
  [SFX_BOOP]         = {{57, 60}},
  [SFX_SCORE]        = {{64, 100}, {58, 100}, {52, 100}},
  [SFX_BOOT]         = {{72, 110}, {76, 110}, {79, 110}, {84, 300}},
  [SFX_HOME]         = {{76, 60}, {69, 60}},
  [SFX_LAUNCH]       = {{69, 70}, {81, 70}},
};
static volatile uint8_t sfx_request;       // set by hal_sound(), picked up by SysTick
static uint8_t sfx_id, sfx_step;
static uint16_t sfx_left;

static void sfx_start_step(void){
  const Step *s = &SFX_STEPS[sfx_id][sfx_step];
  if(sfx_step < 4 && s->ms){
    Sound_SfxStep = s->note ? stepTable[s->note & 0x7F] : 0;
    sfx_left = s->ms;
  }else{
    Sound_SfxStep = 0;
    sfx_left = 0;
  }
}

void hal_sound(uint8_t sfx){
  if(sfx > SFX_NONE && sfx < SFX_COUNT) sfx_request = sfx;   // a new sound replaces the old one
}

void hal_set_volume(uint8_t level){
  if(level > 10) level = 10;
  Sound_SfxGain = (uint8_t)(level * 24u / 10u);              // 10 = three times one voice
}

// ---------------------------------------------------------------- main board buttons
// MODE = HOME, VOL+, VOL-: external 10k pull-downs, so they read high while pressed.
static uint8_t raw_system_buttons(void){
  uint32_t in = GPIOA->DIN31_0;
  uint8_t b = 0;
  if(in & PIN_MODE)   b |= BTN_HOME;
  if(in & PIN_VOL_UP) b |= BTN_VOL_UP;
  if(in & PIN_VOL_DN) b |= BTN_VOL_DN;
  return b;
}

// Called every millisecond. A button's contacts bounce for a few ms when pressed or let go;
// read only 30 times a second, one press could show up as press-release-press, which on
// MODE would pause a game and resume it straight away. So a change only counts once the
// buttons have read the same for BUTTON_SETTLE_MS.
static void debounce_system_buttons(void){
  uint8_t raw = raw_system_buttons();
  if(raw != sys_raw){ sys_raw = raw; sys_count = 0; }
  else if(sys_count < BUTTON_SETTLE_MS && ++sys_count == BUTTON_SETTLE_MS) sys_stable = raw;
}

// ---------------------------------------------------------------- 1 kHz clock
void SysTick_Handler(void){
  ms++;
  debounce_system_buttons();
  acc30 += 30;                               // 30 game ticks per 1000 ms, evenly spaced
  if(acc30 >= 1000u){ acc30 -= 1000u; g_ticks30++; }
  ControllerReceiver_Poll(ms);               // empty the UART ring every millisecond

  uint8_t req = sfx_request;
  if(req){
    sfx_request = 0;
    sfx_id = req; sfx_step = 0;
    sfx_start_step();
  }else if(sfx_left && --sfx_left == 0){
    sfx_step++;
    sfx_start_step();
  }
}

uint32_t ConsoleBoard_Millis(void){ return ms; }

// ---------------------------------------------------------------- controllers
static int8_t axis(uint8_t raw, int invert){
  int32_t v = (int32_t)raw - 128;
  if(invert) v = -v;
  if(v > -STICK_DEAD && v < STICK_DEAD) return 0;
  if(v > 127) v = 127;
  if(v < -127) v = -127;
  return (int8_t)v;
}

// Joy-Con buttons -> console buttons: up = FIRE, down = USE, left/right = L/R,
// stick click = RUN. ControllerReceiver already turns the right Joy-Con round.
static void to_pad(const ControllerPacket *c, uint8_t valid, Pad *p){
  uint8_t b = 0;
  if(!valid){
    p->x = 0;
    p->y = 0;
    p->buttons = 0;
    return;
  }
  if(c->buttons & CONTROLLER_BUTTON_UP)    b |= BTN_FIRE;
  if(c->buttons & CONTROLLER_BUTTON_DOWN)  b |= BTN_USE;
  if(c->buttons & CONTROLLER_BUTTON_LEFT)  b |= BTN_STRAFE_L;
  if(c->buttons & CONTROLLER_BUTTON_RIGHT) b |= BTN_STRAFE_R;
  if(c->joystick_click)                    b |= BTN_RUN;
  p->x = axis(c->x, STICK_INVERT_X);
  p->y = axis(c->y, STICK_INVERT_Y);         // Pad y is +127 for up
  p->buttons = b;
}

// Player 1 = left Joy-Con (id 0), player 2 = right Joy-Con (id 1).
// Ignore the receiver's retained diagnostic state when a link is invalid.
void read_controllers(Pad *p1, Pad *p2){
  ControllerPacket a, b;
  uint8_t valid_a, valid_b;
  __disable_irq();                           // SysTick updates these
  a = *ControllerReceiver_State(0);
  b = *ControllerReceiver_State(1);
  valid_a = ControllerReceiver_Valid(0);
  valid_b = ControllerReceiver_Valid(1);
  __enable_irq();
  to_pad(&a, valid_a, p1);
  to_pad(&b, valid_b, p2);
}

uint8_t read_system_buttons(void){
  return sys_stable;                         // debounced in SysTick, see above
}

// ---------------------------------------------------------------- setup
// Call after Sound_Init() (DAC_Init powers GPIOA), with interrupts still disabled.
void ConsoleBoard_Init(void){
  IOMUX->SECCFG.PINCM[PA15_PINCM] = 0x00040081;   // GPIO input, no internal pull
  IOMUX->SECCFG.PINCM[PA24_PINCM] = 0x00040081;
  IOMUX->SECCFG.PINCM[PA27_PINCM] = 0x00040081;

  ms = 0; acc30 = 0; g_ticks30 = 0;
  sys_stable = 0; sys_raw = 0; sys_count = 0;
  sfx_request = 0; sfx_left = 0; Sound_SfxStep = 0;
  hal_set_volume(6);

  SysTick->CTRL = 0;
  SysTick->LOAD = BusFreq / 1000u - 1u;      // 1 ms
  SysTick->VAL = 0;
  NVIC_SetPriority(SysTick_IRQn, 2);         // below UART1 and the 16 kHz audio timer
  SysTick->CTRL = 0x07;                      // core clock, interrupt, enable
}
