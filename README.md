# sgfx-examples

Starters and examples for [ShapoGFX](https://github.com/shapoco/shapo-gfx), a 2D/3D
graphics library for embedded systems.

## Starters

A starter is a self-contained project for one board: the panel output, the frame
loop, the build files, a small application to replace, and a preview that runs the
application on the PC and writes PNG files. Copy the directory and write your
application in its `app/`.

| Starter | Board | Framework | Screen and input | Run on the board |
|---|---|---|---|---|
| [starter/m5corep4x](starter/m5corep4x/) | M5Stack CoreP4X (ESP32-P4) | ESP-IDF 5.5 | 480x480, touch | yes |
| [starter/m5tab5](starter/m5tab5/) | M5Stack Tab5 (ESP32-P4) | ESP-IDF 5.5 | 640x360 scaled x2 to the 1280x720 panel, touch | built only |
| [starter/m5cores3](starter/m5cores3/) | M5Stack CoreS3 (ESP32-S3) | ESP-IDF 5.5 | 320x240, touch | yes |
| [starter/cyd](starter/cyd/) | Cheap Yellow Display, ESP32-2432S028R (ESP32) | ESP-IDF 5.5 | 320x240, resistive touch | built only |
| [starter/rp2350-touch-lcd-2](starter/rp2350-touch-lcd-2/) | Waveshare RP2350-Touch-LCD-2 (RP2350) | Pico SDK | 320x240, touch | yes |
| [starter/picosystem](starter/picosystem/) | Pimoroni PicoSystem (RP2040) | Pico SDK | 240x240, D-pad and four buttons | built only |

All of them refer to the library through the environment variable `SHAPOGFX_PATH`,
which points at a clone of https://github.com/shapoco/shapo-gfx.

The application interface, the sample application and the preview are the same files
in every starter; their master copies are in [starter/common](starter/common/), and
`starter/sync.sh` copies them into the starters.

## Examples

Finished applications.

| Example | Board | What |
|---|---|---|
| [example/meow-m5cores3](example/meow-m5cores3/) | M5Stack CoreS3 (ESP32-S3) | A kitten animated with a 2D rig (DragonBones) |

`example/assets/` holds their source assets.

## For coding agents

See [AGENTS.md](AGENTS.md).
