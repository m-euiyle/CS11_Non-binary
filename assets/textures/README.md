# Map texture canvases

These are repeating RGBA PNG tiles. The game map currently uses 64 x 64 world
unit tiles, so create each tile at `128 x 128` pixels (2x source art) and draw
it at `64 x 64` world units.

| File | Canvas |
|---|---:|
| `tiles/grass_template.png` | 128 x 128 |
| `tiles/road_template.png` | 128 x 128 |
| `tiles/lab_floor_template.png` | 128 x 128 |

Make tile edges seamless. Map textures are not loaded by the game yet. See the
[asset overview](../README.md) and
[sprite canvas sizes](../sprites/README.md).
