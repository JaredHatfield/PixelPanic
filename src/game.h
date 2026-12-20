#include <stdint.h>
enum { W = 48, H = 32, N = W * H, COUNT = 6 };
typedef struct {
  int body[3], p, anchor, d, color, alive, len, step;
  uint8_t route[64];
} Worm;
static Worm worms[COUNT + 1];
static uint8_t land[N], trail[N];
static int score, survivors;
enum { CLASH, WALL, SELF_CUT, TRAIL_CUT, HOME_TAKEN };
static int loss;
static int area[COUNT + 1], ranking[COUNT], changed;
static unsigned seed;
static uint16_t edits[N];
static int edit_count;
static void touch(int p) {
  if (edit_count < N)
    edits[edit_count++] = p;
}
// Each row fits into one mask, so a flood step can expand a whole row at once.
typedef uint64_t Row;
#define ALL ((1ULL << W) - 1)
static Row rows[COUNT + 1][H], seen[H];
static Row bit(int p) { return 1ULL << (p % W); }

static void own(int p, int id) {
  if (land[p] == id)
    return;
  if (land[p]) {
    area[land[p]]--;
    rows[land[p]][p / W] &= ~bit(p);
  }
  if (id) {
    area[id]++;
    rows[id][p / W] |= bit(p);
  }
  land[p] = id;
  touch(p);
}
static void rank_area(void) {
  for (int i = 1; i <= COUNT; i++) {
    int j = i - 1;
    while (j && area[ranking[j - 1]] < area[i]) {
      ranking[j] = ranking[j - 1];
      j--;
    }
    ranking[j] = i;
  }
}
enum { RUNNING, LOST, LAST_SURVIVOR, FULL_MAP };
static int outcome(void) {
  if (!worms[1].alive)
    return LOST;
  if (area[1] == N)
    return FULL_MAP;
  return survivors == 1 ? LAST_SURVIVOR : RUNNING;
}
static unsigned roll(void) {
  seed = seed * 1664525u + 1013904223u;
  return seed >> 16;
}
static int neighbor(int p, int d) {
  switch (d & 3) {
  case 0:
    return p % W == W - 1 ? -1 : p + 1;
  case 1:
    return p >= N - W ? -1 : p + W;
  case 2:
    return p % W ? p - 1 : -1;
  default:
    return p < W ? -1 : p - W;
  }
}
static void start_game(int color, unsigned random) {
  seed = random;
  survivors = COUNT;
  score = edit_count = changed = 0;
  for (int p = 0; p < N; p++)
    land[p] = trail[p] = 0;
  static const int spawns[] = {15 * W + 22, 7 * W + 7,   5 * W + 26,
                               12 * W + 40, 25 * W + 33, 24 * W + 10};
  for (int i = 1; i <= COUNT; i++) {
    Worm *w = worms + i;
    area[i] = 0;
    for (int y = 0; y < H; y++)
      rows[i][y] = 0;
    w->alive = 1;
    w->color = (color + i - 1) % 7;
    w->p = w->anchor = spawns[i - 1];
    for (int j = 0; j < 3; j++)
      w->body[j] = w->p - j - 1;
    w->d = w->step = w->len = 0;
    for (int y = -2; y <= 2; y++)
      for (int x = -2; x <= 2; x++)
        own(w->p + y * W + x, i);
  }
}

static void flood(int id, int inside) {
  Row open[H];
  for (int y = 0; y < H; y++) {
    open[y] = inside ? rows[id][y] : ALL ^ rows[id][y];
    seen[y] =
        inside ? 0
               : open[y] &
                     ((y == 0 || y == H - 1) ? ALL : 1ULL | (1ULL << (W - 1)));
  }
  if (inside) {
    int p = worms[id].anchor;
    seen[p / W] = bit(p);
  }
  int again;
  do {
    again = 0;
    for (int pass = 0; pass < 2; pass++) {
      Row prev = 0;
      for (int j = 0; j < H; j++) {
        int y = pass ? H - 1 - j : j;
        Row a = seen[y] | (prev & open[y]), old;
        do {
          old = a;
          a |= ((a << 1) | (a >> 1)) & open[y];
        } while (a != old);
        if (a != seen[y]) {
          again = 1;
          seen[y] = a;
        }
        prev = a;
      }
    }
  } while (again);
}
static void eliminate(int id, int killer) {
  if (!id || !worms[id].alive)
    return;
  if (killer == 1)
    score += 10 * area[id];
  worms[id].alive = 0;
  survivors--;
  for (int p = 0; p < N; p++) {
    if (land[p] == id)
      own(p, killer);
    if (trail[p] == id) {
      touch(p);
      trail[p] = 0;
    }
  }
}
static void claim(int id) {
  int gain = 0, affected = 0;
  for (int p = 0; p < N; p++)
    if (trail[p] == id) {
      trail[p] = 0;
      if (land[p] == id) {
        touch(p);
        continue;
      }
      affected |= 1 << land[p];
      own(p, id);
      gain++;
    }
  flood(id, 0);
  for (int y = 0; y < H; y++) {
    Row missing = ALL & ~(seen[y] | rows[id][y]);
    if (!missing)
      continue;
    for (int p = y * W; p < (y + 1) * W; p++)
      if (missing & bit(p)) {
        affected |= 1 << land[p];
        own(p, id);
        gain++;
      }
  }
  if (id == 1)
    score += gain * 10;
  for (int i = 1; i <= COUNT; i++)
    if ((affected & (1 << i)) && worms[i].alive) {
      if (land[worms[i].anchor] != i) {
        if (i == 1)
          loss = HOME_TAKEN;
        eliminate(i, id);
        continue;
      }
      flood(i, 1);
      for (int y = 0; y < H; y++)
        if (rows[i][y] != seen[y])
          for (int p = y * W; p < (y + 1) * W; p++)
            if (land[p] == i && !(seen[y] & bit(p)))
              own(p, 0);
    }
}
// Sample closed routes. Prefer fresh ground and vulnerable rival lines.
static int steer(int id) {
  Worm *w = worms + id;
  if (w->step >= w->len || (w->step > 3 && land[w->p] == id)) {
    int best = -999;
    w->step = w->len = 0;
    for (int k = 0; k < 12; k++) {
      int a = roll() % 4, b = (a + 1 + 2 * (roll() % 2)) % 4,
          l = 4 + roll() % 8, m = 3 + roll() % 6;
      int p = w->p, value = roll() % 20;
      uint8_t path[40];
      int n = 0;
      for (int j = 0; j < 4 && p >= 0; j++) {
        int d = ((j & 1 ? b : a) + (j >= 2 ? 2 : 0)) % 4;
        for (int s = 0; s < (j & 1 ? m : l); s++) {
          p = neighbor(p, d);
          if (p < 0)
            break;
          path[n++] = d;
          if (land[p] != id)
            value += 2;
          if (trail[p] && trail[p] != id)
            value += 48;
        }
      }
      if (p >= 0 && value > best) {
        best = value;
        w->len = n;
        for (int j = 0; j < n; j++)
          w->route[j] = path[j];
      }
    }
  }
  if (w->step < w->len)
    return w->route[w->step++];
  for (int d = 0; d < 4; d++) {
    int p = neighbor(w->p, d);
    if (p >= 0 && trail[p] != id)
      return d;
  }
  return 0;
}
static void advance(int dirs[]) {
  loss = CLASH;
  int next[7], killer[7] = {0}, dead[7] = {0}, close[7] = {0};
  for (int i = 1; i <= COUNT; i++)
    if (worms[i].alive) {
      Worm *w = worms + i;
      w->d = dirs[i];
      int p = next[i] = neighbor(w->p, w->d);
      if (p < 0) {
        if (i == 1)
          loss = WALL;
        dead[i] = 1;
        continue;
      }
      if (trail[p]) {
        if (trail[p] == 1)
          loss = i == 1 ? SELF_CUT : TRAIL_CUT;
        dead[trail[p]] = 1;
        if (trail[p] != i)
          killer[trail[p]] = i;
      }
      for (int j = 1; j < i; j++)
        if (worms[j].alive &&
            (next[j] == p || (next[j] == w->p && worms[j].p == p))) {
          if (land[p] == i)
            killer[j] = i;
          if (land[next[j]] == j)
            killer[i] = j;
          if (land[p] != i)
            dead[i] = 1;
          if (land[next[j]] != j)
            dead[j] = 1;
        }
    }
  for (int i = 1; i <= COUNT; i++)
    if (dead[i])
      eliminate(i, dead[killer[i]] ? 0 : killer[i]);
  for (int i = 1; i <= COUNT; i++)
    if (worms[i].alive) {
      Worm *w = worms + i;
      int p = next[i];
      if (land[p] == i) {
        close[i] = w->anchor != w->p;
        w->anchor = p;
      } else
        trail[p] = i;
      w->body[2] = w->body[1];
      w->body[1] = w->body[0];
      w->body[0] = w->p;
      w->p = p;
    }
  for (int i = 1; i <= COUNT; i++)
    if (close[i] && worms[i].alive)
      claim(i);
}
