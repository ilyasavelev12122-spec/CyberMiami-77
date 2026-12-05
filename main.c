#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768
#define MAX_BULLETS 200
#define MAX_ENEMIES 15
#define MAX_PARTICLES 500
#define MAX_BARRELS 5

typedef struct { Vector2 pos; Vector2 vel; bool active; float damage; Color color; } Bullet;
typedef struct { Vector2 pos; bool alive; float shootTimer; float hp; } Enemy;
typedef struct { Vector2 pos; Vector2 vel; float life; float maxLife; Color color; } Particle;
typedef struct { Vector2 pos; bool active; float hp; } Barrel;

int main(void) {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hotline Miami: Night City 2077 - V");
    SetTargetFPS(60);

    Vector2 playerPos = { 512, 384 };
    float playerSpeed = 400.0f;
    int playerHealth = 100;
    int currentWeapon = 0;
    
    // Способности (без прыжков, только рывок и импланты)
    float dashCooldown = 0;
    float sandevistanCooldown = 0;
    float hackCooldown = 0;
    bool sandevistanActive = false;
    float sandevistanTimer = 0;

    float weaponFireRate[] = { 0.2f, 0.8f, 0.1f };
    int weaponDamage[] = { 20, 60, 15 };
    int weaponSpread[] = { 0, 5, 2 };

    // Враги (Солдаты Арасаки)
    Enemy enemies[MAX_ENEMIES];
    for (int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].pos = (Vector2){ rand() % SCREEN_WIDTH, rand() % SCREEN_HEIGHT };
        enemies[i].alive = true;
        enemies[i].shootTimer = 1.0f + (rand() % 100) / 100.0f;
        enemies[i].hp = 40;
    }

    Barrel barrels[MAX_BARRELS] = {
        {{200, 200}, true, 30}, {{800, 200}, true, 30}, {{200, 600}, true, 30},
        {{800, 600}, true, 30}, {{512, 100}, true, 30}
    };

    Bullet bullets[MAX_BULLETS] = {0};
    Particle particles[MAX_PARTICLES] = {0};

    bool gameOver = false;
    bool victory = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (sandevistanActive) {
            dt *= 0.2f;
            sandevistanTimer -= GetFrameTime();
            if (sandevistanTimer <= 0) sandevistanActive = false;
        }

        if (!gameOver && !victory) {
            // Движение (Без прыжков)
            Vector2 moveDir = { 0, 0 };
            if (IsKeyDown(KEY_W)) moveDir.y -= 1;
            if (IsKeyDown(KEY_S)) moveDir.y += 1;
            if (IsKeyDown(KEY_A)) moveDir.x -= 1;
            if (IsKeyDown(KEY_D)) moveDir.x += 1;

            if (moveDir.x != 0 || moveDir.y != 0) {
                float len = sqrtf(moveDir.x * moveDir.x + moveDir.y * moveDir.y);
                moveDir.x /= len; moveDir.y /= len;
            }

            // Рывок (Dash)
            if (dashCooldown > 0) dashCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_SPACE) && dashCooldown <= 0) {
                playerPos.x += moveDir.x * 150;
                playerPos.y += moveDir.y * 150;
                dashCooldown = 0.5f;
            }

            playerPos.x += moveDir.x * playerSpeed * dt;
            playerPos.y += moveDir.y * playerSpeed * dt;

            if (playerPos.x < 20) playerPos.x = 20;
            if (playerPos.x > SCREEN_WIDTH - 20) playerPos.x = SCREEN_WIDTH - 20;
            if (playerPos.y < 20) playerPos.y = 20;
            if (playerPos.y > SCREEN_HEIGHT - 20) playerPos.y = SCREEN_HEIGHT - 20;

            // Sandevistan (Замедление времени)
            if (sandevistanCooldown > 0) sandevistanCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_LEFT_SHIFT) && sandevistanCooldown <= 0) {
                sandevistanActive = true;
                sandevistanTimer = 2.0f;
                sandevistanCooldown = 8.0f;
            }

            // Hack (Взрыв всех врагов)
            if (hackCooldown > 0) hackCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_Q) && hackCooldown <= 0) {
                for (int i = 0; i < MAX_ENEMIES; i++) {
                    if (enemies[i].alive) {
                        enemies[i].alive = false;
                        for (int p = 0; p < 20; p++) {
                            for(int pp = 0; pp < MAX_PARTICLES; pp++) {
                                if(particles[pp].life <= 0) {
                                    particles[pp].pos = enemies[i].pos;
                                    particles[pp].vel = (Vector2){ (rand()%200-100)*3, (rand()%200-100)*3 };
                                    particles[pp].life = 1.0f;
                                    particles[pp].maxLife = 1.0f;
                                    particles[pp].color = (rand() % 2 == 0) ? PINK : CYAN;
                                    break;
                                }
                            }
                        }
                    }
                }
                hackCooldown = 10.0f;
            }

            // Оружие
            if (IsKeyPressed(KEY_ONE)) currentWeapon = 0;
            if (IsKeyPressed(KEY_TWO)) currentWeapon = 1;
            if (IsKeyPressed(KEY_THREE)) currentWeapon = 2;

            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                static float shootTimer = 0;
                shootTimer -= dt;
                if (shootTimer <= 0) {
                    Vector2 mouse = GetMousePosition();
                    float angle = atan2f(mouse.y - playerPos.y, mouse.x - playerPos.x);
                    for (int i = 0; i < MAX_BULLETS; i++) {
                        if (!bullets[i].active) {
                            bullets[i].pos = playerPos;
                            float spread = ((float)(rand() % 100) / 100.0f - 0.5f) * (weaponSpread[currentWeapon] * 0.1f);
                            float finalAngle = angle + spread;
                            bullets[i].vel.x = cosf(finalAngle) * 1500.0f;
                            bullets[i].vel.y = sinf(finalAngle) * 1500.0f;
                            bullets[i].active = true;
                            bullets[i].damage = weaponDamage[currentWeapon];
                            bullets[i].color = CYAN;
                            break;
                        }
                    }
                    shootTimer = weaponFireRate[currentWeapon];
                }
            }

            // Логика пуль
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    bullets[i].pos.x += bullets[i].vel.x * dt;
                    bullets[i].pos.y += bullets[i].vel.y * dt;

                    if (bullets[i].pos.x < 0 || bullets[i].pos.x > SCREEN_WIDTH || bullets[i].pos.y < 0 || bullets[i].pos.y > SCREEN_HEIGHT) {
                        bullets[i].active = false;
                    }

                    for (int b = 0; b < MAX_BARRELS; b++) {
                        if (barrels[b].active && CheckCollisionCircles(bullets[i].pos, 5, barrels[b].pos, 20)) {
                            barrels[b].hp -= bullets[i].damage;
                            bullets[i].active = false;
                            if (barrels[b].hp <= 0) {
                                barrels[b].active = false;
                                for (int e = 0; e < MAX_ENEMIES; e++) {
                                    if (enemies[e].alive && CheckCollisionCircles(barrels[b].pos, 100, enemies[e].pos, 15)) {
                                        enemies[e].alive = false;
                                        // Взрыв
                                    }
                                }
                                if (CheckCollisionCircles(barrels[b].pos, 100, playerPos, 10)) playerHealth -= 50;
                            }
                        }
                    }

                    for (int e = 0; e < MAX_ENEMIES; e++) {
                        if (enemies[e].alive && CheckCollisionCircles(bullets[i].pos, 5, enemies[e].pos, 15)) {
                            enemies[e].hp -= bullets[i].damage;
                            bullets[i].active = false;
                            if (enemies[e].hp <= 0) {
                                enemies[e].alive = false;
                                for (int p = 0; p < 15; p++) {
                                    for(int pp = 0; pp < MAX_PARTICLES; pp++) {
                                        if(particles[pp].life <= 0) {
                                            particles[pp].pos = enemies[e].pos;
                                            particles[pp].vel = (Vector2){ (rand()%200-100)*3, (rand()%200-100)*3 };
                                            particles[pp].life = 0.5f + (rand()%100)/100.0f;
                                            particles[pp].maxLife = particles[pp].life;
                                            particles[pp].color = RED;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Враги (Арасака)
            int aliveEnemies = 0;
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (enemies[e].alive) {
                    aliveEnemies++;
                    float dx = playerPos.x - enemies[e].pos.x;
                    float dy = playerPos.y - enemies[e].pos.y;
                    float dist = sqrtf(dx*dx + dy*dy);
                    
                    if (dist > 200) {
                        enemies[e].pos.x += (dx / dist) * 100.0f * dt;
                        enemies[e].pos.y += (dy / dist) * 100.0f * dt;
                    }

                    enemies[e].shootTimer -= dt;
                    if (enemies[e].shootTimer <= 0 && dist < 400) {
                        float angle = atan2f(dy, dx);
                        for (int b = 0; b < MAX_BULLETS; b++) {
                            if (!bullets[b].active) {
                                bullets[b].pos = enemies[e].pos;
                                bullets[b].vel.x = cosf(angle) * 800.0f;
                                bullets[b].vel.y = sinf(angle) * 800.0f;
                                bullets[b].active = true;
                                bullets[b].damage = 10;
                                bullets[b].color = RED;
                                break;
                            }
                        }
                        enemies[e].shootTimer = 1.2f;
                    }

                    for (int b = 0; b < MAX_BULLETS; b++) {
                        if (bullets[b].active && bullets[b].damage == 10 && CheckCollisionCircles(bullets[b].pos, 5, playerPos, 12)) {
                            playerHealth -= 10;
                            bullets[b].active = false;
                        }
                    }
                }
            }
            if (aliveEnemies == 0) victory = true;

            for (int i = 0; i < MAX_PARTICLES; i++) {
                if (particles[i].life > 0) {
                    particles[i].life -= GetFrameTime();
                    particles[i].pos.x += particles[i].vel.x * dt;
                    particles[i].pos.y += particles[i].vel.y * dt;
                    particles[i].vel.x *= 0.95f;
                    particles[i].vel.y *= 0.95f;
                }
            }

            if (playerHealth <= 0) gameOver = true;
        }

        // --- ОТРИСОВКА ---
        BeginDrawing();
        ClearBackground((Color){10, 10, 20, 255}); // Темный киберпанк-фон
        
        // Сетка
        for (int x = 0; x < SCREEN_WIDTH; x += 40) DrawLine(x, 0, x, SCREEN_HEIGHT, (Color){25, 25, 45, 255});
        for (int y = 0; y < SCREEN_HEIGHT; y += 40) DrawLine(0, y, SCREEN_WIDTH, y, (Color){25, 25, 45, 255});

        // Бочки
        for (int i = 0; i < MAX_BARRELS; i++) {
            if (barrels[i].active) {
                DrawCircle(barrels[i].pos.x, barrels[i].pos.y, 20, Fade(RED, 0.5f));
                DrawCircleLines(barrels[i].pos.x, barrels[i].pos.y, 20, RED);
            }
        }

        // Враги (Солдаты Арасаки - Белая броня с красным визором)
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].alive) {
                // Тело (Белая броня)
                DrawRectangle(enemies[i].pos.x - 15, enemies[i].pos.y - 15, 30, 30, LIGHTGRAY);
                // Визор (Красный)
                DrawRectangle(enemies[i].pos.x - 10, enemies[i].pos.y - 5, 20, 6, RED);
                // Логотип Арасаки (Красная точка)
                DrawCircle(enemies[i].pos.x, enemies[i].pos.y + 8, 3, RED);
            }
        }

        // Частицы (Кровь)
        for (int i = 0; i < MAX_PARTICLES; i++) {
            if (particles[i].life > 0) {
                float alpha = particles[i].life / particles[i].maxLife;
                DrawCircle(particles[i].pos.x, particles[i].pos.y, 3, Fade(particles[i].color, alpha));
            }
        }

        // Игрок (Ви)
        Vector2 mouse = GetMousePosition();
        float angle = atan2f(mouse.y - playerPos.y, mouse.x - playerPos.x);
        
        // Тело (Неоновая куртка)
        DrawRectangle(playerPos.x - 12, playerPos.y - 12, 24, 24, (Color){20, 20, 20, 255});
        // Неоновая полоса на куртке
        DrawRectangle(playerPos.x - 12, playerPos.y + 6, 24, 4, CYAN);
        
        // Голова (Имплант)
        DrawRectangle(playerPos.x - 8, playerPos.y - 16, 16, 12, (Color){200, 200, 200, 255});
        // Красный глаз (Имплант)
        DrawCircle(playerPos.x + 4, playerPos.y - 12, 2, RED);

        // Прицел
        DrawLine(playerPos.x, playerPos.y, playerPos.x + cosf(angle)*30, playerPos.y + sinf(angle)*30, CYAN);

        // Пули
        for (int i = 0; i < MAX_BULLETS; i++) {
            if (bullets[i].active) {
                DrawCircle(bullets[i].pos.x, bullets[i].pos.y, 4, bullets[i].color);
            }
        }

        // Интерфейс (Киберпанк)
        DrawText(TextFormat("HP: %d", playerHealth), 20, 20, 30, NEON_PINK);
        DrawText(TextFormat("WEAPON: %s", currentWeapon == 0 ? "PISTOL" : (currentWeapon == 1 ? "SHOTGUN" : "SMG")), 20, 60, 30, NEON_PINK);
        
        if (sandevistanActive) DrawText("SANDEVISTAN ACTIVE", 20, 100, 20, CYAN);
        if (hackCooldown > 0) DrawText(TextFormat("HACK CD: %.1f", hackCooldown), 20, 130, 20, RED);
        
        if (gameOver) DrawText("FLATLINED", SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 - 20, 50, RED);
        if (victory) DrawText("NIGHT CITY LEGEND", SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 - 20, 40, CYAN);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
