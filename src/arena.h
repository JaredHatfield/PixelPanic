// Mode 0 uses two text backgrounds and 8-bit, 1D-mapped OBJ tiles.
// The arena scrolls under a fixed two-row HUD. Bitmap menus reuse VRAM.
static uint16_t map[4096] __attribute__((aligned(4)));
static uint16_t hud[1024] __attribute__((aligned(4)));
static uint16_t objects[512] __attribute__((aligned(4)));
static int count, phase, heading[COUNT + 1], loaded;
static void upload(const void *data, unsigned address, int bytes) {
  volatile uint32_t *dma = (volatile uint32_t *)0x040000d4;
  __asm__ volatile("" ::: "memory");
  dma[0] = (uintptr_t)data;
  dma[1] = address;
  dma[2] = 0x84000000 | (bytes / 4);
  __asm__ volatile("nop; nop" ::: "memory");
}
static void vblank(void) {
  while (REG(6) >= 160)
    poll();
  while (REG(6) < 160)
    poll();
}
static int offset(int x, int y) {
  return (x & 31) + ((y + 1) & 31) * 32 + (x >> 5) * 1024 +
         ((y + 1) >> 5) * 2048;
}
static void cell(int p) {
  int t = trail[p], id = land[p];
  unsigned dust = ((unsigned)p * 2654435761u) >> 28;
  map[offset(p % W + 1, p / W)] = t    ? 12 + worms[t].color
                                  : id ? 5 + worms[id].color
                                       : 1 + (dust < 3 ? dust + 1 : 0);
}
static void textrow(int start, const char *s) {
  while (*s)
    hud[start++] = *s++;
}
static void value(int start, int n, int digits, int base) {
  for (int i = digits - 1; i >= 0; i--) {
    hud[start + i] = i == digits - 1 || n ? base + n % 10 : 32;
    n /= 10;
  }
}
static void scoreboard(void) {
  rank_area();
  for (int i = 0; i < 64; i++)
    hud[i] = 32;
  textrow(0, "PTS");
  value(4, score, 7, 48);
  textrow(12, "BEST");
  value(17, best, 7, 48);
  textrow(25, "AREA>");
  for (int i = 0; i < COUNT; i++) {
    int id = ranking[i], x = 32 + 5 * i;
    if (!worms[id].alive)
      continue;
    hud[x] = 20 + worms[id].color;
    int n = area[id];
    value(x + 1, n,
          n >= 1000  ? 4
          : n >= 100 ? 3
          : n >= 10  ? 2
                     : 1,
          id == 1 ? 128 : 48);
  }
  if (ready)
    textrow(15 * 32 + 7, " D-PAD TO START ");
  else
    for (int i = 0; i < 32; i++)
      hud[15 * 32 + i] = 0;
}
static void setup_arena(void) {
  REG(0) = 128;
  upload(arena_tiles, 0x06000000, sizeof arena_tiles);
  upload(sprites, 0x06010000, sizeof sprites);
  for (unsigned i = 0; i < sizeof palette / 2; i++)
    ((volatile uint16_t *)0x05000200)[i] = palette[i];
  for (int i = 0; i < 4096; i++)
    map[i] = 19;
  for (int i = 0; i < 1024; i++)
    hud[i] = 0;
  for (int i = 0; i < 512; i += 4)
    objects[i] = 512;
  upload(objects, 0x07000000, sizeof objects);
  REG(8) = 0xd882;  // 64x64, block 24, priority 2
  REG(10) = 0x1e80; // HUD, block 30
  REG(0x14) = REG(0x16) = 0;
  for (int p = 0; p < N; p++)
    cell(p);
  changed = 1;
  loaded = 1;
}
static void sprite(int x, int y, int tile) {
  objects[count++] = (y & 255) | 0x2000;
  objects[count++] = x & 511;
  objects[count++] = 0x400 | tile * 2;
  count++;
}
static int clamp(int a, int lo, int hi) {
  return a < lo ? lo : a > hi ? hi : a;
}
static int dx(int d) { return (d == 0) - (d == 2); }
static int dy(int d) { return (d == 1) - (d == 3); }
static void arena_frame(void) {
  if (!loaded)
    setup_arena();
  if (changed) {
    for (int i = 1; i <= COUNT; i++)
      cell(worms[i].p);
    if (edit_count == N) {
      for (int p = 0; p < N; p++)
        cell(p);
    } else
      for (int j = 0; j < edit_count; j++)
        cell(edits[j]);
    edit_count = 0;
    scoreboard();
  }
  int x[7], y[7];
  for (int i = 1; i <= COUNT; i++) {
    x[i] = worms[i].p % W * 8 + phase * dx(heading[i]);
    y[i] = worms[i].p / W * 8 + phase * dy(heading[i]);
  }
  int ox = clamp(x[1] - 116, -2, W * 8 - 238),
      oy = clamp(y[1] - 68, -2, H * 8 - 142);
  count = 0;
  sprite(x[1] - ox, y[1] + 8 - oy, 49);
  for (int i = 1; i <= COUNT; i++)
    if (worms[i].alive) {
      int a = x[i] - ox, b = y[i] + 16 - oy, tile = 7 * worms[i].color;
      if (a <= -8 || a >= 240 || b <= 8 || b >= 160)
        sprite(clamp(a, 1, 231), clamp(b, 17, 151), tile + 5);
      else
        sprite(a, b, tile + heading[i]);
    }
  for (int i = 1; i <= COUNT; i++)
    if (worms[i].alive) {
      for (int j = 0; j < 3; j++) {
        int p = worms[i].body[j], q = j ? worms[i].body[j - 1] : worms[i].p;
        if (land[p] != i || trail[p])
          continue;
        int a = p % W * 8 - ox + (q % W - p % W) * phase,
            b = p / W * 8 + 16 - oy + (q / W - p / W) * phase;
        if (a > -8 && a < 240 && b > 8 && b < 160)
          sprite(a, b, 7 * worms[i].color + 4 + j);
      }
    }
  for (int j = count; j < 128; j += 4)
    objects[j] = 512;
  vblank();
  REG(0x10) = ox + 8;
  REG(0x12) = oy - 8;
  upload(objects, 0x07000000, 256);
  if (changed) {
    upload(map, 0x0600c000, sizeof map);
    upload(hud, 0x0600f000, sizeof hud);
    changed = 0;
  }
  REG(0) = 0x1340;
}

// Losses preserve the last visible instant before elimination clears the trail.
// Wins show the newly acquired land. Only the HUD is touched after freezing.
static int hide_result;
static void result_banner(void) {
  static const char *const causes[] = {
      "HEAD CLASH!", "WALL CRASH!", "SELF CUT!", "TRAIL CUT!", "HOME TAKEN!"};
  int win = outcome();
  const char *title = win == LOST       ? causes[loss]
                      : win == FULL_MAP ? "MAP CONQUERED!"
                                        : "LAST WORM WINS!";
  int row = worms[1].p / W >= H / 2 ? 3 : 17;
  int start = row * 32 + 6;
  for (int i = 0; i < 18; i++)
    hud[start + i] = hud[start + 32 + i] = hide_result ? 0 : 32;
  if (!hide_result) {
    int len = 0;
    while (title[len])
      len++;
    for (int i = 0; i < len; i++)
      hud[start + (18 - len) / 2 + i] = title[i] + (win == LOST ? 128 : 224);
    textrow(start + 33, "A RETRY  B TITLE");
  }
  vblank();
  upload(hud + 32 * row, 0x0600f000 + 64 * row, 128);
}
