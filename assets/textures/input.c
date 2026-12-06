/* ============================================================================
 *  input.c -- Keyboard movement input
 * ========================================================================== */
#include "input.h"

void InitInput(VirtualJoystick *joy)
{
    memset(joy, 0, sizeof(*joy));
    joy->facingDir = (Vector2){ 1.0f, 0.0f };
}

void ResetInput(VirtualJoystick *joy)
{
    joy->active   = false;
    joy->moveDir  = (Vector2){ 0.0f, 0.0f };
}

void UpdateInput(VirtualJoystick *joy)
{
    Vector2 kb = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    kb.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  kb.y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  kb.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) kb.x += 1.0f;
    if (kb.x != 0.0f || kb.y != 0.0f) {
        kb = Vector2Normalize(kb);
        joy->facingDir = kb;
    }

    joy->active = false;
    joy->moveDir = kb;
}

Vector2 GetMoveVector(const VirtualJoystick *joy)
{
    return joy->moveDir;
}

void DrawVirtualJoystick(const VirtualJoystick *joy)
{
    if (!joy->active) return;                                       /* screen space, outside BeginMode2D */
    DrawCircleV(joy->origin, joy->maxRadius, ColorAlpha(WHITE, 0.08f));
    DrawRing(joy->origin, joy->maxRadius - 3.0f, joy->maxRadius, 0.0f, 360.0f, 48, ColorAlpha(WHITE, 0.25f));
    DrawCircleV(joy->current, 22.0f, ColorAlpha(WHITE, 0.6f));
}
