/* web_main.c - browser glue: the same console code, compiled to WebAssembly.
 * hal_fill_rect(), hal_sound() and hal_set_volume() come from JavaScript (shell.html). */
#include "../../shell/console.h"

__attribute__((export_name("web_init")))
void web_init(unsigned seed) { console_init(seed); }

__attribute__((export_name("web_tick")))
void web_tick(int p1x, int p1y, int p1b, int p2x, int p2y, int p2b) {
  Pad a = { (int8_t)p1x, (int8_t)p1y, (uint8_t)p1b };
  Pad b = { (int8_t)p2x, (int8_t)p2y, (uint8_t)p2b };
  console_tick(&a, &b);
}

__attribute__((export_name("web_render")))
void web_render(void) { console_render(); }

/* no C library in the browser build: the compiler may still emit these */
void *memset(void *d, int c, unsigned long n) {
  unsigned char *p = d;
  while (n--) *p++ = (unsigned char)c;
  return d;
}
void *memcpy(void *d, const void *s, unsigned long n) {
  unsigned char *p = d;
  const unsigned char *q = s;
  while (n--) *p++ = *q++;
  return d;
}
