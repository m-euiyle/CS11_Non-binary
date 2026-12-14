# PRD 01: Controls & Floating Virtual Joystick System

**Module Owner:** `src/input.c`, `src/input.h`  
**Dependencies:** `raylib.h`, `raymath.h`, `game_types.h`

---

## 1. Overview & Objective
Replicate the responsive, one-thumb floating virtual joystick from *Survivor.io* while maintaining full desktop keyboard (`WASD`/Arrow) parity. In addition to driving player translation, this system tracks the player's last non-zero movement vector (`facingDir`), which governs directional weapons (Shotgun, Katana, Brick, Void Power).

---

## 2. Functional Requirements

### 2.1 Floating Virtual Joystick (Touch & Mouse)
* **Dynamic Anchoring:** Pressing/touching anywhere on the screen (`IsMouseButtonPressed(MOUSE_LEFT_BUTTON)` or `GetTouchPointCount() > 0`) records the screen-space anchor coordinate (`joyOrigin`).
* **Deadzone & Clamping:**
  * Define a deadzone radius ($R_{\text{dead}} = 8.0\text{ px}$) to prevent accidental micro-drift.
  * Define a maximum drag radius ($R_{\text{max}} = 65.0\text{ px}$). If the drag distance exceeds $R_{\text{max}}$, clamp the visual nub position to the outer ring while outputting a unit-length (`1.0f`) movement vector.
* **Release Behavior:** Upon releasing the mouse button or lifting the touch point, `joyActive` becomes `false`, `moveDir` resets to `{0.0f, 0.0f}`, and `facingDir` **retains its last valid unit vector**.

### 2.2 Desktop Keyboard Fallback
* Poll `KEY_W/A/S/D` and `KEY_UP/DOWN/LEFT/RIGHT`.
* Normalize diagonal input (`Vector2Normalize`) so diagonal speed never exceeds $1.0 \times \text{player.speed}$.
* If both keyboard and virtual joystick are used simultaneously, prioritize whichever input was activated most recently.

### 2.3 Visual Feedback Overlay
* Render a translucent outer ring (`ColorAlpha(WHITE, 0.25f)`) at `joyOrigin` and an inner solid nub (`ColorAlpha(WHITE, 0.6f)`) at the clamped `joyCurrent` position in screen space (outside `BeginMode2D()`).

---

## 3. C Data Structures & API Contract

```c
typedef struct {
    bool active;
    Vector2 origin;       // Screen-space anchor where touch/click started
    Vector2 current;      // Current clamped drag position
    Vector2 moveDir;      // Normalized [-1, 1] movement vector (0,0 when idle)
    Vector2 facingDir;    // Last non-zero normalized direction (defaults to {1, 0})
    float maxRadius;      // Default: 65.0f
    float deadzone;       // Default: 8.0f
} VirtualJoystick;

void InitInput(VirtualJoystick *joy);
void UpdateInput(VirtualJoystick *joy);
void DrawVirtualJoystick(const VirtualJoystick *joy);
```

---

## 4. Acceptance Criteria
1. Clicking anywhere on the canvas spawns the joystick centered directly under the cursor without snapping the player.
2. Releasing the cursor stops player movement immediately while keeping directional weapons aimed in the last direction of travel.
3. Movement speed is identical horizontally, vertically, and diagonally at $60\text{ FPS}$.