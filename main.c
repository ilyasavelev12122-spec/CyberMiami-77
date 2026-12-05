#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define TILE_SIZE 40
#define MAP_COLS 32
#define MAP_ROWS 18

#define MAX_BULLETS 200
#define MAX_ENEMIES 15
#define MAX_PARTICLES 500
#define MAX_WALLS 50

typedef struct { Vector2 pos; Vector2 vel; bool active; float damage; Color color; bool isEnemy; } Bullet;
typedef struct { Vector2 pos; bool alive; float shootTimer; float hp; } Enemy;
typedef struct { Vector2 pos; Vector2 vel; float life; float maxLife; Color color; } Particle;

typedef enum { STATE_MENU, STATE_GAME, STATE_GAMEOVER, STATE_WIN } GameState;

// Карта (0 - пол, 1 - стена, 2 - мебель)
int map[MAP_ROWS][MAP_COLS];

void GenerateMap() {
    for (int y = 0; y < MAP_ROWS; y++) {
        for (int x = 0; x < MAP_COLS; x++) {
            if (x == 0 || x == MAP_COLS - 1 || y == 0 || y == MAP_ROWS - 1) {
                map[y][x] = 1; // Внешние стены
            } else {
                map[y][x] = 0; // Пол
            }
        }
    }

    // Внутренние стены (комнаты)
    for (int x = 10; x < 15; x++) { map[5][x] = 1; }
    for (int y = 5; y < 10; y++) { map[y][10] = 1; }
    for (int x = 20; x < 25; x++) { map[12][x] = 1; }
    
    // Мебель (столы, кухня)
    map[2][2] = 2; map[2][3] = 2; map[3][2] = 2;
    map[15][25] = 2; map[15][26] = 2; map[15][27] = 2;
    map[8][20] = 2; map[8][21] = 2;
}

int main(void) {
    SetConfigFlags(FLAG_FULLSCREEN_MODE | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Hotline Miami: Night City 2077");
    SetTargetFPS(60);

    GameState state = STATE_MENU;
    Vector2 playerPos = { SCREEN_WIDTH/2, SCREEN_HEIGHT/2 };
    float playerSpeed = 400.0f;
    int playerHealth = 100;
    int currentWeapon = 0;
    
    float dashCooldown = 0;
    float sandevistanCooldown = 0;
    bool sandevistanActive = false;
    float sandevistanTimer = 0;

    float weaponFireRate[] = { 0.2f, 0.8f, 0.1f };
    int weaponDamage[] = { 20, 60, 15 };
    int weaponSpread[] = { 0, 5, 2 };

    Enemy enemies[MAX_ENEMIES];
    Bullet bullets[MAX_BULLETS];
    Particle particles[MAX_PARTICLES];

    void ResetGame() {
        GenerateMap();
        playerPos = (Vector2){ SCREEN_WIDTH/2, SCREEN_HEIGHT/2 };
        playerHealth = 100;
        currentWeapon = 0;
        dashCooldown = 0;
        sandevistanCooldown = 0;
        sandevistanActive = false;

        for (int i = 0; i < MAX_ENEMIES; i++) {
            int gx, gy;
            do {
                gx = rand() % (MAP_COLS - 4) + 2;
                gy = rand() % (MAP_ROWS - 4) + 2;
            } while (map[gy][gx] != 0);
            
            enemies[i].pos = (Vector2){ gx * TILE_SIZE + TILE_SIZE/2, gy * TILE_SIZE + TILE_SIZE/2 };
            enemies[i].alive = true;
            enemies[i].shootTimer = 1.0f + (rand() % 100) / 100.0f;
            enemies[i].hp = 40;
        }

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

            // Движение
            Vector2 moveDir = { 0, 0 };
            if (IsKeyDown(KEY_W)) moveDir.y -= 1;
            if (IsKeyDown(KEY_S)) moveDir.y += 1;
            if (IsKeyDown(KEY_A)) moveDir.x -= 1;
            if (IsKeyDown(KEY_D)) moveDir.x += 1;

            if (moveDir.x != 0 || moveDir.y != 0) {
                float len = sqrtf(moveDir.x * moveDir.x + moveDir.y * moveDir.y);
                moveDir.x /= len; moveDir.y /= len;
            }

            float nextX = playerPos.x + moveDir.x * playerSpeed * dt;
            float nextY = playerPos.y + moveDir.y * playerSpeed * dt;

            // Коллизии
            int checkX = (int)(nextX / TILE_SIZE);
            int checkY = (int)(playerPos.y / TILE_SIZE);
            if (map[checkY][checkX] == 0) playerPos.x = nextX;

            checkX = (int)(playerPos.x / TILE_SIZE);
            checkY = (int)(nextY / TILE_SIZE);
            if (map[checkY][checkX] == 0) playerPos.y = nextY;

            if (dashCooldown > 0) dashCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_SPACE) && dashCooldown <= 0) {
                float dashX = playerPos.x + moveDir.x * 100;
                float dashY = playerPos.y + moveDir.y * 100;
                if (map[(int)(dashY/TILE_SIZE)][(int)(dashX/TILE_SIZE)] == 0) {
                    playerPos.x = dashX;
                    playerPos.y = dashY;
                    dashCooldown = 0.5f;
                }
            }

            if (sandevistanCooldown > 0) sandevistanCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_LEFT_SHIFT) && sandevistanCooldown <= 0) {
                sandevistanActive = true;
                sandevistanTimer = 2.0f;
                sandevistanCooldown = 8.0f;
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

            // Пули
            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    bullets[i].pos.x += bullets[i].vel.x * dt;
                    bullets[i].pos.y += bullets[i].vel.y * dt;

                    // Стены
                    if (map[(int)(bullets[i].pos.y/TILE_SIZE)][(int)(bullets[i].pos.x/TILE_SIZE)] == 1) {
                        bullets[i].active = false;
                    }

                    if (bullets[i].isEnemy) {
                        if (CheckCollisionCircles(bullets[i].pos, 5, playerPos, 12)) {
                            playerHealth -= bullets[i].damage;
                            bullets[i].active = false;
                        }
                    } else {
                        for (int e = 0; e < MAX_ENEMIES; e++) {
                            if (enemies[e].alive && CheckCollisionCircles(bullets[i].pos, 5, enemies[e].pos, 15)) {
                                enemies[e].hp -= bullets[i].damage;
                                bullets[i].active = false;
                                if (enemies[e].hp <= 0) {
                                    enemies[e].alive = false;
                                    // Кровь
                                    for (int p = 0; p < 20; p++) {
                                        for(int pp = 0; pp < MAX_PARTICLES; pp++) {
                                            if(particles[pp].life <= 0) {
                                                particles[pp].pos = enemies[e].pos;
                                                particles[pp].vel = (Vector2){ (rand()%200-100)*3, (rand()%200-100)*3 };
                                                particles[pp].life = 2.0f;
                                                particles[pp].maxLife = 2.0f;
                                                particles[pp].color = (Color){200, 0, 0, 255}; // Темно-красная кровь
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

            // Враги
            int aliveEnemies = 0;
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (enemies[e].alive) {
                    aliveEnemies++;
                    float dx = playerPos.x - enemies[e].pos.x;
                    float dy = playerPos.y - enemies[e].pos.y;
                    float dist = sqrtf(dx*dx + dy*dy);
                    
                    if (dist > 250) {
                        float ex = enemies[e].pos.x + (dx / dist) * 120.0f * dt;
                        float ey = enemies[e].pos.y + (dy / dist) * 120.0f * dt;
                        if (map[(int)(ey/TILE_SIZE)][(int)(ex/TILE_SIZE)] == 0) {
                            enemies[e].pos.x = ex;
                            enemies[e].pos.y = ey;
                        }
                    }

                    enemies[e].shootTimer -= dt;
                    if (enemies[e].shootTimer <= 0 && dist < 500) {
                        float angle = atan2f(dy, dx);
                        for (int b = 0; b < MAX_BULLETS; b++) {
                            if (!bullets[b].active) {
                                bullets[b].pos = enemies[e].pos;
                                bullets[b].vel.x = cosf(angle) * 900.0f;
                                bullets[b].vel.y = sinf(angle) * 900.0f;
                                bullets[b].active = true;
                                bullets[b].damage = 10;
                                bullets[b].color = RED;
                                bullets[b].isEnemy = true;
                                break;
                            }
                        }
                        enemies[e].shootTimer = 1.0f;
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
                    particles[i].vel.x *= 0.9f;
                    particles[i].vel.y *= 0.9f;
                }
            }
        }
        else if (state == STATE_GAMEOVER || state == STATE_WIN) {
            if (IsKeyPressed(KEY_ENTER)) state = STATE_MENU;
        }

        // --- ОТРИСОВКА (КИБЕРПАНК-ПИКСЕЛЬ-АРТ) ---
        BeginDrawing();
        ClearBackground(BLACK);

        // 1. Рисуем пол и стены (Тайлы)
        for (int y = 0; y < MAP_ROWS; y++) {
            for (int x = 0; x < MAP_COLS; x++) {
                int px = x * TILE_SIZE;
                int py = y * TILE_SIZE;
                
                if (map[y][x] == 0) {
                    // Пол (темно-синий с сеткой)
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){20, 20, 40, 255});
                    DrawRectangleLines(px, py, TILE_SIZE, TILE_SIZE, (Color){30, 30, 60, 255});
                } else if (map[y][x] == 1) {
                    // Стены (серый бетон с неоновой полосой)
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){50, 50, 60, 255});
                    DrawRectangle(px, py, TILE_SIZE, 4, (Color){255, 0, 255, 255}); // Неоновая полоса
                } else if (map[y][x] == 2) {
                    // Мебель (коричневый стол)
                    DrawRectangle(px + 4, py + 4, TILE_SIZE - 8, TILE_SIZE - 8, (Color){100, 50, 20, 255});
                }
            }
        }

        // 2. Кровь (под всеми)
        for (int i = 0; i < MAX_PARTICLES; i++) {
            if (particles[i].life > 0) {
                float alpha = particles[i].life / particles[i].maxLife;
                DrawCircle(particles[i].pos.x, particles[i].pos.y, 6, Fade(particles[i].color, alpha));
            }
        }

        // 3. Враги (Арасака - красные пиксели)
        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].alive) {
                DrawRectangle(enemies[i].pos.x - 15, enemies[i].pos.y - 15, 30, 30, (Color){200, 0, 0, 255});
                DrawRectangle(enemies[i].pos.x - 5, enemies[i].pos.y - 5, 10, 10, BLACK); // Глаз
            }
        }

        // 4. Игрок (Ви)
        Vector2 mouse = GetMousePosition();
        float angle = atan2f(mouse.y - playerPos.y, mouse.x - playerPos.x);
        
        DrawRectangle(playerPos.x - 12, playerPos.y - 12, 24, 24, (Color){0, 200, 255, 255}); // Неоновый синий
        DrawRectangleLines(playerPos.x - 12, playerPos.y - 12, 24, 24, WHITE);
        DrawLine(playerPos.x, playerPos.y, playerPos.x + cosf(angle)*40, playerPos.y + sinf(angle)*40, WHITE); // Прицел

        // 5. Пули
        for (int i = 0; i < MAX_BULLETS; i++) {
            if (bullets[i].active) {
                DrawCircle(bullets[i].pos.x, bullets[i].pos.y, 4, bullets[i].color);
            }
        }

        // 6. Интерфейс
        DrawText(TextFormat("HP: %d", playerHealth), 20, 20, 40, PINK);
        DrawText(TextFormat("WEAPON: %s", currentWeapon == 0 ? "PISTOL" : (currentWeapon == 1 ? "SHOTGUN" : "SMG")), 20, 70, 40, PINK);
        if (sandevistanActive) DrawText("SANDEVISTAN ACTIVE", 20, 120, 30, SKYBLUE);

        if (state == STATE_MENU) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
            DrawText("HOTLINE MIAMI", SCREEN_WIDTH/2 - 280, SCREEN_HEIGHT/2 - 100, 80, PINK);
            DrawText("NIGHT CITY 2077", SCREEN_WIDTH/2 - 240, SCREEN_HEIGHT/2 - 10, 60, SKYBLUE);
            DrawText("PRESS ENTER TO START", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 + 80, 40, WHITE);
            DrawText("WASD - Move | Mouse - Aim | LMB - Shoot", SCREEN_WIDTH/2 - 300, SCREEN_HEIGHT - 120, 25, LIGHTGRAY);
            DrawText("Space - Dash | Shift - Sandevistan", SCREEN_WIDTH/2 - 300, SCREEN_HEIGHT - 80, 25, LIGHTGRAY);
        }

        if (state == STATE_GAMEOVER) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
            DrawText("FLATLINED", SCREEN_WIDTH/2 - 150, SCREEN_HEIGHT/2 - 50, 80, RED);
            DrawText("Press ENTER to return to menu", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 + 50, 30, WHITE);
        }

        if (state == STATE_WIN) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.8f));
            DrawText("NIGHT CITY LEGEND", SCREEN_WIDTH/2 - 250, SCREEN_HEIGHT/2 - 50, 60, SKYBLUE);
            DrawText("Press ENTER to return to menu", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 + 50, 30, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
