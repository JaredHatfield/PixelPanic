#include <stdint.h>
enum { W = 48, H = 32, N = W * H, COUNT = 6, TARGET = N / 2, WAIT = 37 };
typedef struct {
  int cooldown, level;
  int body[3], p, anchor, d, color, alive, len, step;
  uint8_t route[64];
} Worm;
static Worm worms[COUNT + 1];
static uint8_t land[N], trail[N];
static int score, survivors;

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
// Resolve the race after simultaneous movement and all captures.
static int winner(void) {
  for (int i = 1; i <= COUNT; i++)
    if (area[i] >= TARGET)
      return i;
  return 0;
}
static int urgency(void) {
  int lead = 0;
  for (int i = 1; i <= COUNT; i++)
    if (area[i] > lead)
      lead = area[i];
  return (lead >= TARGET / 2) + (lead >= TARGET * 3 / 4) +
         (lead >= TARGET * 9 / 10);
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
    w->level = w->cooldown = 0;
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
  worms[id].cooldown = WAIT;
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
static int distance(int a, int b) {
  int x = a % W - b % W, y = a / W - b / W;
  return (x < 0 ? -x : x) + (y < 0 ? -y : y);
}
// Prefer an empty clearing. On crowded boards settle a single free tile,
// or a border tile away from any head, trail or departure point.
static void respawn(int id) {
  int best = -1, center = -1;
  for (int k = 0; k < 48; k++) {
    int p = (1 + roll() % (H - 2)) * W + 1 + roll() % (W - 2);
    if (land[p] || trail[p])
      continue;
    int quality = 0;
    for (int y = -W; y <= W; y += W)
      for (int x = -1; x <= 1; x++)
        if (!land[p + y + x] && !trail[p + y + x])
          quality++;
    int gap = 20;
    for (int i = 1; i <= COUNT; i++)
      if (worms[i].alive) {
        int d = distance(p, worms[i].p);
        if (d < gap)
          gap = d;
      }
    if (gap < 4)
      continue;
    int merit = quality * 3 + gap;
    if (merit > best) {
      best = merit;
      center = p;
    }
    if (merit >= 41)
      break;
  }
  if (center < 0) {
    int start = roll() % N;
    for (int k = 0; k < N; k++) {
      int p = (start + k) % N;
      if (trail[p] ||
          (land[p] && p >= W && p < N - W && p % W && p % W != W - 1))
        continue;
      int safe = 1;
      for (int i = 1; i <= COUNT; i++)
        if (worms[i].alive &&
            (worms[i].anchor == p || distance(p, worms[i].p) < 3))
          safe = 0;
      if (!safe)
        continue;
      center = p;
      if (!land[p])
        break;
    }
  }
  Worm *w = &worms[id];
  if (center < 0) {
    w->cooldown = 1;
    return;
  }
  if (best >= 0)
    for (int y = -W; y <= W; y += W)
      for (int x = -1; x <= 1; x++) {
        int p = center + y + x;
        if (!land[p] && !trail[p] &&
            (x == 0 || y == 0 || (!land[center + x] && !trail[center + x]) ||
             (!land[center + y] && !trail[center + y])))
          own(p, id);
      }
  own(center, id);
  w->p = w->anchor = center;
  for (int j = 0; j < 3; j++)
    w->body[j] = center;
  w->alive = 1;
  survivors++;
  w->step = w->len = w->d = w->cooldown = 0;
  if (id != 1)
    w->level++;
}
// Veterans interrupt a planned loop for a reachable exposed line.
// Only break away from home so the attack can retrace a safe loop.
static int hunt(int id) {
  Worm *w = &worms[id];
  int best = 0, turn = -1, range = w->level < 7 ? w->level + 1 : 8;
  for (int d = 0; d < 4; d++) {
    int p = w->p;
    for (int n = 1; n <= range; n++) {
      p = neighbor(p, d);
      if (p < 0 || trail[p] == id)
        break;
      int enemy = trail[p];
      if (enemy) {
        int value = 40 - 4 * n + area[enemy] / 16;
        if (value > best) {
          best = value;
          turn = d;
        }
        break;
      }
    }
  }
  return turn;
}
// Sample closed routes. Prefer fresh ground and vulnerable rival lines.
static int steer(int id) {
  Worm *w = worms + id;
  // Bound search work per frame. Experience continues to raise the value
  // of steals and interceptions after the search budget is full.
  int skill = w->level > 8 ? 8 : w->level;
  if (skill >= 3 && land[w->p] != id) {
    // Break off a long excursion if a rival is about to intercept it.
    for (int i = 1; i <= COUNT; i++)
      if (i != id && worms[i].alive && distance(w->p, worms[i].p) <= 3) {
        for (int d = 0; d < 4; d++) {
          int p = neighbor(w->p, d);
          if (p >= 0 && land[p] == id && !trail[p]) {
            w->len = w->step = 0;
            return d;
          }
        }
      }
  }
  if (skill && land[w->p] == id) {
    int d = hunt(id);
    if (d >= 0) {
      // Short outward run and a parallel return lane.
      int side = neighbor(w->p, (d + 1) & 3) >= 0 ? (d + 1) & 3 : (d + 3) & 3;
      int p = w->p, n = 0;
      while (n < skill + 1 && n < 8) {
        p = neighbor(p, d);
        if (p < 0)
          break;
        w->route[n++] = d;
        if (trail[p])
          break;
      }
      w->route[n] = side;
      for (int j = 0; j < n; j++)
        w->route[n + 1 + j] = d ^ 2;
      w->route[2 * n + 1] = side ^ 2;
      w->len = 2 * n + 2;
      w->step = 1;
      return d;
    }
  }
  if (w->step >= w->len || (w->step > 3 && land[w->p] == id)) {
    int best = -999;
    w->step = w->len = 0;
    for (int k = 0; k < 12 + skill; k++) {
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
            value += 48 + w->level * (8 + area[trail[p]] / 32);
        }
      }
      if (p >= 0 && skill) {
        // Estimate yield inside each rectangle, rewarding stolen ground.
        int stride[4] = {1, W, -1, -W};
        int mid = w->p + stride[a] * (l / 2) + stride[b] * (m / 2);
        value += w->level * (land[mid] == id ? -12 : land[mid] ? 14 : 8);
        if (skill >= 2) {
          for (int j = 1; j <= 3; j++) {
            int q = w->p + stride[a] * (l * j / 4) + stride[b] * (m * j / 4);
            value += w->level * (land[q] == id ? -3 : 4);
          }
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
  int waiting = 0;
  for (int i = 1; i <= COUNT; i++)
    if (!worms[i].alive)
      waiting |= 1 << i;

  int next[7], killer[7] = {0}, dead[7] = {0}, close[7] = {0};
  for (int i = 1; i <= COUNT; i++)
    if (worms[i].alive) {
      Worm *w = worms + i;
      w->d = dirs[i];
      int p = next[i] = neighbor(w->p, w->d);
      if (p < 0) {
        dead[i] = 1;
        continue;
      }
      if (trail[p]) {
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
  if (!winner())
    for (int i = 1; i <= COUNT; i++)
      if ((waiting & (1 << i)) && !--worms[i].cooldown)
        respawn(i);
}
