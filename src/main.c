#include <raylib.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#ifndef RAD2DEG
#define RAD2DEG (180.0f/3.14159265358979323846f)
#endif

// Hit shake: comment out the next line to switch from camera shake to enemy shake
#define HIT_SHAKE_CAMERA

typedef struct Enemy {
    Vector2 position;
    float speed;
    float rotation;
    float size;
    int health;
    int maxHealth;
    bool active;
    float hitTimer;
    float shakeTimer;
} Enemy;

static float GetRandomFloat(float min, float max) {
    return min + (float)rand() / ((float)RAND_MAX / (max - min));
}

static bool SpawnEnemy(Enemy *enemy, int screenWidth, int screenHeight, int maxEnemies, int maxSpeed, int enemyHealth, Vector2 playerPosition, Camera2D camera) {
    Vector2 topLeft = GetScreenToWorld2D((Vector2){0, 0}, camera);
    Vector2 bottomRight = GetScreenToWorld2D((Vector2){screenWidth, screenHeight}, camera);

    float vLeft = topLeft.x;
    float vRight = bottomRight.x;
    float vTop = topLeft.y;
    float vBottom = bottomRight.y;

    float margin = 50.0f;

    for (int i = 0; i < maxEnemies; i++) {
        if (!enemy[i].active) {
            int spawnSide = rand() % 4; // t,r,b,l
            Vector2 spawnPosition = {0, 0};
            switch (spawnSide) {
                case 0: // Top
                    spawnPosition.x = GetRandomFloat(vLeft - margin, vRight + margin);
                    spawnPosition.y = vTop - margin;
                    break;
                case 1: // Right
                    spawnPosition.x = vRight + margin;
                    spawnPosition.y = GetRandomFloat(vTop - margin, vBottom + margin);
                    break;
                case 2: // Bottom
                    spawnPosition.x = GetRandomFloat(vLeft - margin, vRight + margin);
                    spawnPosition.y = vBottom + margin;
                    break;
                case 3: // Left
                    spawnPosition.x = vLeft - margin;
                    spawnPosition.y = GetRandomFloat(vTop - margin, vBottom + margin);
                    break;
            }

            enemy[i].position = spawnPosition;
            float minSpeed = (float)maxSpeed * 0.65f;
            enemy[i].speed = GetRandomFloat(minSpeed, (float)maxSpeed);

            float dx = playerPosition.x - enemy[i].position.x;
            float dy = playerPosition.y - enemy[i].position.y;
            enemy[i].rotation = atan2f(dy, dx) * RAD2DEG;

            enemy[i].size = 50.0f;
            enemy[i].health = enemyHealth;
            enemy[i].maxHealth = enemyHealth;
            enemy[i].hitTimer = 0.0f;
            enemy[i].shakeTimer = 0.0f;
            enemy[i].active = true;
            return true;
        }
    }
    return false;
}

typedef struct Bullet {
    Vector2 position;
    Vector2 direction;
    float speed;
    float size;
    bool active;
} Bullet;

// Bullet
static void SpawnBullet(Bullet *bullet, Vector2 playerPosition, float rotation, int maxBullets, int bulletPerShoot) {
    const float spreadDeg = 12.0f;
    int spawned = 0;
    for (int i = 0; i < maxBullets && spawned < bulletPerShoot; i++) {
        if (!bullet[i].active) {
            float offset = (spawned - (bulletPerShoot - 1) / 2.0f) * spreadDeg;
            float angle = (rotation + offset) * (3.14159265358979323846f / 180.0f);
            bullet[i].position = playerPosition;
            bullet[i].direction.x = cosf(angle);
            bullet[i].direction.y = sinf(angle);
            bullet[i].speed = 500.0f;
            bullet[i].size = 10.0f;
            bullet[i].active = true;
            spawned++;
        }
    }
}

typedef enum PowerupType {
    PU_HEAL,
    PU_MAX_HEALTH,
    PU_FIRE_RATE,
    PU_SPEED,
    PU_TRIPLE,
    PU_RAPID,
    PU_MAGNET,
    PU_COUNT
} PowerupType;

typedef struct Powerup {
    Vector2 position;
    PowerupType type;
    float life;
    bool active;
} Powerup;

static Color PowerupColor(PowerupType t) {
    switch (t) {
        case PU_HEAL:       return (Color){ 46, 184, 92, 255 };
        case PU_MAX_HEALTH: return (Color){ 220, 70, 90, 255 };
        case PU_FIRE_RATE:  return (Color){ 240, 150, 30, 255 };
        case PU_SPEED:      return (Color){ 30, 180, 220, 255 };
        case PU_TRIPLE:     return (Color){ 150, 80, 220, 255 };
        case PU_RAPID:      return (Color){ 255, 70, 35, 255 };
        case PU_MAGNET:     return (Color){ 150, 80, 220, 255 };
        default:            return GRAY;
    }
}

static const char *PowerupLetter(PowerupType t) {
    switch (t) {
        case PU_HEAL:       return "+";
        case PU_MAX_HEALTH: return "H";
        case PU_FIRE_RATE:  return "F";
        case PU_SPEED:      return "S";
        case PU_TRIPLE:     return "3";
        case PU_RAPID:      return "R";
        case PU_MAGNET:     return "M";
        default:            return "?";
    }
}

static const char *PowerupName(PowerupType t) {
    switch (t) {
        case PU_HEAL:       return "RESTORED 2 HEALTH";
        case PU_MAX_HEALTH: return "MAX HEALTH +1";
        case PU_FIRE_RATE:  return "PERMANENT FIRE RATE +1";
        case PU_SPEED:      return "PERMANENT SPEED +25";
        case PU_TRIPLE:     return "TRIPLE SHOT";
        case PU_RAPID:      return "INSANE FIRE RATE";
        case PU_MAGNET:     return "POWER MAGNET";
        default:            return "";
    }
}

typedef struct ScreenShake {
    float timer;
    float duration;
    float magnitude;
} ScreenShake;

typedef struct Particle {
    Vector2 position;
    Vector2 velocity;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
} Particle;

static void SpawnParticles(Particle *particles, int maxParticles, Vector2 position,
                          int count, float minSpeed, float maxSpeed, float life,
                          float size, Color color) {
    int spawned = 0;
    for (int i = 0; i < maxParticles && spawned < count; i++) {
        if (particles[i].active) continue;

        float angle = GetRandomFloat(0.0f, 2.0f * PI);
        float speed = GetRandomFloat(minSpeed, maxSpeed);
        particles[i].position = position;
        particles[i].velocity = (Vector2){ cosf(angle) * speed, sinf(angle) * speed };
        particles[i].life = life;
        particles[i].maxLife = life;
        particles[i].size = size;
        particles[i].color = color;
        particles[i].active = true;
        spawned++;
    }
}

static void TriggerScreenShake(ScreenShake *shake, float duration, float magnitude) {
    if (magnitude >= shake->magnitude || shake->timer <= 0.0f) {
        shake->duration = duration;
        shake->magnitude = magnitude;
        shake->timer = duration;
    }
}

static void SpawnPowerup(Powerup *pu, int maxPowerups, Vector2 position, float lifetime) {
    for (int i = 0; i < maxPowerups; i++) {
        if (!pu[i].active) {
            pu[i].position = position;
            pu[i].type = (PowerupType)(rand() % PU_COUNT);
            pu[i].life = lifetime;
            pu[i].active = true;
            return;
        }
    }
}

void DrawOutlinedText(const char *text, int posX, int posY, int fontSize, Color color, int outlineSize, Color outlineColor) {
    DrawText(text, posX - outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY - outlineSize, fontSize, outlineColor);
    DrawText(text, posX - outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX + outlineSize, posY + outlineSize, fontSize, outlineColor);
    DrawText(text, posX, posY, fontSize, color);
}

int main(void){
    int wave = 1;
    int maxEnemies = 64;
    int enemiesPerWave = 5;
    int spawnedThisWave = 0;
    int baseEnemySpeed = 200;
    int score = 0;
    int startingFireRate = 3;
    int fireRate = startingFireRate;
    int maxFireRate = 8;
    int bulletPerShoot = 1;
    int maxBullets = 96;
    int isGameOver = 0;
    int isGameStarted = 0;
    float startTransitionDuration = 2.0f;
    float startTransitionTimer = startTransitionDuration;
    float introZoom = 2.8f;
    float countdownDuration = 3.0f;
    float countdownTimer = 0.0f;
    ScreenShake screenShake = { 0 };
    float gameOverTimer = 0.0f;
    float gameOverDuration = 1.2f;

    // Health
    int startingMaxHealth = 5;
    int maxHealth = startingMaxHealth;
    int maxHealthLimit = 12;
    int health = maxHealth;
    float invincibleDuration = 1.5f;
    float invincibleTimer = 0.0f;
    float flickerRate = 12.0f;

    // Powerups
    int maxPowerups = 8;
    float powerupDropChance = 0.18f;
    float powerupLifetime = 10.0f;
    float powerupRadius = 16.0f;
    float effectDuration = 5.0f;
    float rapidTimer = 0.0f;
    float tripleTimer = 0.0f;
    float magnetTimer = 0.0f;
    float startingSpeed = 260.0f;
    float speed = startingSpeed;
    float maxPlayerSpeed = 460.0f;
    float pickupRange = 48.0f;
    const char *pickupText = "";
    float pickupTextTimer = 0.0f;
    Color pickupTextColor = WHITE;

    // Banner
    float bannerDuration = 2.5f;
    float bannerTimer = 0.0f;

    InitWindow(1080, 720, "Survivor");
    SetTargetFPS(60);
    ToggleFullscreen();
    srand((unsigned int)time(NULL));

    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    Vector2 screenCenter = {screenW/ 2.0f, screenH/ 2.0f};

    Vector2 playerPosition = {screenW/2.0f, screenH/2.0f};
    Vector2 size = {50, 50};
    Vector2 origin = {size.x/2, size.y/2};
    float rotation = 0.0f;
    float cameraSmoothness = 5.0f;

    Enemy *enemy = (Enemy *)calloc(maxEnemies, sizeof(Enemy));
    float spawnTimer = 0.0f;

    Bullet *bullet = (Bullet *)calloc(maxBullets, sizeof(Bullet));
    float bulletTimer = 0.0f;

    Powerup *powerup = (Powerup *)calloc(maxPowerups, sizeof(Powerup));
    int maxParticles = 256;
    Particle *particles = (Particle *)calloc(maxParticles, sizeof(Particle));

    // Camera: offset stays at screen center, shake is applied only when drawing
    Camera2D camera = { 0 };
    camera.target = playerPosition;
    camera.offset = screenCenter;
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    while (!WindowShouldClose()){
        float dt = GetFrameTime();
        int activeEnemies = 0;
        float camAlpha = 1.0f - expf(-cameraSmoothness * dt);

        if (!isGameStarted && !isGameOver &&
            (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
            isGameStarted = 1;
            startTransitionTimer = startTransitionDuration;
            countdownTimer = 0.0f;
        }

        if (isGameStarted && !isGameOver) {
            if (startTransitionTimer > 0.0f) {
                startTransitionTimer -= dt;
                if (startTransitionTimer <= 0.0f) {
                    startTransitionTimer = 0.0f;
                    countdownTimer = countdownDuration;
                }
            } else if (countdownTimer > 0.0f) {
                countdownTimer -= dt;
                if (countdownTimer < 0.0f) countdownTimer = 0.0f;
                if (countdownTimer == 0.0f) bannerTimer = bannerDuration;
            }
        }

        if (screenShake.timer > 0.0f) {
            screenShake.timer -= dt;
            if (screenShake.timer < 0.0f) screenShake.timer = 0.0f;
        }

        // Particles (also run during game over)
        for (int i = 0; i < maxParticles; i++) {
            if (!particles[i].active) continue;

            particles[i].life -= dt;
            if (particles[i].life <= 0.0f) {
                particles[i].active = false;
                continue;
            }

            particles[i].velocity.x *= powf(0.08f, dt);
            particles[i].velocity.y *= powf(0.08f, dt);
            particles[i].position.x += particles[i].velocity.x * dt;
            particles[i].position.y += particles[i].velocity.y * dt;
        }

        if (isGameOver) {
            gameOverTimer += dt;
            if (gameOverTimer > gameOverDuration) gameOverTimer = gameOverDuration;
            if (IsKeyPressed(KEY_R) && gameOverTimer >= gameOverDuration * 0.6f) {
                // Reset
                memset(enemy, 0, maxEnemies * sizeof(Enemy));
                memset(bullet, 0, maxBullets * sizeof(Bullet));
                memset(powerup, 0, maxPowerups * sizeof(Powerup));
                memset(particles, 0, maxParticles * sizeof(Particle));
                wave = 1;
                enemiesPerWave = 5;
                spawnedThisWave = 0;
                score = 0;
                maxHealth = startingMaxHealth;
                health = maxHealth;
                fireRate = startingFireRate;
                speed = startingSpeed;
                pickupRange = 48.0f;
                rapidTimer = 0.0f;
                tripleTimer = 0.0f;
                magnetTimer = 0.0f;
                invincibleTimer = 0.0f;
                pickupTextTimer = 0.0f;
                bannerTimer = 0.0f;
                spawnTimer = 0.0f;
                bulletTimer = 0.0f;
                screenShake = (ScreenShake){ 0 };
                gameOverTimer = 0.0f;
                playerPosition = (Vector2){screenW/2.0f, screenH/2.0f};
                camera.target = playerPosition;
                camera.offset = screenCenter;
                camera.zoom = 1.0f;
                isGameOver = 0;
                isGameStarted = 1;
                startTransitionTimer = startTransitionDuration;
                countdownTimer = 0.0f;
            }
        } else if (isGameStarted && startTransitionTimer <= 0.0f && countdownTimer <= 0.0f) {
            if (pickupTextTimer > 0.0f) pickupTextTimer -= dt;
            if (bannerTimer > 0.0f) bannerTimer -= dt;
            if (rapidTimer > 0.0f) rapidTimer = fmaxf(0.0f, rapidTimer - dt);
            if (tripleTimer > 0.0f) tripleTimer = fmaxf(0.0f, tripleTimer - dt);
            if (magnetTimer > 0.0f) magnetTimer = fmaxf(0.0f, magnetTimer - dt);

            int currentFireRate = (rapidTimer > 0.0f) ? 15 : fireRate;
            int currentShots = (tripleTimer > 0.0f) ? 3 : bulletPerShoot;

            // WASD
            Vector2 dir = {0, 0};
            if (IsKeyDown(KEY_W)) dir.y -= 1.0f;
            if (IsKeyDown(KEY_S)) dir.y += 1.0f;
            if (IsKeyDown(KEY_A)) dir.x -= 1.0f;
            if (IsKeyDown(KEY_D)) dir.x += 1.0f;

            float dirLen = sqrtf(dir.x * dir.x + dir.y * dir.y);
            if (dirLen > 0.0f) {
                playerPosition.x += (dir.x / dirLen) * speed * dt;
                playerPosition.y += (dir.y / dirLen) * speed * dt;
            }

            // Camera follow
            camera.zoom = 1.0f;
            camera.offset = screenCenter;
            camera.target.x += (playerPosition.x - camera.target.x) * camAlpha;
            camera.target.y += (playerPosition.y - camera.target.y) * camAlpha;

            // Aim (uses updated camera)
            Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), camera);
            rotation = atan2f(mouse.y - playerPosition.y, mouse.x - playerPosition.x) * RAD2DEG;

            Vector2 topLeft = GetScreenToWorld2D((Vector2){0, 0}, camera);
            Vector2 bottomRight = GetScreenToWorld2D(
                (Vector2){(float)screenW, (float)screenH}, camera);

            // Invincibility
            if (invincibleTimer > 0.0f) {
                invincibleTimer -= dt;
                if (invincibleTimer < 0.0f) invincibleTimer = 0.0f;
            }

            // Enemy
            float spawnInterval = fmaxf(0.4f, 1.5f - (wave - 1) * 0.08f);
            int maxSpeed = baseEnemySpeed + (wave - 1) * 25;
            int enemyHealth = 3 + (wave - 1) / 4;
            spawnTimer += dt;
            if (spawnedThisWave < enemiesPerWave && spawnTimer >= spawnInterval) {
                if (SpawnEnemy(enemy, screenW, screenH, maxEnemies, maxSpeed, enemyHealth, playerPosition, camera)) {
                    spawnedThisWave++;
                    spawnTimer = 0.0f;
                }
            }

            // Bullet
            bulletTimer += dt;
            if (bulletTimer >= 1.0f / currentFireRate) {
                bulletTimer = 0.0f;
                SpawnBullet(bullet, playerPosition, rotation, maxBullets, currentShots);
            }

            for (int i = 0; i < maxEnemies; i++) {
                if (enemy[i].active) {
                    if (enemy[i].hitTimer > 0.0f) {
                        enemy[i].hitTimer = fmaxf(0.0f, enemy[i].hitTimer - dt);
                    }
                    if (enemy[i].shakeTimer > 0.0f) {
                        enemy[i].shakeTimer = fmaxf(0.0f, enemy[i].shakeTimer - dt);
                    }
                    float edx = playerPosition.x - enemy[i].position.x;
                    float edy = playerPosition.y - enemy[i].position.y;
                    float distance = sqrtf(edx * edx + edy * edy);
                    if (distance > 0) {
                        enemy[i].position.x += (edx / distance) * enemy[i].speed * dt;
                        enemy[i].position.y += (edy / distance) * enemy[i].speed * dt;
                        enemy[i].rotation = atan2f(edy, edx) * RAD2DEG;
                    }
                }
            }

            for (int i = 0; i < maxBullets; i++) {
                if (bullet[i].active) {
                    bullet[i].position.x += bullet[i].direction.x * bullet[i].speed * dt;
                    bullet[i].position.y += bullet[i].direction.y * bullet[i].speed * dt;

                    if (bullet[i].position.x < topLeft.x - bullet[i].size ||
                        bullet[i].position.x > bottomRight.x + bullet[i].size ||
                        bullet[i].position.y < topLeft.y - bullet[i].size ||
                        bullet[i].position.y > bottomRight.y + bullet[i].size) {
                        bullet[i].active = false;
                    }
                }
            }

            for (int i = 0; i < maxBullets; i++) {
                if (!bullet[i].active) continue;

                for (int j = 0; j < maxEnemies; j++) {
                    if (!enemy[j].active) continue;

                    Rectangle enemyRect = {
                        enemy[j].position.x - enemy[j].size / 2.0f,
                        enemy[j].position.y - enemy[j].size / 2.0f,
                        enemy[j].size,
                        enemy[j].size
                    };
                    if (CheckCollisionCircleRec(bullet[i].position, bullet[i].size, enemyRect)) {
                        bullet[i].active = false;
                        enemy[j].health--;
                        enemy[j].hitTimer = 0.12f;
#ifdef HIT_SHAKE_CAMERA
                        TriggerScreenShake(&screenShake, 0.06f, 1.0f);
#else
                        enemy[j].shakeTimer = 0.10f;
#endif
                        SpawnParticles(particles, maxParticles, enemy[j].position,
                                       4, 35.0f, 85.0f, 0.22f, 4.0f, RED);
                        if (enemy[j].health <= 0) {
                            SpawnParticles(particles, maxParticles, enemy[j].position,
                                           18, 90.0f, 220.0f, 0.55f, 6.0f, RED);
                            SpawnParticles(particles, maxParticles, enemy[j].position,
                                           8, 40.0f, 120.0f, 0.40f, 5.0f, ORANGE);
                            enemy[j].active = false;
                            score += 10;
#ifdef HIT_SHAKE_CAMERA
                            TriggerScreenShake(&screenShake, 0.08f, 1.5f);
#endif
                            // Drop
                            if (GetRandomFloat(0.0f, 1.0f) < powerupDropChance) {
                                SpawnPowerup(powerup, maxPowerups, enemy[j].position, powerupLifetime);
                            }
                        }
                        break;
                    }
                }
            }

            // Player hit
            float hitShrink = 6.0f;
            Rectangle playerHitbox = {
                playerPosition.x - size.x / 2.0f + hitShrink,
                playerPosition.y - size.y / 2.0f + hitShrink,
                size.x - hitShrink * 2.0f,
                size.y - hitShrink * 2.0f
            };
            if (invincibleTimer <= 0.0f) {
                for (int i = 0; i < maxEnemies; i++) {
                    if (!enemy[i].active) continue;

                    Rectangle enemyRect = {
                        enemy[i].position.x - enemy[i].size / 2.0f + hitShrink,
                        enemy[i].position.y - enemy[i].size / 2.0f + hitShrink,
                        enemy[i].size - hitShrink * 2.0f,
                        enemy[i].size - hitShrink * 2.0f
                    };
                    if (CheckCollisionRecs(playerHitbox, enemyRect)) {
                        SpawnParticles(particles, maxParticles, enemy[i].position,
                                       14, 70.0f, 180.0f, 0.45f, 5.0f, RED);
                        enemy[i].active = false;
                        health--;
                        invincibleTimer = invincibleDuration;
                        TriggerScreenShake(&screenShake, 0.35f, 10.0f);
                        if (health <= 0) {
                            health = 0;
                            isGameOver = 1;
                            gameOverTimer = 0.0f;
                            SpawnParticles(particles, maxParticles, playerPosition,
                                           30, 100.0f, 320.0f, 0.8f, 7.0f, RED);
                            TriggerScreenShake(&screenShake, 0.5f, 14.0f);
                        }
                        break;
                    }
                }
            }

            // Powerups
            for (int i = 0; i < maxPowerups; i++) {
                if (!powerup[i].active) continue;

                powerup[i].life -= dt;
                if (powerup[i].life <= 0.0f) {
                    powerup[i].active = false;
                    continue;
                }

                float toPlayerX = playerPosition.x - powerup[i].position.x;
                float toPlayerY = playerPosition.y - powerup[i].position.y;
                float distanceToPlayer = sqrtf(toPlayerX * toPlayerX + toPlayerY * toPlayerY);
                if (distanceToPlayer > 0.0f && distanceToPlayer <= pickupRange + powerupRadius) {
                    float pullSpeed = (magnetTimer > 0.0f) ? 720.0f : 220.0f;
                    float pullDistance = fminf(distanceToPlayer, pullSpeed * dt);
                    powerup[i].position.x += (toPlayerX / distanceToPlayer) * pullDistance;
                    powerup[i].position.y += (toPlayerY / distanceToPlayer) * pullDistance;
                }

                if (CheckCollisionCircleRec(powerup[i].position, powerupRadius, playerHitbox)) {
                    bool convertedToScore = false;
                    switch (powerup[i].type) {
                        case PU_HEAL:
                            if (health < maxHealth) {
                                health += 2;
                                if (health > maxHealth) health = maxHealth;
                            } else {
                                score += 50;
                                convertedToScore = true;
                            }
                            break;
                        case PU_MAX_HEALTH:
                            if (maxHealth < maxHealthLimit) {
                                maxHealth++;
                                health++;
                            } else {
                                score += 50;
                                convertedToScore = true;
                            }
                            break;
                        case PU_FIRE_RATE:
                            if (fireRate < maxFireRate) fireRate++;
                            else {
                                score += 50;
                                convertedToScore = true;
                            }
                            break;
                        case PU_SPEED:
                            if (speed < maxPlayerSpeed) {
                                speed += 25.0f;
                                if (speed > maxPlayerSpeed) speed = maxPlayerSpeed;
                            } else {
                                score += 50;
                                convertedToScore = true;
                            }
                            break;
                        case PU_TRIPLE: tripleTimer = effectDuration; break;
                        case PU_RAPID: rapidTimer = effectDuration; break;
                        case PU_MAGNET: magnetTimer = effectDuration; break;
                        default: break;
                    }
                    pickupText = convertedToScore ? "UPGRADE MAXED: +50 SCORE" : PowerupName(powerup[i].type);
                    pickupTextColor = PowerupColor(powerup[i].type);
                    pickupTextTimer = 1.5f;
                    powerup[i].active = false;
                }
            }

            for (int i = 0; i < maxEnemies; i++) {
                if (enemy[i].active) activeEnemies++;
            }

            if (spawnedThisWave == enemiesPerWave && activeEnemies == 0) {
                wave++;
                enemiesPerWave = 5 + (wave - 1) * 2;
                if (enemiesPerWave > maxEnemies) enemiesPerWave = maxEnemies;
                spawnedThisWave = 0;
                spawnTimer = 0.0f;
                bannerTimer = bannerDuration;
            }
        }

        if (isGameOver) {
            for (int i = 0; i < maxEnemies; i++) if (enemy[i].active) activeEnemies++;
        }

        // Draw
        BeginDrawing();

        bool introActive = isGameStarted && !isGameOver && startTransitionTimer > 0.0f;
        bool countdownActive = isGameStarted && !isGameOver &&
                               startTransitionTimer <= 0.0f && countdownTimer > 0.0f;
        float introProgress = 0.0f;
        Color backgroundColor = RAYWHITE;
        if (introActive) {
            introProgress = 1.0f - startTransitionTimer / startTransitionDuration;
            if (introProgress < 0.0f) introProgress = 0.0f;
            if (introProgress > 1.0f) introProgress = 1.0f;
            backgroundColor = ColorLerp(BLACK, RAYWHITE, introProgress);
        }
        ClearBackground(backgroundColor);

        float goProgress = isGameOver ? fminf(1.0f, gameOverTimer / gameOverDuration) : 0.0f;
        float goEase = goProgress * goProgress * (3.0f - 2.0f * goProgress);

        // Draw camera (copy so shake never leaks into game logic)
        Camera2D drawCamera = camera;
        drawCamera.offset = screenCenter;
        drawCamera.zoom = 1.0f;
        if (introActive) {
            float easedProgress = introProgress * introProgress * (3.0f - 2.0f * introProgress);
            drawCamera.zoom = 1.0f + (introZoom - 1.0f) * (1.0f - easedProgress);
        }
        if (isGameOver) {
            drawCamera.zoom = 1.0f + 0.12f * goEase; // slow push-in
        }
        if (screenShake.timer > 0.0f && screenShake.duration > 0.0f) {
            float intensity = screenShake.magnitude * screenShake.timer / screenShake.duration;
            drawCamera.offset.x += GetRandomFloat(-intensity, intensity);
            drawCamera.offset.y += GetRandomFloat(-intensity, intensity);
        }
        BeginMode2D(drawCamera);

        // Powerups
        for (int i = 0; i < maxPowerups; i++) {
            if (!powerup[i].active) continue;
            if (powerup[i].life < 3.0f && ((int)(powerup[i].life * 8.0f)) % 2 == 0) continue;

            float bob = sinf((float)GetTime() * 4.0f + (float)i) * 3.0f;
            Vector2 p = { powerup[i].position.x, powerup[i].position.y + bob };
            DrawCircleV(p, powerupRadius, PowerupColor(powerup[i].type));
            DrawCircleLines((int)p.x, (int)p.y, powerupRadius, WHITE);
            const char *letter = PowerupLetter(powerup[i].type);
            DrawText(letter, (int)p.x - MeasureText(letter, 20) / 2, (int)p.y - 10, 20, WHITE);
        }

        for (int i = 0; i < maxParticles; i++) {
            if (!particles[i].active) continue;

            float progress = particles[i].life / particles[i].maxLife;
            Color particleColor = Fade(particles[i].color, progress);
            DrawCircleV(particles[i].position, particles[i].size * progress, particleColor);
        }

        for (int i = 0; i < maxEnemies; i++) {
            if (enemy[i].active) {
                Vector2 drawPosition = enemy[i].position;
                if (enemy[i].shakeTimer > 0.0f) {
                    drawPosition.x += GetRandomFloat(-2.5f, 2.5f);
                    drawPosition.y += GetRandomFloat(-2.5f, 2.5f);
                }

                Rectangle enemyRect = { drawPosition.x, drawPosition.y, enemy[i].size, enemy[i].size };
                Color enemyColor = enemy[i].hitTimer > 0.0f
                    ? ColorLerp(BLUE, RED, enemy[i].hitTimer / 0.12f)
                    : BLUE;
                DrawRectanglePro(enemyRect, (Vector2){enemy[i].size/2, enemy[i].size/2}, enemy[i].rotation, enemyColor);
            }
        }

        for (int i = 0; i < maxBullets; i++) {
            if (bullet[i].active) {
                DrawCircleV(bullet[i].position, bullet[i].size, YELLOW);
            }
        }

        // Player
        if (!isGameOver) {
            bool flickerOn = (invincibleTimer <= 0.0f) ||
                             (((int)(invincibleTimer * flickerRate)) % 2 == 0);
            Color playerColor = flickerOn ? RED : Fade(RED, 0.2f);
            Rectangle playerRect = { playerPosition.x, playerPosition.y, size.x, size.y };
            DrawRectanglePro(playerRect, origin, rotation, playerColor);
        }

        EndMode2D();

        if (introActive) {
            float vignetteAlpha = 0.9f * (1.0f - introProgress);
            if (vignetteAlpha > 0.0f) {
                float radius = sqrtf((float)(screenW * screenW + screenH * screenH)) / 2.0f;
                DrawCircleGradient((Vector2){screenW / 2.0f, screenH / 2.0f}, radius,
                                   Fade(BLACK, 0.0f), Fade(BLACK, vignetteAlpha));
            }
        }

        if (!introActive && !countdownActive) {
        // Effects UI
        PowerupType timedTypes[] = { PU_TRIPLE, PU_RAPID, PU_MAGNET };
        float timedValues[] = { tripleTimer, rapidTimer, magnetTimer };
        int effectY = 18;
        for (int i = 0; i < 3; i++) {
            if (timedValues[i] <= 0.0f) continue;

            Rectangle effectPanel = { 18, (float)effectY, 250, 38 };
            DrawRectangleRounded(effectPanel, 0.22f, 8, Fade(BLACK, 0.72f));
            DrawRectangleRoundedLines(effectPanel, 0.22f, 8, Fade(WHITE, 0.3f));
            DrawRectangle(26, effectY + 6, 26, 26, PowerupColor(timedTypes[i]));
            const char *letter = PowerupLetter(timedTypes[i]);
            DrawText(letter, 39 - MeasureText(letter, 18) / 2, effectY + 10, 18, WHITE);
            DrawText(TextFormat("%s  %.1fs", PowerupName(timedTypes[i]), timedValues[i]),
                     60, effectY + 11, 16, RAYWHITE);
            effectY += 44;
        }

        // Stats
        Rectangle statsPanel = { (float)screenW - 218.0f, 18, 200, 82 };
        DrawRectangleRounded(statsPanel, 0.18f, 8, Fade(BLACK, 0.65f));
        DrawText(TextFormat("SCORE  %d", score), screenW - 204, 27, 18, RAYWHITE);
        DrawText(TextFormat("WAVE  %d", wave), screenW - 204, 50, 18, RAYWHITE);
        DrawText(TextFormat("ENEMIES  %d", activeEnemies + enemiesPerWave - spawnedThisWave),
                 screenW - 204, 73, 16, RAYWHITE);

        int healthSegmentWidth = 26;
        int healthSegmentGap = 5;
        int healthBarWidth = maxHealth * healthSegmentWidth + (maxHealth - 1) * healthSegmentGap;
        int healthBarX = (screenW - healthBarWidth) / 2;
        int healthBarY = screenH - 40;
        Rectangle healthPanel = {
            (float)healthBarX - 14.0f,
            (float)healthBarY - 30.0f,
            (float)healthBarWidth + 28.0f,
            60.0f
        };
        DrawRectangleRounded(healthPanel, 0.2f, 8, Fade(BLACK, 0.72f));
        const char *healthLabel = TextFormat("HEALTH  %d / %d", health, maxHealth);
        DrawText(healthLabel, (screenW - MeasureText(healthLabel, 15)) / 2,
                 healthBarY - 24, 15, RAYWHITE);
        for (int i = 0; i < maxHealth; i++) {
            Rectangle segment = {
                (float)(healthBarX + i * (healthSegmentWidth + healthSegmentGap)),
                (float)healthBarY,
                (float)healthSegmentWidth,
                18.0f
            };
            DrawRectangleRec(segment, i < health ? RED : BLACK);
            DrawRectangleLinesEx(segment, 1.0f, DARKGRAY);
        }

        // Pickup
        if (pickupTextTimer > 0.0f && !isGameOver) {
            float a = fminf(1.0f, pickupTextTimer / 0.5f);
            int toastWidth = MeasureText(pickupText, 20) + 38;
            int toastX = (screenW - toastWidth) / 2;
            int toastY = healthBarY - 72;
            Rectangle toast = { (float)toastX, (float)toastY, (float)toastWidth, 32 };
            DrawRectangleRounded(toast, 0.3f, 8, Fade(BLACK, 0.78f * a));
            DrawRectangle(toastX + 8, toastY + 7, 4, 18, Fade(pickupTextColor, a));
            DrawText(pickupText, toastX + 20, toastY + 7, 20, Fade(RAYWHITE, a));
        }

        // Banner
        if (bannerTimer > 0.0f && !isGameOver) {
            float elapsed = bannerDuration - bannerTimer;
            float a = fminf(1.0f, fminf(elapsed / 0.4f, bannerTimer / 0.6f));
            if (a < 0.0f) a = 0.0f;
            int bannerWidth = 420;
            int bannerHeight = 94;
            int bannerX = (screenW - bannerWidth) / 2;
            int bannerY = 20 + (int)((1.0f - a) * -28.0f);

            const char *title = TextFormat("WAVE %d", wave);
            const char *sub = TextFormat("%d enemies incoming", enemiesPerWave);
            Rectangle banner = { (float)bannerX, (float)bannerY, (float)bannerWidth, (float)bannerHeight };
            DrawRectangleRounded(banner, 0.16f, 10, Fade(BLACK, 0.82f * a));
            DrawRectangleRoundedLines(banner, 0.16f, 10, Fade(WHITE, 0.28f * a));
            DrawRectangle(bannerX + 18, bannerY + 8, bannerWidth - 36, 3, Fade(RED, a));
            DrawRectangle(bannerX + 18, bannerY + bannerHeight - 11, bannerWidth - 36, 3, Fade(RED, a));
            DrawText(title, bannerX + 26, bannerY + 18, 34, Fade(RAYWHITE, a));
            DrawText(sub, bannerX + 26, bannerY + 58, 18, Fade(LIGHTGRAY, a));
        }
        }

        if (isGameOver) {
            // Vignette + dim
            float radius = sqrtf((float)(screenW * screenW + screenH * screenH)) / 2.0f;
            DrawCircleGradient((Vector2){screenW / 2.0f, screenH / 2.0f}, radius,
                               Fade(BLACK, 0.0f), Fade(BLACK, 0.95f * goEase));
            DrawRectangle(0, 0, screenW, screenH, Fade(BLACK, 0.55f * goEase));

            // Text fades in late
            float ta = fminf(1.0f, fmaxf(0.0f, (goProgress - 0.5f) / 0.5f));
            const char *title = "GAME OVER";
            const char *sub = TextFormat("Score: %d   Wave: %d", score, wave);
            const char *hint = "Press R to restart";
            DrawText(title, (screenW - MeasureText(title, 64)) / 2, screenH/ 2 - 80, 64, Fade(RAYWHITE, ta));
            DrawText(sub, (screenW - MeasureText(sub, 28)) / 2, screenH / 2, 28, Fade(RAYWHITE, ta));
            DrawText(hint, (screenW - MeasureText(hint, 24)) / 2, screenH / 2 + 50, 24, Fade(LIGHTGRAY, ta));
        } else if (countdownTimer > 0.0f) {
            int count = (int)ceilf(countdownTimer);
            const char *number = TextFormat("%d", count);
            DrawOutlinedText(number, (screenW - MeasureText(number, 120)) / 2, (screenH - 120) / 2, 120, RAYWHITE, 3, BLACK);
        }

        // Debug
        DrawCircle(screenCenter.x,screenCenter.y,10.0f,GREEN);

        EndDrawing();
    }

    free(enemy);
    free(bullet);
    free(powerup);
    free(particles);
    CloseWindow();
    return 0;
}