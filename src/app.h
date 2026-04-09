#ifndef APP_H
#define APP_H

#include <stdbool.h>

#include "algorithms.h"
#include "grid.h"

#define COLOR_COUNT 7
#define COLOR_PRICE 10
#define PATTERN_COUNT 4
#define MAX_BOSS_PROJECTILES 24
#define MAX_BOSS_ROCKS 6
#define MAX_BOSS_AMMO_FRUITS 5
#define BOSS_MAX_AMMO 5
#define POTION_LIFE_PRICE 18
#define POTION_PHASE_PRICE 22
#define POTION_THIRD_PRICE 15

typedef enum {
    APP_SCREEN_MENU = 0,
    APP_SCREEN_MODES,
    APP_SCREEN_CUSTOMIZE,
    APP_SCREEN_STORE,
    APP_SCREEN_COMMANDS,
    APP_SCREEN_PLAY
} AppScreen;

typedef enum {
    GAME_MODE_ZEN = 0,
    GAME_MODE_BOSS_FIGHT,
    GAME_MODE_NORMAL
} GameMode;

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    bool active;
} BossProjectile;

typedef struct {
    Grid grid;
    CellPos *segments;
    CellPos *prevSegments;
    CellPos *enemySegments;
    CellPos *enemyPrevSegments;
    CellPos *obstacles;
    int length;
    int enemyLength;
    int maxLength;
    int obstacleCount;
    int maxObstacles;
    CellPos bossRocks[MAX_BOSS_ROCKS];
    int bossRockCount;

    Direction dir;
    Direction nextDir;
    Direction enemyDir;
    Direction enemyNextDir;
    CellPos food;
    CellPos otherFruit;
    bool otherFruitActive;
    double nextOtherFruitSpawnTime;

    CellPos bossPos;
    int bossHp;
    int bossMaxHp;
    int playerHp;
    int playerMaxHp;
    bool bossDefeated;
    int bossAmmo;
    CellPos bossBattleFruits[MAX_BOSS_AMMO_FRUITS];
    bool bossBattleFruitActive[MAX_BOSS_AMMO_FRUITS];
    double nextBossBattleFruitSpawnTime;
    double bossShootCooldown;
    double bossMoveCooldown;
    double playerHitCooldown;
    double launcherCooldown;
    CellPos launcherLastShotPos;
    bool launcherLastShotValid;
    CellPos brokenObstaclePos;
    double brokenObstacleFlashTime;
    BossProjectile bossProjectiles[MAX_BOSS_PROJECTILES];

    bool alive;
    bool paused;
    bool enemyAlive;
    bool zenMatchOver;
    bool potionNoticeNoCoins;

    int cellSize;
    int offsetX;
    int offsetY;
    double stepInterval;
    double elapsed;

    int score;
    int zenEnemyScore;
    int bestScore;
    int coins;
    int bestCoins;
    int bankCoins;
    int lifePotionCount;
    int phasePotionCount;
    int thirdPotionCount;
    double gameplayTime;
    double bestGameplayTime;
    double zenTimeRemaining;
    double phasePotionTimeLeft;
    float potionFlashTime[3];
    int difficultyLevel;
    double nextDifficultyTime;

    AppScreen screen;
    int menuIndex;
    GameMode gameMode;
    GameMode selectedGameMode;
    int colorIndex;
    int selectedColorIndex;
    int patternIndex;
    int selectedPatternIndex;
    bool customizeSelectingPattern;
    bool ownedColors[COLOR_COUNT];
    bool customizeNotEnoughCoins;
    bool waitingStart;
    bool exitRequested;
} App;

bool app_init(App *app);
void app_shutdown(App *app);
void app_update(App *app);
void app_draw(const App *app);

void app_set_direction(App *app, Direction dir);
void app_toggle_pause(App *app);
void app_reset(App *app);

#endif
