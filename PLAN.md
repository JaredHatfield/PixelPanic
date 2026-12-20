# PixelPanic cartridge plan

1. Reuse the freestanding ARM startup, Mode 4 page flipping, Just/Zig build, version stamping, native mGBA capture harness and release-gated Pages player from the sibling cartridges.
2. Simulate six simultaneous moves on a 48 by 32 board. Resolve head conflicts, trail cuts and deaths before capturing. Flood from the rim to find enclosed cells, then keep only land connected to each surviving head or its last departure tile.
3. Give opponents expanding rectangular routes and opportunities to intercept. Keep the same movement and collision rules for all players.
4. Generate a shaded rainbow palette, custom title scene and chunky sprites. Pair a scrolling close view with a tactical map, short PSG phrases and distinct arcade cues. Store records immediately in SRAM.
5. Exercise edge cases on the host and boot, play, capture and reset in mGBA. Verify CI and leave the desktop cartridge running for review. Hold publication for playtesting.
