#include <stdint.h>
enum { W = 48, H = 32, N = W * H, COUNT = 6 };
typedef struct {
  int body[3], p, anchor, d, color, alive, len, step;
  uint8_t route[64];
} Worm;
static Worm worms[COUNT + 1];
static uint8_t land[N], trail[N], seen[N];
static int score, survivors;
static unsigned seed;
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
  score = 0;
  for (int p = 0; p < N; p++)
    land[p] = trail[p] = 0;
  static const int spawns[] = {15 * W + 22, 7 * W + 7,   5 * W + 26,
                               12 * W + 40, 25 * W + 33, 24 * W + 10};
  for (int i = 1; i <= COUNT; i++) {
    Worm *w = worms + i;
    w->alive = 1;
    w->color = (color + i - 1) % 7;
    w->p = w->anchor = spawns[i - 1];
    for (int j = 0; j < 3; j++)
      w->body[j] = w->p - j - 1;
    w->d = w->step = w->len = 0;
    for (int y = -2; y <= 2; y++)
      for (int x = -2; x <= 2; x++)
        land[w->p + y * W + x] = i;
  }
}
static int queue[N], tail;
static void visit(int p, int id, int inside) {
  if (p >= 0 && !seen[p] && ((land[p] == id) == inside)) {
    seen[p] = 1;
    queue[tail++] = p;
  }
}
static void flood(int id, int inside) {
  tail = 0;
  for (int p = 0; p < N; p++)
    seen[p] = 0;
  if (inside)
    visit(worms[id].anchor, id, 1);
  else {
    for (int x = 0; x < W; x++) {
      visit(x, id, 0);
      visit(N - W + x, id, 0);
    }
    for (int y = 0; y < N; y += W) {
      visit(y, id, 0);
      visit(y + W - 1, id, 0);
    }
  }
  for (int h = 0; h < tail; h++)
    for (int d = 0; d < 4; d++)
      visit(neighbor(queue[h], d), id, inside);
}
static void eliminate(int id) {
  if (!id || !worms[id].alive)
    return;
  worms[id].alive = 0;
  survivors--;
  for (int p = 0; p < N; p++) {
    if (land[p] == id)
      land[p] = 0;
    if (trail[p] == id)
      trail[p] = 0;
  }
}
static void claim(int id) {
  int gain = 0, affected = 0;
  for (int p = 0; p < N; p++)
    if (trail[p] == id) {
      affected |= 1 << land[p];
      trail[p] = 0;
      land[p] = id;
      gain++;
    }
  flood(id, 0);
  for (int p = 0; p < N; p++)
    if (!seen[p] && land[p] != id) {
      affected |= 1 << land[p];
      land[p] = id;
      gain++;
    }
  if (id == 1)
    score += gain * 10;
  for (int i = 1; i <= COUNT; i++)
    if ((affected & (1 << i)) && worms[i].alive) {
      if (land[worms[i].anchor] != i) {
        eliminate(i);
        continue;
      }
      flood(i, 1);
      for (int p = 0; p < N; p++)
        if (land[p] == i && !seen[p])
          land[p] = 0;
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
  int next[7], dead[7] = {0}, close[7] = {0};
  for (int i = 1; i <= COUNT; i++)
    if (worms[i].alive) {
      Worm *w = worms + i;
      w->d = dirs[i];
      int p = next[i] = neighbor(w->p, w->d);
      if (p < 0) {
        dead[i] = 1;
        continue;
      }
      dead[trail[p]] = 1;
      for (int j = 1; j < i; j++)
        if (worms[j].alive &&
            (next[j] == p || (next[j] == w->p && worms[j].p == p))) {
          if (land[p] != i)
            dead[i] = 1;
          if (land[next[j]] != j)
            dead[j] = 1;
        }
    }
  for (int i = 1; i <= COUNT; i++)
    if (dead[i])
      eliminate(i);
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
