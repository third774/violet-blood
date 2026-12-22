# ![Violet Blood — lettering dripping with violet blood](assets/violet-blood.webp)

Write a small native [VioletOS](https://github.com/Immortal-Protocols/VioletOS) app in [Blood](https://blood-lang.org/). One shared C adapter handles the screen, event loop, clock and private files. Your app is a Blood function. No per-app C, compiler patches, or custom OS image.

**Experimental.** Tested on Apple Silicon in Violet Agent Preview, not on a physical handset. This targets VioletOS, not Android. It uses a small drawing API, not Blood's desktop UI framework.

## Run Orbloom

Use macOS with Xcode Command Line Tools, [Blood 0.0.19](https://github.com/anomalyco/blood/releases/tag/v0.0.19) and [Zig 0.14.1](https://ziglang.org/download/) on `PATH`. Keep Blood's standard library beside the compiler. The build also looks for `.tools/blood` and `.tools/deps/ziglang/zig` for local installs. Use only trusted toolchains and sources.

```sh
bash build.sh orbloom
```

This runs Blood VM tests, builds a static library, and links a static PIE executable at `out/orbloom.elf`. Intermediate builds stay under `out/`.

With Preview running and unlocked, the following test **installs Orbloom** if its name is unused, captures screenshots locally, taps the sun to change its saved color, quits, and reopens it. It uses Python 3 with Pillow and expects the VioletOS checkout at `~/Developer/VioletOS` and the default Violet Agent support directory.

```sh
python3 smoke.py
# Later, test the already installed binary (not a newly rebuilt one):
python3 smoke.py --installed
```

Tap the central sun to switch between amber and mint. Red signals a save failure. The square below the sun exits.

## Make an app

Copy `examples/orbloom.blood` to `examples/myapp.blood`, edit it, then run `bash build.sh myapp`. Use a lowercase letter followed by up to 11 lowercase letters, digits or underscores. Install under the **same name** so private storage works. Choose an unused ID: installing over an existing app replaces it and may clear its grants.

```sh
python3 ~/Developer/VioletOS/tools/violet_emu.py ctl \
  --support-dir "$HOME/Library/Application Support/Violet Agent" \
  apps install myapp "$PWD/out/myapp.elf" --title 'My App' --launch
```

Keep `namespace app` and implement `pub fn update(state: i32, kind: i32, x: i32, y: i32) -> i32 needs { Violet }`. Return the next state. The initial state is zero. `kind` is −1 at startup, 0 on a frame, 1 on touch down, 2 on move and 3 on release. Input is single-touch in screen pixels. Draw on frame events; the runtime presents the full screen after each frame, targeting about 30 fps.

| Blood call | Behavior |
| --- | --- |
| `Violet.rect(x, y, width, height, rgb)` | Filled rectangle, clipped to 720 × 1600. Leave room for system overlays. |
| `Violet.disc(x, y, radius, rgb)` | Filled circle. Radius 0–4096; out-of-range radii are ignored. Colors are `0xRRGGBB`. |
| `Violet.millis()` | Elapsed monotonic milliseconds, wrapping after the maximum positive i32. |
| `Violet.save(slot, value)` | Write one i32 to slot 0–9. Returns 0 on success, −1 on failure. Writes are not crash-safe. |
| `Violet.load(slot, fallback)` | Read an i32 or return the fallback for an invalid slot, missing file or read failure. |
| `Violet.quit()` | Exit after this callback. |

See `sdk.blood` for the public interface and `runtime.c` for the platform implementation. This is an independent project, not an official VioletOS or Blood SDK.

## License

[MIT](LICENSE). External compilers and their runtime libraries retain their own licenses.
