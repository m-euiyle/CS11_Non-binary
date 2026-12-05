# Audio Folder (assets/sfx/)

## Purpose

This folder contains synthesized or imported sound effects for Survivor.io.

## Files to Add Later

### 1. `player_sounds/`
- `player_hit.wav` - Basic bullet impact tick
- `player_jump.wav` - Jump sound effect
- `player_death.wav` - Player defeat audio

### 2. `enemy_sounds/`
- `zombie_attack.wav` - Zombie dash/charge
- `bat_fly.wav` - Flying bat swoosh
- `brute_slam.wav` - Brute ground slam impact

### 3. `weapon_sounds/`
- `kunai_throw.wav` - Kunai projectile launch
- `shotgun_fire.wav` - Multi-projectile shotgun blast
- `guardian_activates.wav` - Forcefield deploy sound
- `guardian_discharges.wav` - Electric orb hit sound

### 4. `supply_sounds/`
- `pickup_xp.wav` - XP gem collection chime
- `pickup_gold.wav` - Gold coin pickup ring
- `pickup_meat.wav` - Meat/HP pickup tick
- `pickup_magnet.wav` - Magnet pickup hum

### 5. `boss_sounds/`
- `boss_appears.wav` - Boss spawn announcement
- `boss_telegraph.wav` - Attack warning siren
- `boss_attack.wav` - Boss attack impact
- `boss_victory.wav` - Boss defeat theme music

### 6. `ui_sounds/`
- `level_up_select.wav` - Card selection sound
- `chest_open.wav` - Lucky chest opening animation
- `game_over.wav` - End of run feedback

## Audio Synthesis

Sound effects can be synthesized using:
- **OpenAL Soft** - Real-time audio rendering for game audio
- **PortAudio** - Cross-platform audio API
- **WASAPI (Windows)** - Direct audio output with low latency

Recommended settings:
- Sample rate: 44100 Hz (stereo)
- Bit depth: 32-bit floating point
- Format: WAV/PCM for easy import
- Volume normalization: Peak -6dB to leave headroom
