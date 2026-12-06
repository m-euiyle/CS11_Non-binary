/* ============================================================================
 *  main.c -- Entry point for Survivor.io Clone (raylib)
 * ========================================================================== */
#include "game_types.h"
#include "input.h"
#include "entities.h"
#include "weapons.h"
#include "wave_director.h"
#include "map.h"
#include "renderer.h"
#include "save_system.h"
#include "spatial_grid.h"

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 720
#define FPS           60

static Rectangle GetLevelUpCardRect(int index)
{
    const float cardWidth = 340.0f;
    const float cardHeight = 250.0f;
    const float gap = 20.0f;
    float totalWidth = cardWidth * 3.0f + gap * 2.0f;
    float startX = ((float)GetScreenWidth() - totalWidth) * 0.5f;

    return (Rectangle){ startX + (cardWidth + gap) * (float)index,
                        ((float)GetScreenHeight() - cardHeight) * 0.5f + 35.0f,
                        cardWidth, cardHeight };
}

static void ChooseLevelUpCard(GameWorld *world, int index)
{
    ApplyUpgradeCard(world, &world->draft[index]);
    world->pendingLevelUps--;

    if (world->pendingLevelUps > 0) {
        BuildLevelUpDraft(world);
    } else {
        world->state = STATE_PLAYING;
        ResetInput(&world->input);
    }
}

static void UpdateLevelUpScreen(GameWorld *world)
{
    static const KeyboardKey choiceKeys[3] = { KEY_ONE, KEY_TWO, KEY_THREE };
    for (int i = 0; i < 3; i++) {
        Rectangle rect = GetLevelUpCardRect(i);
        if (IsKeyPressed(choiceKeys[i]) ||
            (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
             CheckCollisionPointRec(GetMousePosition(), rect))) {
            ChooseLevelUpCard(world, i);
            return;
        }
    }
}

static void UpdateGame(GameWorld *world, float dt)
{
    if (world->state == STATE_LEVEL_UP) {
        UpdateLevelUpScreen(world);
        return;
    }
    if (world->state != STATE_PLAYING) return;

    UpdatePlayer(world, dt);
    UpdateWaveDirector(world, dt);
    BuildSpatialGrids(world);
    UpdateWeapons(world, dt);
    UpdateZones(world, dt);
    UpdateProjectiles(world, dt);
    UpdateGems(world, dt);
    UpdatePickups(world, dt);
    UpdateEffects(world, dt);
    UpdateDamageNumbers(world, dt);
    ResolveCollisions(world, dt);
    UpdateGameCamera(world, dt);

    if (world->pendingLevelUps > 0) {
        BuildLevelUpDraft(world);
        world->state = STATE_LEVEL_UP;
        ResetInput(&world->input);
    }
}

static void DrawLevelUpScreen(const GameWorld *world)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  (Color){ 8, 12, 20, 220 });
    const char *title = "LEVEL UP!";
    DrawText(title, (GetScreenWidth() - MeasureText(title, 42)) / 2,
             95, 42, GOLD);
    const char *hint = "Choose a weapon or upgrade  |  Press 1, 2, or 3";
    DrawText(hint, (GetScreenWidth() - MeasureText(hint, 20)) / 2,
             155, 20, RAYWHITE);

    for (int i = 0; i < world->draftCount; i++) {
        const UpgradeCard *card = &world->draft[i];
        Rectangle rect = GetLevelUpCardRect(i);
        Color accent = CardColor(card);

        DrawRectangleRec(rect, (Color){ 25, 32, 45, 255 });
        DrawRectangleLinesEx(rect, 3.0f, accent);
        DrawText(CardTag(card), (int)rect.x + 22, (int)rect.y + 22,
                 18, accent);
        DrawText(CardTitle(card), (int)rect.x + 22, (int)rect.y + 62,
                 25, RAYWHITE);
        DrawText(CardDescription(card), (int)rect.x + 22, (int)rect.y + 112,
                 18, LIGHTGRAY);
        DrawText(TextFormat("[%d]", i + 1),
                 (int)(rect.x + rect.width - 55), (int)(rect.y + rect.height - 42),
                 24, GOLD);
    }
}

static void DrawHudPanel(Rectangle bounds)
{
    DrawRectangleRec(bounds, ColorAlpha((Color){ 10, 16, 26, 255 }, 0.88f));
    DrawRectangleLinesEx(bounds, 1.0f, ColorAlpha((Color){ 120, 145, 170, 255 }, 0.55f));
}

static void DrawHudBar(Rectangle bounds, float ratio, Color fill)
{
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangleRec(bounds, (Color){ 35, 44, 56, 255 });
    DrawRectangleRec((Rectangle){ bounds.x, bounds.y, bounds.width * ratio, bounds.height }, fill);
    DrawRectangleLinesEx(bounds, 1.0f, ColorAlpha(WHITE, 0.4f));
}

static void DrawHud(const GameWorld *world)
{
    const float margin = 20.0f;
    const float panelHeight = 76.0f;
    const float healthPanelWidth = 280.0f;
    const float weaponPanelWidth = 300.0f;
    const float panelGap = 20.0f;
    float screenWidth = (float)GetScreenWidth();

    Rectangle healthPanel = { margin, 18.0f, healthPanelWidth, panelHeight };
    DrawHudPanel(healthPanel);
    DrawText(TextFormat("HP  %.0f / %.0f", world->player.hp, world->player.maxHp),
             (int)healthPanel.x + 14, (int)healthPanel.y + 10, 16, RAYWHITE);
    DrawText(TextFormat("KILLS  %d", world->player.kills),
             (int)(healthPanel.x + healthPanel.width - 92.0f),
             (int)healthPanel.y + 12, 13, LIGHTGRAY);
    float hpRatio = world->player.maxHp > 0.0f
        ? world->player.hp / world->player.maxHp : 0.0f;
    Color hpColor = hpRatio > 0.5f ? (Color){ 65, 205, 115, 255 }
        : hpRatio > 0.25f ? (Color){ 235, 175, 55, 255 }
        : (Color){ 230, 75, 75, 255 };
    DrawHudBar((Rectangle){ healthPanel.x + 14.0f, healthPanel.y + 42.0f,
                            healthPanel.width - 28.0f, 18.0f },
               hpRatio, hpColor);

    Rectangle weaponPanel = { screenWidth - weaponPanelWidth - margin,
                              18.0f, weaponPanelWidth, 142.0f };
    DrawHudPanel(weaponPanel);
    DrawText("EQUIPPED WEAPONS", (int)weaponPanel.x + 14,
             (int)weaponPanel.y + 9, 14, (Color){ 175, 195, 220, 255 });

    int equippedCount = 0;
    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) {
        const WeaponSlot *weapon = &world->player.weapons[i];
        if (weapon->level <= 0) continue;

        int rowY = (int)weaponPanel.y + 32 + equippedCount * 17;
        const char *rank = weapon->isFusion ? "FUSION"
            : weapon->isEvo ? "EVO" : TextFormat("LV %d", weapon->level);
        Color nameColor = weapon->isFusion
            ? (Color){ 205, 175, 255, 255 }
            : weapon->isEvo ? GOLD : RAYWHITE;
        DrawText(GetWeaponDisplayName(weapon), (int)weaponPanel.x + 14,
                 rowY, 14, nameColor);
        DrawText(rank,
                 (int)(weaponPanel.x + weaponPanel.width - 14.0f - MeasureText(rank, 12)),
                 rowY + 1, 12, ColorAlpha(nameColor, 0.9f));
        equippedCount++;
    }

    if (equippedCount == 0) {
        DrawText("No weapons equipped", (int)weaponPanel.x + 14,
                 (int)weaponPanel.y + 42, 14, LIGHTGRAY);
    }

    float levelX = margin + healthPanelWidth + panelGap;
    float levelWidth = weaponPanel.x - panelGap - levelX;
    Rectangle levelPanel = { levelX, 18.0f, levelWidth, panelHeight };
    DrawHudPanel(levelPanel);
    DrawText(TextFormat("LEVEL %d", world->player.level),
             (int)levelPanel.x + 14, (int)levelPanel.y + 10, 16, RAYWHITE);
    DrawText(TextFormat("XP  %d / %d", world->player.xp, world->player.xpToNext),
             (int)(levelPanel.x + levelPanel.width - 112.0f),
             (int)levelPanel.y + 12, 13, LIGHTGRAY);
    float xpRatio = world->player.xpToNext > 0
        ? (float)world->player.xp / (float)world->player.xpToNext : 0.0f;
    DrawHudBar((Rectangle){ levelPanel.x + 14.0f, levelPanel.y + 42.0f,
                            levelPanel.width - 28.0f, 18.0f },
               xpRatio, (Color){ 75, 175, 245, 255 });
}

static void DrawGameEffect(const Fx *fx)
{
    float progress = fx->maxLife > 0.0f
        ? 1.0f - fx->life / fx->maxLife : 1.0f;
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    float alpha = 1.0f - progress;
    Color color = ColorAlpha(fx->color, alpha);
    float radius = fx->radius * (0.45f + 0.55f * progress);

    switch (fx->kind) {
        case FX_RING:
            DrawRing(fx->position, fmaxf(0.0f, radius - 3.0f), radius,
                     0.0f, 360.0f, 32, color);
            break;
        case FX_POP:
            DrawCircleV(fx->position, fmaxf(2.0f, radius * 0.3f),
                        ColorAlpha(fx->color, alpha * 0.25f));
            DrawRing(fx->position, fmaxf(0.0f, radius - 3.0f), radius,
                     0.0f, 360.0f, 20, color);
            break;
        case FX_BOLT: {
            Vector2 delta = Vector2Subtract(fx->endPos, fx->position);
            Vector2 perpendicular = Vector2Normalize((Vector2){ -delta.y, delta.x });
            Vector2 previous = fx->position;
            const int segments = 7;
            for (int i = 1; i <= segments; i++) {
                float t = (float)i / (float)segments;
                Vector2 point = Vector2Add(
                    Vector2Lerp(fx->position, fx->endPos, t),
                    Vector2Scale(perpendicular,
                        i == segments ? 0.0f : sinf((float)i * 8.7f) * 13.0f));
                DrawLineEx(previous, point, 4.0f, color);
                DrawLineEx(previous, point, 1.5f,
                           ColorAlpha(WHITE, alpha * 0.9f));
                previous = point;
            }
        } break;
        case FX_SLAM:
            DrawCircleV(fx->position, radius * 0.38f,
                        ColorAlpha(fx->color, alpha * 0.22f));
            DrawRing(fx->position, fmaxf(0.0f, radius - 5.0f), radius,
                     0.0f, 360.0f, 28, color);
            for (int i = 0; i < 8; i++) {
                float angle = (2.0f * PI * (float)i) / 8.0f;
                Vector2 direction = Vec2FromAngle(angle);
                DrawLineEx(Vector2Add(fx->position,
                                      Vector2Scale(direction, radius * 0.45f)),
                           Vector2Add(fx->position,
                                      Vector2Scale(direction, radius)),
                           2.0f, color);
            }
            break;
        case FX_SLASH: {
            Vector2 direction = Vector2Subtract(fx->endPos, fx->position);
            float angle = atan2f(direction.y, direction.x) * RAD2DEG;
            float sweep = (progress - 0.5f) * 28.0f;
            DrawRing(fx->position, radius * 0.68f, radius,
                     angle - 55.0f + sweep, angle + 55.0f + sweep,
                     20, color);
        } break;
        case FX_MUZZLE: {
            Vector2 direction = Vector2Subtract(fx->endPos, fx->position);
            float angle = atan2f(direction.y, direction.x);
            float rayLength = radius * (0.7f + 0.3f * progress);
            DrawCircleV(fx->position, radius * 0.14f,
                        ColorAlpha(fx->color, alpha * 0.6f));
            for (int i = -2; i <= 2; i++) {
                Vector2 ray = Vec2FromAngle(angle + (float)i * 0.2f);
                DrawLineEx(Vector2Add(fx->position, Vector2Scale(ray, 5.0f)),
                           Vector2Add(fx->position,
                                      Vector2Scale(ray, rayLength)),
                           i == 0 ? 3.0f : 1.5f, color);
            }
        } break;
        case FX_AURA:
            DrawRing(fx->position, fmaxf(0.0f, radius - 4.0f), radius,
                     0.0f, 360.0f, 36, color);
            break;
    }
}

static void DrawGame(const GameWorld *world)
{
    BeginDrawing();
    ClearBackground(BLACK);

    BeginMode2D(world->camera);
    DrawMapBackground(world);

    for (int i = 0; i < MAX_ENEMIES; i++) {
        const Enemy *enemy = &world->enemies[i];
        if (!enemy->active) continue;

        Color color = RED;
        if (enemy->type == ENEMY_BAT) color = PURPLE;
        if (enemy->type == ENEMY_BRUTE) color = MAROON;
        if (enemy->type == ENEMY_RING) color = ORANGE;
        DrawCircleV(enemy->position, enemy->radius, color);
    }

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *projectile = &world->projectiles[i];
        if (!projectile->active) continue;
        DrawCircleV(projectile->position, projectile->radius,
                    projectile->fromPlayer ? YELLOW : PINK);
    }

    for (int i = 0; i < MAX_GEMS; i++) {
        const XpGem *gem = &world->gems[i];
        if (gem->active) DrawCircleV(gem->position, 5.0f, SKYBLUE);
    }

    for (int i = 0; i < MAX_PICKUPS; i++) {
        const WorldPickup *pickup = &world->pickups[i];
        if (pickup->active) DrawCircleV(pickup->position, pickup->radius, GOLD);
    }

    for (int i = 0; i < MAX_PROPS; i++) {
        const DestructibleProp *prop = &world->props[i];
        if (prop->active) DrawRectangleV(
            (Vector2){ prop->position.x - prop->radius,
                       prop->position.y - prop->radius },
            (Vector2){ prop->radius * 2.0f, prop->radius * 2.0f },
            GRAY);
    }

    for (int i = 0; i < MAX_FX; i++) {
        const Fx *fx = &world->fx[i];
        if (fx->active) DrawGameEffect(fx);
    }

    for (int i = 0; i < MAX_WEAPON_SLOTS; i++) {
        const WeaponSlot *weapon = &world->player.weapons[i];
        if (weapon->level <= 0 || weapon->id != WPN_GUARDIAN ||
            !GuardianIsActive(weapon)) continue;

        for (int orb = 0; orb < weapon->projectileCount; orb++) {
            Vector2 position = GuardianOrbPosition(&world->player, weapon, orb);
            DrawCircleV(position, 18.0f, ColorAlpha(GOLD, 0.2f));
            DrawCircleV(position, 11.0f, (Color){ 255, 220, 100, 255 });
            DrawCircleLinesV(position, 18.0f, ColorAlpha(WHITE, 0.8f));
        }
    }

    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        const DamageText *text = &world->texts[i];
        if (text->active) {
            DrawText(TextFormat("%d", text->value),
                     (int)text->position.x, (int)text->position.y,
                     text->crit ? 20 : 16, text->color);
        }
    }

    if (world->boss.active) {
        DrawCircleV(world->boss.position, world->boss.radius, DARKPURPLE);
    }

    DrawCircleV(world->player.position, world->player.radius, BLUE);
    EndMode2D();

    DrawHud(world);
    DrawText("Move: WASD / arrows    Aim: nearest enemy",
             20, GetScreenHeight() - 30, 18, WHITE);

    if (world->bannerTimer > 0.0f) {
        DrawText(world->bannerText,
                 (GetScreenWidth() - MeasureText(world->bannerText, 32)) / 2,
                 100, 32, WHITE);
    }

    if (world->state == STATE_LEVEL_UP) DrawLevelUpScreen(world);

    EndDrawing();
}

int main(void)
{
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Survivor.io Clone");
    SetTargetFPS(FPS);

    SaveData save;
    if (!LoadPlayerSave(&save)) {
        InitDefaultSave(&save);
    }

    GameWorld world;
    InitGameWorld(&world, &save, save.selectedChapter);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        UpdateGame(&world, dt);
        DrawGame(&world);
    }

    WritePlayerSave(&save);
    CloseWindow();
    return 0;
}

