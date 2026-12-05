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
#define MAX_PARTICLES 800

typedef struct { Vector2 pos; Vector2 vel; bool active; float damage; Color color; bool isEnemy; } Bullet;
typedef struct { Vector2 pos; bool alive; float shootTimer; float hp; float flashTimer; } Enemy;
typedef struct { Vector2 pos; Vector2 vel; float life; float maxLife; Color color; float size; } Particle;

typedef enum { STATE_MENU, STATE_GAME, STATE_GAMEOVER, STATE_WIN } GameState;

// ФИКСИРОВАННАЯ КАРТА (0 - пол, 1 - стена, 2 - мебель)
int map[MAP_ROWS][MAP_COLS] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,2,2,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,2,2,0,0,0,1},
    {1,0,2,2,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,2,2,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0,1},
    {1,0,2,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// ВШИТЫЙ СПРАЙТ ДЭВИДА (24x32 пикселя)
// 0 - прозрачный, 1 - черный, 2 - желтый (куртка), 3 - синий (штаны), 4 - кожа, 5 - волосы
unsigned char davidSprite[32][24] = {
    {0,0,0,0,0,0,0,0,0,5,5,5,5,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,5,5,5,5,5,5,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,5,5,5,5,5,5,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0},
    {0,0,0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,1,1,1,1,1,1,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,1,1,1,1,1,1,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,1,1,1,1,1,1,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,1,1,1,1,1,1,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,0,2,2,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0},
    {0,0,0,0,0,2,2,2,2,2,2,2,2,2,2,2,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,3,3,3,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,3,3,3,0,0,0,3,3,3,0,0,0,0,0,0,0,0,0}
};

void DrawDavidSprite(float x, float y, float angle) {
    for (int row = 0; row < 32; row++) {
        for (int col = 0; col < 24; col++) {
            int pixel = davidSprite[row][col];
            if (pixel != 0) {
                Color c = WHITE;
                if (pixel == 1) c = BLACK;
                else if (pixel == 2) c = (Color){255, 255, 0, 255}; // Желтая куртка
                else if (pixel == 3) c = (Color){50, 50, 150, 255}; // Синие штаны
                else if (pixel == 4) c = (Color){255, 200, 150, 255}; // Кожа
                else if (pixel == 5) c = (Color){40, 30, 20, 255}; // Волосы

                // Рисуем пиксель с учетом поворота (упрощенно, просто квадрат)
                DrawRectangle(x + col * 2 - 24, y + row * 2 - 32, 2, 2, c);
            }
        }
    }
}

int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT); // Убрали фуллскрин
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Cyberpunk: Edgerunners - Night City");
    SetTargetFPS(60);

    GameState state = STATE_MENU;
    Vector2 playerPos = { SCREEN_WIDTH/2, SCREEN_HEIGHT/2 };
    float playerSpeed = 450.0f;
    int playerHealth = 100;
    int currentWeapon = 0;
    
    float dashCooldown = 0;
    float sandevistanCooldown = 0;
    bool sandevistanActive = false;
    float sandevistanTimer = 0;
    float shakeIntensity = 0.0f;

    float weaponFireRate[] = { 0.15f, 0.6f, 0.08f };
    int weaponDamage[] = { 25, 80, 15 };
    int weaponSpread[] = { 0, 8, 4 };

    Enemy enemies[MAX_ENEMIES];
    Bullet bullets[MAX_BULLETS];
    Particle particles[MAX_PARTICLES];

    void ResetGame() {
        playerPos = (Vector2){ SCREEN_WIDTH/2, SCREEN_HEIGHT/2 };
        playerHealth = 100;
        currentWeapon = 0;
        dashCooldown = 0;
        sandevistanCooldown = 0;
        sandevistanActive = false;
        shakeIntensity = 0;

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
            enemies[i].flashTimer = 0;
        }

        for (int i = 0; i < MAX_BULLETS; i++) bullets[i].active = false;
        for (int i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;
    }

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        
        if (shakeIntensity > 0) shakeIntensity -= dt * 30.0f; // Тряска затухает быстрее
        if (shakeIntensity < 0) shakeIntensity = 0;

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

            int checkX = (int)(nextX / TILE_SIZE);
            int checkY = (int)(playerPos.y / TILE_SIZE);
            if (map[checkY][checkX] == 0) playerPos.x = nextX;

            checkX = (int)(playerPos.x / TILE_SIZE);
            checkY = (int)(nextY / TILE_SIZE);
            if (map[checkY][checkX] == 0) playerPos.y = nextY;

            if (dashCooldown > 0) dashCooldown -= GetFrameTime();
            if (IsKeyPressed(KEY_SPACE) && dashCooldown <= 0) {
                float dashX = playerPos.x + moveDir.x * 120;
                float dashY = playerPos.y + moveDir.y * 120;
                if (map[(int)(dashY/TILE_SIZE)][(int)(dashX/TILE_SIZE)] == 0) {
                    playerPos.x = dashX;
                    playerPos.y = dashY;
                    dashCooldown = 0.4f;
                    shakeIntensity = 1.0f; // Уменьшили тряску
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
                            bullets[i].vel.x = cosf(finalAngle) * 2000.0f;
                            bullets[i].vel.y = sinf(finalAngle) * 2000.0f;
                            bullets[i].active = true;
                            bullets[i].damage = weaponDamage[currentWeapon];
                            bullets[i].color = SKYBLUE;
                            bullets[i].isEnemy = false;
                            break;
                        }
                    }
                    shootTimer = weaponFireRate[currentWeapon];
                    shakeIntensity = 2.0f; // Уменьшили тряску
                    
                    for(int p=0; p<5; p++) {
                        for(int pp=0; pp<MAX_PARTICLES; pp++) {
                            if(particles[pp].life <= 0) {
                                particles[pp].pos = playerPos;
                                particles[pp].vel = (Vector2){ cosf(angle + (rand()%100-50)/200.0f)*300, sinf(angle + (rand()%100-50)/200.0f)*300 };
                                particles[pp].life = 0.2f;
                                particles[pp].maxLife = 0.2f;
                                particles[pp].color = YELLOW;
                                particles[pp].size = 3;
                                break;
                            }
                        }
                    }
                }
            }

            for (int i = 0; i < MAX_BULLETS; i++) {
                if (bullets[i].active) {
                    bullets[i].pos.x += bullets[i].vel.x * dt;
                    bullets[i].pos.y += bullets[i].vel.y * dt;

                    if (map[(int)(bullets[i].pos.y/TILE_SIZE)][(int)(bullets[i].pos.x/TILE_SIZE)] == 1) {
                        bullets[i].active = false;
                    }

                    if (bullets[i].isEnemy) {
                        if (CheckCollisionCircles(bullets[i].pos, 5, playerPos, 12)) {
                            playerHealth -= bullets[i].damage;
                            bullets[i].active = false;
                            shakeIntensity = 4.0f; // Уменьшили тряску
                        }
                    } else {
                        for (int e = 0; e < MAX_ENEMIES; e++) {
                            if (enemies[e].alive && CheckCollisionCircles(bullets[i].pos, 5, enemies[e].pos, 15)) {
                                enemies[e].hp -= bullets[i].damage;
                                enemies[e].flashTimer = 0.1f;
                                bullets[i].active = false;
                                if (enemies[e].hp <= 0) {
                                    enemies[e].alive = false;
                                    shakeIntensity = 5.0f; // Уменьшили тряску
                                    
                                    for (int p = 0; p < 30; p++) {
                                        for(int pp = 0; pp < MAX_PARTICLES; pp++) {
                                            if(particles[pp].life <= 0) {
                                                particles[pp].pos = enemies[e].pos;
                                                particles[pp].vel = (Vector2){ (rand()%300-150)*3, (rand()%300-150)*3 };
                                                particles[pp].life = 1.5f + (rand()%100)/100.0f;
                                                particles[pp].maxLife = particles[pp].life;
                                                particles[pp].color = (Color){180, 0, 0, 255};
                                                particles[pp].size = (rand()%5) + 2;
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

            int aliveEnemies = 0;
            for (int e = 0; e < MAX_ENEMIES; e++) {
                if (enemies[e].alive) {
                    aliveEnemies++;
                    if (enemies[e].flashTimer > 0) enemies[e].flashTimer -= dt;

                    float dx = playerPos.x - enemies[e].pos.x;
                    float dy = playerPos.y - enemies[e].pos.y;
                    float dist = sqrtf(dx*dx + dy*dy);
                    
                    if (dist > 250) {
                        float ex = enemies[e].pos.x + (dx / dist) * 150.0f * dt;
                        float ey = enemies[e].pos.y + (dy / dist) * 150.0f * dt;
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
                                bullets[b].vel.x = cosf(angle) * 1000.0f;
                                bullets[b].vel.y = sinf(angle) * 1000.0f;
                                bullets[b].active = true;
                                bullets[b].damage = 15;
                                bullets[b].color = RED;
                                bullets[b].isEnemy = true;
                                break;
                            }
                        }
                        enemies[e].shootTimer = 1.5f;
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
                    particles[i].vel.x *= 0.92f;
                    particles[i].vel.y *= 0.92f;
                }
            }
        }
        else if (state == STATE_GAMEOVER || state == STATE_WIN) {
            if (IsKeyPressed(KEY_ENTER)) state = STATE_MENU;
        }

        BeginDrawing();
        ClearBackground(BLACK);

        Camera2D camera = { 0 };
        camera.target = (Vector2){ SCREEN_WIDTH/2, SCREEN_HEIGHT/2 };
        camera.offset = (Vector2){ SCREEN_WIDTH/2 + (rand()%100-50)*shakeIntensity*0.1f, SCREEN_HEIGHT/2 + (rand()%100-50)*shakeIntensity*0.1f };
        camera.rotation = 0;
        camera.zoom = 1.0f;

        BeginMode2D(camera);

        for (int y = 0; y < MAP_ROWS; y++) {
            for (int x = 0; x < MAP_COLS; x++) {
                int px = x * TILE_SIZE;
                int py = y * TILE_SIZE;
                
                if (map[y][x] == 0) {
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){15, 15, 25, 255});
                    DrawRectangleLines(px, py, TILE_SIZE, TILE_SIZE, (Color){30, 30, 50, 255});
                } else if (map[y][x] == 1) {
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){40, 40, 50, 255});
                    DrawRectangleLines(px, py, TILE_SIZE, TILE_SIZE, (Color){255, 0, 150, 255});
                } else if (map[y][x] == 2) {
                    DrawRectangle(px + 4, py + 4, TILE_SIZE - 8, TILE_SIZE - 8, (Color){100, 50, 20, 255});
                    DrawRectangleLines(px + 4, py + 4, TILE_SIZE - 8, TILE_SIZE - 8, (Color){200, 100, 0, 255});
                }
            }
        }

        for (int i = 0; i < MAX_PARTICLES; i++) {
            if (particles[i].life > 0) {
                float alpha = particles[i].life / particles[i].maxLife;
                DrawCircle(particles[i].pos.x, particles[i].pos.y, particles[i].size, Fade(particles[i].color, alpha));
            }
        }

        for (int i = 0; i < MAX_ENEMIES; i++) {
            if (enemies[i].alive) {
                Color enemyColor = enemies[i].flashTimer > 0 ? WHITE : (Color){200, 0, 0, 255};
                DrawCircle(enemies[i].pos.x, enemies[i].pos.y, 20, Fade(RED, 0.3f));
                DrawRectangle(enemies[i].pos.x - 15, enemies[i].pos.y - 15, 30, 30, enemyColor);
                DrawRectangleLines(enemies[i].pos.x - 15, enemies[i].pos.y - 15, 30, 30, BLACK);
            }
        }

        Vector2 mouse = GetMousePosition();
        float angle = atan2f(mouse.y - playerPos.y, mouse.x - playerPos.x);
        
        // Рисуем Дэвида
        DrawDavidSprite(playerPos.x, playerPos.y, angle);

        for (int i = 0; i < MAX_BULLETS; i++) {
            if (bullets[i].active) {
                DrawCircle(bullets[i].pos.x, bullets[i].pos.y, 8, Fade(bullets[i].color, 0.3f));
                DrawCircle(bullets[i].pos.x, bullets[i].pos.y, 4, bullets[i].color);
            }
        }

        EndMode2D();

        DrawText(TextFormat("HP: %d", playerHealth), 30, 30, 50, PINK);
        DrawText(TextFormat("HP: %d", playerHealth), 32, 32, 50, Fade(PINK, 0.3f));

        DrawText(TextFormat("WEAPON: %s", currentWeapon == 0 ? "PISTOL" : (currentWeapon == 1 ? "SHOTGUN" : "SMG")), 30, 90, 40, SKYBLUE);
        
        if (sandevistanActive) {
            DrawText("SANDEVISTAN ACTIVE", 30, 150, 30, SKYBLUE);
            for(int i=0; i<10; i++) DrawLine(0, rand()%SCREEN_HEIGHT, SCREEN_WIDTH, rand()%SCREEN_HEIGHT, Fade(SKYBLUE, 0.1f));
        }

        if (state == STATE_MENU) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.9f));
            
            // Рисуем Дэвида в меню (увеличенного)
            for (int row = 0; row < 32; row++) {
                for (int col = 0; col < 24; col++) {
                    int pixel = davidSprite[row][col];
                    if (pixel != 0) {
                        Color c = WHITE;
                        if (pixel == 1) c = BLACK;
                        else if (pixel == 2) c = (Color){255, 255, 0, 255};
                        else if (pixel == 3) c = (Color){50, 50, 150, 255};
                        else if (pixel == 4) c = (Color){255, 200, 150, 255};
                        else if (pixel == 5) c = (Color){40, 30, 20, 255};
                        DrawRectangle(SCREEN_WIDTH/2 - 120 + col * 10, SCREEN_HEIGHT/2 - 250 + row * 10, 10, 10, c);
                    }
                }
            }

            DrawText("CYBERPUNK: EDGERUNNERS", SCREEN_WIDTH/2 - 300, SCREEN_HEIGHT/2 + 150, 50, YELLOW);
            DrawText("PRESS ENTER TO START", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 + 220, 40, WHITE);
            
            if ((int)(GetTime() * 2) % 2 == 0) {
                DrawRectangleLines(20, 20, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 40, PINK);
            }
        }

        if (state == STATE_GAMEOVER) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.9f));
            DrawText("FLATLINED", SCREEN_WIDTH/2 - 180, SCREEN_HEIGHT/2 - 50, 100, RED);
            DrawText("Press ENTER to return to menu", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 + 60, 30, WHITE);
        }

        if (state == STATE_WIN) {
            DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.9f));
            DrawText("NIGHT CITY LEGEND", SCREEN_WIDTH/2 - 280, SCREEN_HEIGHT/2 - 50, 70, SKYBLUE);
            DrawText("Press ENTER to return to menu", SCREEN_WIDTH/2 - 200, SCREEN_HEIGHT/2 + 60, 30, WHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
