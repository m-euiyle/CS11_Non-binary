# Game assets

This folder contains transparent PNG starter canvases and their target dimensions.
Replace the starter canvases with finished artwork at the same dimensions.

## Folders

- `sprites/` - player, enemy, projectile, pickup, prop, and HUD icon canvases.
- `textures/` - repeating map tile canvases.
- `sfx/` - sound-effect guidance.

The PNGs are 2x source art: draw them at half their pixel dimensions in world/UI
space. The game currently draws these objects with raylib shapes and does not
load these files yet, so adding artwork here does not change the running game.
See [sprites/README.md](./sprites/README.md) and
[textures/README.md](./textures/README.md) for per-file sizes.
