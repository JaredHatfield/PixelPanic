# PixelPanic

Six worms. Seven colors. First to half the map wins. An arcade territory game for Game Boy Advance.

![Title screen](screenshots/native/01_title.png) ![Capturing land](screenshots/native/claim.png)

Press **A** to play, choose your color with Left or Right, then press **A** again. The first direction starts the round. Your worm keeps moving. Turn with the D-pad. Direct reversals are ignored.

- Leave home and return to claim the trail and everything it encloses. Each newly claimed tile earns 10 points, including stolen tiles. Lost land costs no points. Your best score saves immediately to SRAM.
- Cut an exposed trail to eliminate its owner. A surviving killer inherits every tile the defeated worm owned and earns 10 points per tile. Wall crashes, self-cuts and mutual eliminations leave neutral ground. Avoid your own trail and the pink arena walls. In a head-on contest for a tile, its owner survives. On neutral ground both worms fall.
- A cut divides territory along tile edges. Only the section under the worm survives. While away, its last home tile anchors the trail. Losing that tile eliminates the worm.
- The white pointer marks you. Edge markers show opponents beyond the camera. The leaderboard ranks living worms by current area from left to right. Your tile count is gold. Each color has a bar showing progress toward **768 of 1,536 tiles**. Whoever reaches that target first wins, even if other worms are waiting to respawn.
- All worms return after about five seconds of active play. Your score stays with you. You restart moving toward the middle of the board. The timer next to a color shows seconds until it returns.
- Returning opponents search more routes, estimate the territory inside loops and hunt exposed trails from any rival. Experienced worms favor larger targets and duck back home when threatened. Each color builds experience independently until the next match.
- The music speeds up and adds melody, bass and percussion as the leader passes 50%, 75% and 90% of the goal.

**Start** pauses and shows the full arena. While paused, press **A** to toggle audio or **B** to quit. **Select** opens help from pause or the title. The arena freezes when the winning territory is awarded. Press **Select** to hide or restore the result banner, **A** to retry or **B** for the title.

The arena uses hardware tile scrolling and sprites. Movement advances one pixel per refresh, with collisions and turns resolved on an eight-pixel grid. Menus use Mode 4.

## Development

Install Python 3 and Just. Run from the project root.

```sh
just sdk-install
just verify
just build
just run
```

The build generates art and version data, compiles freestanding ARM code with Zig, fixes the cartridge checksum and writes `rom/PixelPanic.gba`. The launch recipe uses mGBA on macOS. Other platforms can open the ROM directly.

For headless tests, set `MGBA_CORE` to the mGBA libretro shared library or place it at `.tools/mgba_libretro.dylib`. Run `just clean && just test` for host simulations, emulator input, audio output, score persistence and native screenshots. The harness uses isolated memory. Set `TEST_ROM` to exercise an existing build.

Main pushes and pull requests build and verify the ROM and upload a checksum and cartridge as workflow artifacts. Publishing a GitHub release triggers asset attachment and the Pages workflow packages the latest stable release. Neither happens on a normal push.
