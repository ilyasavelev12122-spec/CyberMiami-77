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

typedef struct { Vector2 pos; Vector2 vel; bool active; float damage; Color color; bool isEnemy; } Bullet;
typedef struct { Vector2 pos; bool alive; float shootTimer; float hp; } Enemy;
typedef struct { Vector2 pos; Vector2 vel; float life; float maxLife; Color color; } Particle;
typedef struct { Vector2 pos; bool active; float hp; } Barrel;

// Состояния игры
typedef enum { STATE_MENU, STATE_GAME, STATE_GAMEOVER, STATE_WIN } GameState;

int main(void) {
    // Полноэкранный режим (FLAG_FULLSCREEN_MODE)
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hotline Miami: Night City 2077");
    SetTargetFPS(60);

    GameState state = STATE_MENU;

    Vector2 playerPos = { 512, 384 };
    float playerSpeed = 400.0f;
    int playerHealth = 100;
    int currentWeapon = 0;
    
    float dashCooldown = 0;
    float sandevistanCooldown = 0;
    float hackCooldown = 0;
    bool sandevistanActive = false;
    float sandevistanTimer = 0;

    float weaponFireRate[] = { 0.2f, 0.8f, 0.1f };
    int weaponDamage[] = { 20, 60, 15 };
    int weaponSpread[] = { 0, 5, 2 };

    Enemy enemies[MAX_ENEMIES];
    Barrel barrels[MAX_BARRELS];
    Bullet bullets[MAX_BULLETS];
    Particle particles[MAX_PARTICLES];

    // Функция сброса игры
    void ResetGame() {
        playerPos = (Vector2){ 512, 384 };
        playerHealth = 100;
        currentWeapon = 0;
        dashCooldown = 0;
        sandevistanCooldown = 0;
        hackCooldown = 0;
        sandevistanActive = false;

        for (int i = 0; i < MAX_ENEMIES; i++) {
            enemies[i].pos = (Vector2){ rand() % SCREEN_WIDTH, rand() % SCREEN_HEIGHT };
            enemies[i].alive = true;
            enemies[i].shootTimer = 1.0f + (rand() % 100) / 100.0f;
            enemies[i].hp = 40;
        }

        barrels[0] = (Barrel){{200, 200}, true, 30};
        barrels[1] = (Barrel){{800, 200}, true, 30};
        barrels[2] = (Barrel){{200, 600}, true, 30};
        barrels[3] = (Barrel){{800, 600}, true, 30};
        barrels[4] = (Barrel){{512, 100}, true, 30};

        for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
        for (int i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;
    }

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        if (state == STATE_MENU) {
            if (IsKeyPressed(KEY_ENTER)) {
                ResetGame();
                state = STATE_GAME;
            }
        } 
        else if (state == STATE_GAME) {
            if (sandevistanActive) {
                dt *= 0.2f;
                sandevistanTimer -= GetFrameTime();
                if (sandevistanTimer <= 0) sandevistanActive = false;
            }

            // --- ЛОГИКА ИГРЫ ---
            Vector2 moveDir = { 0, 0 };
            if (IsKeyDown(KEY_W)) moveDir.y -= 1;
            if (IsKeyDown(KEY_S)) moveDir.y += 1;
            if (IsKeyDown(KEY_A)) moveDir.x -= 1;
            if (IsKeyDown(KEY_D)) moveDir.x += 1;

            if (moveDir.x != 0 || moveDir.y != 0) {
                float len = sqrtf(moveDir.x * moveDir.x + moveDir.y * moveDir.y);
                moveDir.x /= len; moveDir.y /= len;
            }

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

            if (sandevistanCooldown > 0) sandevistanCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_LEFT_SHIFT) && sandevistanCooldown <= 0) {
                sandevistanActive = true;
                sandevistanTimer = 2.0f;
                sandevistanCooldown = 8.0f;
            }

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
                                    particles[pp].color = PINK;
                                    break;
                                }
                            }
                        }
                    }
                }
                hackCooldown = 10.0f;
            }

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
                            bullets[i].color = SKYBLUE;
                            bullets[i].isEnemy = false;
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

                    if (bullets[i].isEnemy) {
                        // Пули врагов попадают ТОЛЬКО в игрока
                        if (CheckCollisionCircles(bullets[i].pos, 5, playerPos, 12)) {
                            playerHealth -= bullets[i].damage;
                            bullets[i].active = false;
                        }
                    } else {
                        // Пули игрока попадают в бочки и врагов
                        for (int b = 0; b < MAX_BARRELS; b++) {
                            if (barrels[b].active && CheckCollisionCircles(bullets[i].pos, 5, barrels[b].pos, 20)) {
                                barrels[b].hp -= bullets[i].damage;
                                bullets[i].active = false;
                                if (barrels[b].hp <= 0) {
                                    barrels[b].active = false;
                                    for (int e = 0; e < MAX_ENEMIES; e++) {
                                        if (enemies[e].alive && CheckCollisionCircles(barrels[b].pos, 100, enemies[e].pos, 15)) {
                                            enemies[e].alive = false;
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
            }

            // Логика врагов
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
                                bullets[b].isEnemy = true; // ПОМЕЧАЕМ КАК ВРАЖЕСКУЮ
                                break;
                            }
                        }
                        enemies[e].shootTimer = 1.2f;
                    }
                }
            }
            
            if (aliveEnemies == 0) state = STATE_WIN;
            if (playerHealth <= 0) state = STATE_GAMEOVER;

            for (int i = 0; i < MAX_PARTICLES; i++) {
                if (particles[i].life > 0) {
                    particles[i].life -= GetFrameTime();
                    particles[i].pos.x += particles[i].vel.x * dt;
                    particles[i].pos.y += particles[i].vel.y * dt;
                    particles[i].vel.x *= 0.95f;
                    particles[i].vel.y *= 0.95f;
                }
            }
        }
        else if (state == STATE_GAMEOVER || state == STATE_WIN) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) state = STATE_MENU;
        }

        // --- ОТРИСОВКА ---
        BeginDrawing();
        ClearBackground((Color){10, 10, 20, 255});
        
        for (int x = 0; x < SCREEN_WIDTH; x += 40) DrawLine(x, 0, x, SCREEN_HEIGHT, (Color){25, 25, 45, 255});
        for (int y = 0; y < SCREEN_HEIGHT; y += 40) DrawLine(0, y, SCREEN_WIDTH, y, (Color){25, 25, 45, 255});

        if (state == STATE_MENU) {
            DrawText("HOTLINE MIAMI", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 - 100, 60, PINK);
            DrawText("NIGHT CITY 2077", SCREEN_WIDTH/2 - 180, SCREEN_HEIGHT/2 - 30, 50, SKYBLUE);
            DrawText("PRESS ENTER TO START", SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 + 60, 30, WHITE);
            DrawText("WASD - Move | Mouse - Aim | LMB - Shoot", SCREEN_WIDTH/2 - 220, SCREEN_HEIGHT - 100, 20, LIGHTGRAY);
            DrawText("Space - Dash | Shift - Sandevistan | Q - Hack", SCREEN_WIDTH/2 - 220, SCREEN_HEIGHT - 70, 20, LIGHTGRAY);
        }
        else if (state == STATE_GAME) {
            for (int i = 0; i < MAX_BARRELS; i++) {
                if (barrels[i].active) {
                    DrawCircle(barrels[i].pos.x, barrels[i].pos.y, 20, Fade(RED, 0.5f));
                    DrawCircleLines(barrels[i].pos.x, barrels[i].pos.y, 20, RED);
                }
            }

            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (enemies[i].alive) {
                    DrawRectangle(enemies[i].pos.x - 15, enemies[i].pos.y - 15, 30, 30, LIGHTGRAY);
                    DrawRectangle(enemies[i].pos.x - 10, enemies[i].pos.y - 5, 20, 6, RED);
                    DrawCircle(enemies[i].pos.x, enemies[i].pos.y + 8, 3, RED);
                }
            }

            for (int i = 0; i < MAX_PARTICLES; i++) {
                if (particles[i].life > 0) {
                    float alpha = particles[i].life / particles[i].maxLife;
                    DrawCircle(particles[i].pos.x, particles[i].pos.y, 3, Fade(particles[i].color, alpha));
                }
            }

            Vector2 mouse = GetMousePosition();
            float angle = atan2f(mouse.y - playerPos.y, mouse.x - playerPos.x);
            
            DrawRectangle(playerPos.x - 12, playerPos.y - 12, 24, 24, (Color){20, 20, 20, 255});
            DrawRectangle(playerPos.x - 12, playerPos.y + 6, 24, 4, SKYBLUE);
            DrawRectangle(playerPos.x - 8, playerPos.y - 16, 16, 12, (Color){200, 200, 200, 255});
            DrawCircle(playerPos.x + 4, playerPos.y - 12, 2, RED);
            DrawLine(playerPos.x, playerPos.y, playerPos.x + cosf(angle)*30, playerPos.y + sinf(angle)*30, SKYBLUE);

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    DrawCircle(bullets[i].pos.x, bullets[i].pos.y, 4, bullets[i].color);
                }
            }

            DrawText(TextFormat("HP: %d", playerHealth), 20, 20, 30, PINK);
            DrawText(TextFormat("WEAPON: %s", currentWeapon == 0 ? "PISTOL" : (currentWeapon == 1 ? "SHOTGUN" : "SMG")), 20, 60, 30, PINK);
            
            if (sandevistanActive) DrawText("SANDEVISTAN ACTIVE", 20, 100, 20, SKYBLUE);
            if (hackCooldown > 0) DrawText(TextFormat("HACK CD: %.1f", hackCooldown), 20, 130, 20, RED);
        }
        else if (state == STATE_GAMEOVER) {
            DrawText("FLATLINED", SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 - 20, 50, RED);
            DrawText("Press ENTER to return to menu", SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 + 40, 20, WHITE);
        }
        else if (state == STATE_WIN) {
            DrawText("NIGHT CITY LEGEND", SCREEN_WIDTH/2 - 180, SCREEN_HEIGHT/2 - 20, 40, SKYBLUE);
            DrawText("Press ENTER to return to menu", SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 + 40, 20, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
