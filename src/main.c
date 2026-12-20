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
enum { TITLE, PICK, PLAY, PAUSE, HELP, OVER };
static int state, back, color, best, dir, muted, ready, beat, flash;
static const char *const names[] = {"RED",  "ORANGE", "YELLOW", "GREEN",
                                    "BLUE", "INDIGO", "VIOLET"};
static int hue(int id) { return 16 + worms[id].color * 4; }
static void record(int write) {
  volatile uint8_t *s = (volatile uint8_t *)0xe000000;
  if (write) {
    s[0] = 0;
    for (int j = 0; j < 4; j++) {
      s[j + 1] = best >> (8 * j);
      s[j + 5] = ~s[j + 1];
    }
    s[0] = 0xa7;
  } else {
    best = 0;
    if (s[0] != 0xa7)
      return;
    unsigned v = 0;
    for (int j = 0; j < 4; j++) {
      if (s[j + 1] + s[j + 5] != 255)
        return;
      v |= (unsigned)s[j + 1] << (8 * j);
    }
    if (v <= 9999999)
      best = v;
  }
}
static void number(int x, int y, int v, int c) {
  char str[8];
  str[7] = 0;
  for (int j = 6; j >= 0; j--) {
    str[j] = '0' + v % 10;
    v /= 10;
  }
  label(x, y, str, c);
}
static void tone(int pitch) {
  if (muted)
    return;
  REG(0x68) = 0x8280;
  REG(0x6c) = 0x8000 | pitch;
}
static void music(int intensity) {
  static const int song[] = {1798, 0,    1881, 1923, 0,    1881, 1798, 0,
                             1714, 1798, 0,    1881, 1943, 0,    1923, 0,
                             1750, 1837, 0,    1881, 1923, 0,    1943, 1923,
                             1825, 0,    1881, 0,    1798, 0,    0,    0};
  static const int bass[] = {1046, 1547, 1046, 1380, 710,  1379, 710,  1155,
                             856,  1452, 856,  1253, 1155, 1602, 1380, 1547};
  if (!muted) {
    static const int chase[] = {1798, 1837, 1881, 1923, 1943, 1923, 1881, 1837,
                                1750, 1812, 1860, 1899, 1930, 1899, 1860, 1812};
    if (intensity && !flash &&
        (intensity == 3 || (beat & 1) || (intensity == 2 && beat % 4 == 0)))
      tone(chase[beat % 16]);
    else if ((state == TITLE || (beat % 4 == 2 && !flash)) && song[beat])
      tone(song[beat]);
    if (!(beat & 1) || intensity >= 2) {
      REG(0x60) = 0;
      REG(0x62) = 0x4240 + intensity * 0x1000;
      REG(0x64) = 0x8000 | bass[(beat / 2 + ((beat & 1) ? 1 : 0)) % 16];
    }
    if ((beat & 1) || (intensity >= 2 && !(beat % 4))) {
      REG(0x78) = 0x3100 + intensity * 0x1000;
      REG(0x7c) = (beat & 1) ? 0x8023 : 0x8052;
    }
  }
  beat = (beat + 1) % 32;
}
static void face(int x, int y, int c, int d) {
  rect(x + 1, y, 10, 12, 0);
  rect(x, y + 1, 12, 10, 0);
  rect(x + 1, y + 1, 10, 10, c);
  rect(x + 1, y + 1, 10, 8, c + 2);
  rect(x + 2, y + 1, 7, 1, c + 3);
  for (int i = 0; i < 2; i++) {
    int a = x + 2 + i * 4, b = y + 3;
    rect(a, b, 4, 5, 6);
    rect(a + 1 + (d == 0) - (d == 2), b + 1 + (d == 1) - (d == 3), 2, 3, 0);
  }
  rect(x + 5, y + 9, 3, 1, 0);
}
#include "arena.h"
static void draw(void) {
  if (state == TITLE) {
    copy_screen(title_art, frame);
    centered(104, "A  PLAY", 7);
    centered(118, "SELECT  RULES", 6);
    label(64, 133, "BEST", 8);
    number(112, 133, best, 6);
    centered(148, version_label, 5);
    return;
  }
  rect(0, 0, 240, 160, 1);
  for (int i = 0; i < 7; i++) {
    rect(8 + i * 32, 6, 32, 3, 18 + i * 4);
    rect(8 + i * 32, 151, 32, 3, 18 + i * 4);
  }
  if (state == PICK) {
    centered(22, "PICK YOUR WORM", 6);
    for (int i = 0; i < 7; i++) {
      int x = 24 + i * 32, y = i == color ? 49 : 58;
      if (i == color) {
        rect(x - 14, y - 5, 28, 29, 6);
        rect(x - 12, y - 3, 24, 25, 0);
      }
      face(x - 6, y, 16 + 4 * i, 0);
      rect(x - 8, y + 14, 16, 4, 18 + i * 4);
    }
    centered(92, names[color], 18 + 4 * color);
    centered(116, "LEFT / RIGHT", 5);
    centered(134, "A  GO     B  BACK", 6);
  } else if (state == HELP) {
    centered(17, "HOW TO PLAY", 7);
    const char *lines[] = {
        "D-PAD STEERS YOUR WORM",       "LOOP BACK TO CLAIM LAND",
        "10 POINTS PER NEW TILE",       "CUT TRAILS TO TAKE ALL LAND",
        "DODGE WALLS AND YOUR TRAIL",   "DEFEND HOME IN HEAD CLASHES",
        "RESPAWN IN 5S  AI GETS WISER", "FIRST TO 768 TILES WINS"};
    for (int i = 0; i < 8; i++)
      centered(34 + i * 12, lines[i], i % 2 ? 6 : 8);
    centered(136, "B  BACK", 7);
  } else if (state == PAUSE) {
    centered(16, "PAUSED", 7);
    for (int p = 0; p < N; p++)
      if (land[p] || trail[p])
        rect(48 + p % W * 3, 29 + p / W * 3, 3, 3,
             trail[p] ? hue(trail[p]) + 3 : hue(land[p]) + 1);
    for (int i = 1; i <= COUNT; i++)
      if (worms[i].alive)
        rect(47 + worms[i].p % W * 3, 28 + worms[i].p / W * 3, 5, 5,
             i == 1 ? 6 : hue(i) + 2);
    centered(128, "START RESUME   B QUIT", 6);
    centered(140,
             muted ? "A SOUND OFF   SELECT HELP" : "A SOUND ON   SELECT HELP",
             8);
  }
}
void play(void) {
  REG(0) = 128;
  REG(0x204) = 0x4317;
  REG(0x84) = 128;
  REG(0x80) = 0xbb77;
  REG(0x82) = 2;
  for (unsigned i = 0; i < sizeof palette / 2; i++)
    ((volatile uint16_t *)0x05000000)[i] = palette[i];
  REG(0x102) = 0x83;
  flash = pending = held = state = color = muted = beat = 0;
  loaded = 0;
  record(0);
  int page = 0, dirty = 1, delay = 0;
  uint16_t note = REG(0x100);
  for (;;) {
    poll();
    int k = pending;
    pending = 0;
    uint16_t now = REG(0x100);
    int intensity = state == PLAY ? urgency() : 0;
    if ((uint16_t)(now - note) > 2700 - 350 * intensity) {
      note = now;
      if (state == PLAY || state == TITLE)
        music(intensity);
      if (delay) {
        tone(delay == 2 ? 1881 : 1985);
        delay--;
      }
    }
    if (k) {
      dirty = 1;
      if (state != PLAY)
        tone(1849);
      if ((k & 4) && (state == TITLE || state == PAUSE)) {
        back = state;
        state = HELP;
      } else if (state == HELP) {
        if (k & 15)
          state = back;
      } else if (state == TITLE) {
        if (k & 9)
          state = PICK;
      } else if (state == PAUSE) {
        if (k & 8) {
          state = PLAY;

        } else if (k & 2)
          state = TITLE;
        else if (k & 1)
          muted ^= 1;
      } else if (state == PLAY) {
        if (k & 8)
          state = PAUSE;
        else
          for (int d = 0; d < 4; d++)
            if (k & ((int[]){16, 128, 32, 64})[d]) {
              if (ready || (d ^ 2) != heading[1]) {
                dir = d;
                if (ready)
                  changed = 1;
                ready = 0;
              }
            }
      } else if (state == OVER && (k & 4)) {
        hide_result ^= 1;
      } else if (k & 2)
        state = TITLE;
      else if (k & 9) {
        loaded = 0;
        start_game(color, now);
        phase = 0;
        for (int i = 1; i <= COUNT; i++)
          heading[i] = 0;
        flash = dir = 0;
        ready = 1;
        state = PLAY;
      } else if (state == PICK && k & 48)
        color = (color + (k & 16 ? 1 : 6)) % 7;
    }
    if (state == PLAY && !ready) {
      if (!phase) {
        heading[1] = dir;
        for (int i = 2; i <= COUNT; i++)
          if (worms[i].alive)
            heading[i] = steer(i);
      }
      phase++;
      if (phase == 8) {
        phase = 0;
        int prev = score, count = survivors;
        int absent = !worms[1].alive;
        advance(heading);
        if (absent && worms[1].alive) {
          dir = heading[1] = worms[1].p % W < W / 2 ? 0 : 2;
          tone(1923);
        }
        changed = 1;
        if (score > 9999999)
          score = 9999999;
        if (score > best) {
          best = score;
          record(1);
        }
        if (flash)
          flash--;
        if (prev != score) {

          flash = 5;
          tone(1798);
          delay = 2;
        }
        if (count != survivors && !muted) {
          REG(0x78) = 0xa300;
          REG(0x7c) = 0x8053;
        }
        if (winner()) {
          dirty = 1;
          hide_result = 0;
          arena_frame();
          state = OVER;
          delay = 0;
          tone(winner() == 1 ? 1943 : 950);
        }
      }
    }
    if (state == PLAY) {
      arena_frame();
      dirty = 0;
    } else if (state == OVER) {
      if (dirty)
        result_banner();
      dirty = 0;
    } else if (dirty) {
      if (loaded) {
        REG(0) = 128;
        loaded = 0;
        REG(8) = REG(10) = 0;
      }
      draw();
      page ^= 1;
      copy_screen(frame, (void *)(0x06000000 + page * 0xa000));
      while (REG(6) >= 160)
        poll();
      while (REG(6) < 160)
        poll();
      REG(0) = 0x404 | page * 16;
      dirty = 0;
    }
  }
}
