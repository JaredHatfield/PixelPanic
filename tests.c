#include "game.h"
#include <assert.h>
#include <stdio.h>

static void solo(void) {
  start_game(0, 1);
  for (int i = 2; i <= COUNT; i++)
    eliminate(i);
}
static void move(int d) {
  int dirs[7] = {0, d};
  advance(dirs);
}
int main(void) {
  for (int c = 0; c < 7; c++) {
    start_game(c, 42);
    assert(worms[1].color == c);
    for (int i = 1; i <= COUNT; i++)
      for (int j = 1; j < i; j++)
        assert(worms[i].color != worms[j].color);
  }
  solo();
  for (int i = 0; i < 5; i++)
    move(0);
  move(1);
  move(1);
  move(2);
  move(2);
  move(2);
  assert(score == 90 && land[16 * W + 26] == 1);
  solo();
  for (int i = 0; i < 5; i++)
    move(0);
  move(1);
  move(2);
  move(3);
  assert(!worms[1].alive);
  solo();
  for (int j = 0; j < 26; j++)
    move(0);
  assert(!survivors);
  start_game(0, 1);
  int p = worms[2].p;
  for (int j = -2; j <= 2; j++)
    trail[p + 1 + j * W] = 1;
  claim(1);
  assert(land[p] == 2 && land[p + 1] == 1 && land[p + 2] == 0);
  start_game(0, 1);
  int dirs[7] = {0};
  trail[worms[1].p + 1] = 2;
  advance(dirs);
  assert(!worms[2].alive && survivors == 5);
  start_game(0, 1);
  worms[2].p = worms[1].p + 2;
  dirs[2] = 2;
  advance(dirs);
  assert(!worms[2].alive && worms[1].alive);
  start_game(0, 1);
  worms[2].p = 2;
  worms[1].p = 0;
  advance(dirs);
  assert(!worms[2].alive && !worms[1].alive);
  int rounds = 0;
  for (int game = 0; game < 100; game++) {
    start_game(0, game);
    for (int step = 0; step < 800 && survivors > 1; step++) {
      for (int i = 1; i <= COUNT; i++)
        if (worms[i].alive)
          dirs[i] = steer(i);
      advance(dirs);
      int active = 0;
      for (int i = 1; i <= COUNT; i++)
        if (worms[i].alive) {
          active++;
          assert(land[worms[i].anchor] == i);
          assert(land[worms[i].p] == i || trail[worms[i].p] == i);
        }
      assert(active == survivors);
      for (int j = 0; j < N; j++) {
        assert(!trail[j] || worms[trail[j]].alive);
        assert(!land[j] || worms[land[j]].alive);
      }
    }
    rounds += survivors <= 1;
  }
  printf("%d/100 simulated matches finished in 800 turns\n", rounds);
  assert(rounds >= 90);
}
