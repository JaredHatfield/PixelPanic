#include "art.h"
#include "game.h"
#include "version.h"
#define REG(n) (*(volatile uint16_t *)(0x04000000 + (n)))
static uint8_t frame[240 * 160] __attribute__((aligned(4)));

// Latch edges during expensive screen updates as well as VBlank.
static int held, pending;
static void poll(void) {
  int keys = (~REG(0x130)) & 1023;
  pending |= keys & ~held;
  held = keys;
}
static void copy_screen(const void *src, void *dst) {
  volatile uint32_t *dma = (volatile uint32_t *)0x040000d4;
  __asm__ volatile("" ::: "memory");
  poll();
  dma[0] = (uintptr_t)src;
  dma[1] = (uintptr_t)dst;
  dma[2] = 0x84000000 | 9600;
  __asm__ volatile("nop; nop" ::: "memory");
}
static void rect(int x, int y, int w, int h, int color) {
  poll();
  typedef uint32_t Word __attribute__((may_alias));
  unsigned fill = color * 0x01010101u;
  for (int j = 0; j < h; j++) {
    uint8_t *p = frame + (y + j) * 240 + x;
    int left = w;
    while (left && ((uintptr_t)p & 3)) {
      *p++ = color;
      left--;
    }
    while (left >= 4) {
      *(Word *)p = fill;
      p += 4;
      left -= 4;
    }
    while (left--)
      *p++ = color;
  }
}
static void label(int x, int y, const char *s, int color) {
  for (; *s; s++, x += 8)
    for (int j = 0; j < 7; j++) {
      unsigned bits = font[(*s - 32) * 7 + j];
      for (int i = 0; i < 8; i++)
        if (bits & (128 >> i))
          frame[(y + j) * 240 + x + i] = color;
    }
}
static void centered(int y, const char *s, int color) {
  int length = 0;
  while (s[length])
    length++;
  label(120 - length * 4, y, s, color);
}
