# Sprite canvases

PNG files use transparent RGBA canvases. Dimensions are exact source-image
sizes; draw at half size for the current 2x art scale. Keep each subject
centered and inside its canvas.

## Characters and enemies

| File | Canvas | Approx. world draw size |
|---|---:|---:|
| `player/player_template.png` | 64 x 64 | 32 x 32 |
| `enemies/zombie_template.png` | 56 x 56 | 28 x 28 |
| `enemies/bat_template.png` | 40 x 40 | 20 x 20 |
| `enemies/brute_template.png` | 88 x 88 | 44 x 44 |
| `enemies/ring_enemy_template.png` | 72 x 72 | 36 x 36 |
| `enemies/boss_template.png` | 192 x 192 | 96 x 96 |

## Projectiles

| File | Canvas | Approx. world draw size |
|---|---:|---:|
| `projectiles/kunai_template.png` | 28 x 28 | 14 x 14 |
| `projectiles/shuriken_template.png` | 40 x 40 | 20 x 20 |
| `projectiles/pellet_template.png` | 24 x 24 | 12 x 12 |
| `projectiles/bullet_template.png` | 24 x 24 | 12 x 12 |
| `projectiles/lobbed_brick_template.png` | 28 x 28 | 14 x 14 |

## Pickups and props

| File | Canvas | Approx. world draw size |
|---|---:|---:|
| `pickups/xp_gem_template.png` | 20 x 20 | 10 x 10 |
| `pickups/gold_template.png` | 32 x 32 | 16 x 16 |
| `pickups/meat_template.png` | 32 x 32 | 16 x 16 |
| `pickups/magnet_template.png` | 32 x 32 | 16 x 16 |
| `pickups/bomb_template.png` | 32 x 32 | 16 x 16 |
| `pickups/chest_template.png` | 56 x 56 | 28 x 28 |
| `props/crate_template.png` | 40 x 40 | 20 x 20 |
| `props/barrel_template.png` | 40 x 40 | 20 x 20 |
| `props/cone_template.png` | 40 x 40 | 20 x 20 |
| `props/suitcase_template.png` | 40 x 40 | 20 x 20 |

## HUD weapon icons

Each icon is `48 x 48` pixels and should be drawn at `24 x 24` UI pixels.

- `ui/weapons/kunai_template.png`
- `ui/weapons/shotgun_template.png`
- `ui/weapons/forcefield_template.png`
- `ui/weapons/guardian_template.png`
- `ui/weapons/brick_template.png`
- `ui/weapons/lightning_template.png`
