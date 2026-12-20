# PixelPanic

Six worms. Seven colors. One survivor. An arcade territory game for Game Boy Advance.

![Title screen](screenshots/native/01_title.png) ![Capturing land](screenshots/native/claim.png)

Press **A** to play, choose your color with Left or Right, then press **A** again. The first direction starts the round. Your worm keeps moving. Turn with the D-pad. Direct reversals are ignored.

- Leave home and return to claim the trail and everything it encloses. Each newly claimed tile earns 10 points, including stolen tiles. Lost land costs no points. Your best score saves immediately to SRAM.
- Cross an exposed trail to eliminate its owner. Avoid your own trail and the pink arena walls. In a head-on contest for a tile, its owner survives. On neutral ground both worms fall.
- A cut divides territory along tile edges. Only the section under the worm survives. While away, its last home tile anchors the trail. Losing that tile eliminates the worm.
- The white pointer marks you. Edge markers show opponents beyond the camera. The top bar tracks the remaining colors. Eliminate all five rivals to win.

**Start** pauses and shows the full arena. While paused, press **A** to toggle audio or **B** to quit. **Select** opens help from pause or the title. After a round, press **A** to retry or **B** for the title.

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
