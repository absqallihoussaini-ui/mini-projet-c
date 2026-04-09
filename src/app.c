#include "app.h"

#include <math.h>
#include <stdlib.h>
#include <stddef.h>

#include <raylib.h>

#include "input.h"
#include "render.h"

#define WINDOW_WIDTH 1024
#define WINDOW_HEIGHT 760
#define GRID_WIDTH 28
#define GRID_HEIGHT 20
#define DEFAULT_OBSTACLES 14
#define DIFFICULTY_INTERVAL_SECONDS 20.0
#define BOSS_MOVE_INTERVAL_SECONDS 1.45
#define BOSS_SHOOT_INTERVAL_SECONDS 1.25
#define BOSS_PROJECTILE_SPEED 6.2f
#define BOSS_PLAYER_MAX_HP 5
#define BOSS_PLAYER_HIT_COOLDOWN 0.85

static bool snake_contains(const App *app, CellPos p, int untilLength) {
    int i;

    for (i = 0; i < untilLength; i++) {
        if (grid_cell_equals(app->segments[i], p)) {
            return true;
        }
    }

    return false;
}

static bool enemy_snake_contains(const App *app, CellPos p, int untilLength) {
    int i;

    for (i = 0; i < untilLength; i++) {
        if (grid_cell_equals(app->enemySegments[i], p)) {
            return true;
        }
    }

    return false;
}

static bool enemy_snake_body_contains(const App *app, CellPos p) {
    int i;

    for (i = 1; i < app->enemyLength; i++) {
        if (grid_cell_equals(app->enemySegments[i], p)) {
            return true;
        }
    }

    return false;
}

static bool player_snake_body_contains(const App *app, CellPos p) {
    int i;

    for (i = 1; i < app->length; i++) {
        if (grid_cell_equals(app->segments[i], p)) {
            return true;
        }
    }

    return false;
}

static bool obstacle_contains(const App *app, CellPos p) {
    int i;

    for (i = 0; i < app->obstacleCount; i++) {
        if (grid_cell_equals(app->obstacles[i], p)) {
            return true;
        }
    }

    return false;
}

static bool boss_rock_contains(const App *app, CellPos p) {
    int i;

    for (i = 0; i < app->bossRockCount; i++) {
        if (grid_cell_equals(app->bossRocks[i], p)) {
            return true;
        }
    }

    return false;
}

static CellPos wrap_cell(const App *app, CellPos p) {
    CellPos wrapped = p;

    if (wrapped.x < 0) {
        wrapped.x = app->grid.width - 1;
    } else if (wrapped.x >= app->grid.width) {
        wrapped.x = 0;
    }

    if (wrapped.y < 0) {
        wrapped.y = app->grid.height - 1;
    } else if (wrapped.y >= app->grid.height) {
        wrapped.y = 0;
    }

    return wrapped;
}

static void remove_boss_rock_at(App *app, CellPos target) {
    int i;

    for (i = 0; i < app->bossRockCount; i++) {
        if (grid_cell_equals(app->bossRocks[i], target)) {
            int lastIndex = app->bossRockCount - 1;
            app->bossRocks[i] = app->bossRocks[lastIndex];
            app->bossRockCount--;
            app->brokenObstaclePos = target;
            app->brokenObstacleFlashTime = 0.20;
            return;
        }
    }
}

static void remove_obstacle_at(App *app, CellPos target) {
    int i;

    for (i = 0; i < app->obstacleCount; i++) {
        if (grid_cell_equals(app->obstacles[i], target)) {
            int lastIndex = app->obstacleCount - 1;
            app->obstacles[i] = app->obstacles[lastIndex];
            app->obstacleCount--;
            app->brokenObstaclePos = target;
            app->brokenObstacleFlashTime = 0.20;
            return;
        }
    }
}

static bool add_random_obstacle(App *app) {
    int tries;

    if (app->obstacleCount >= app->maxObstacles) {
        return false;
    }

    for (tries = 0; tries < 512; tries++) {
        CellPos candidate;
        candidate.x = GetRandomValue(0, app->grid.width - 1);
        candidate.y = GetRandomValue(0, app->grid.height - 1);

        if (snake_contains(app, candidate, app->length)) {
            continue;
        }

        if (obstacle_contains(app, candidate)) {
            continue;
        }

        if (boss_rock_contains(app, candidate)) {
            continue;
        }

        if (grid_cell_equals(candidate, app->food)) {
            continue;
        }

        app->obstacles[app->obstacleCount] = candidate;
        app->obstacleCount++;
        return true;
    }

    return false;
}

static void generate_obstacles(App *app) {
    int tries = 0;

    app->obstacleCount = 0;

    while (app->obstacleCount < DEFAULT_OBSTACLES && tries < 3000) {
        CellPos candidate;
        tries++;

        candidate.x = GetRandomValue(0, app->grid.width - 1);
        candidate.y = GetRandomValue(0, app->grid.height - 1);

        if (snake_contains(app, candidate, app->length)) {
            continue;
        }

        if (app->gameMode == GAME_MODE_ZEN && enemy_snake_contains(app, candidate, app->enemyLength)) {
            continue;
        }

        if (obstacle_contains(app, candidate)) {
            continue;
        }

        if (boss_rock_contains(app, candidate)) {
            continue;
        }

        app->obstacles[app->obstacleCount] = candidate;
        app->obstacleCount++;
    }
}

static void spawn_food(App *app) {
    int tries;

    for (tries = 0; tries < 256; tries++) {
        CellPos candidate;
        candidate.x = GetRandomValue(0, app->grid.width - 1);
        candidate.y = GetRandomValue(0, app->grid.height - 1);

        if (!snake_contains(app, candidate, app->length) &&
            !(app->gameMode == GAME_MODE_ZEN && enemy_snake_contains(app, candidate, app->enemyLength)) &&
            !obstacle_contains(app, candidate) && !boss_rock_contains(app, candidate)) {
            app->food = candidate;
            return;
        }
    }

    {
        int y;
        for (y = 0; y < app->grid.height; y++) {
            int x;
            for (x = 0; x < app->grid.width; x++) {
                CellPos candidate = {x, y};
                if (!snake_contains(app, candidate, app->length) &&
                    !(app->gameMode == GAME_MODE_ZEN && enemy_snake_contains(app, candidate, app->enemyLength)) &&
                    !obstacle_contains(app, candidate) && !boss_rock_contains(app, candidate)) {
                    app->food = candidate;
                    return;
                }
            }
        }
    }
}

static double random_other_fruit_delay_seconds(void) {
    return 20.0 + (double)GetRandomValue(0, 10);
}

static void schedule_next_other_fruit_spawn(App *app) {
    app->nextOtherFruitSpawnTime = app->gameplayTime + random_other_fruit_delay_seconds();
}

static void spawn_other_fruit(App *app) {
    int tries;

    for (tries = 0; tries < 256; tries++) {
        CellPos candidate;
        candidate.x = GetRandomValue(0, app->grid.width - 1);
        candidate.y = GetRandomValue(0, app->grid.height - 1);

        if (snake_contains(app, candidate, app->length)) {
            continue;
        }

        if (obstacle_contains(app, candidate) || boss_rock_contains(app, candidate)) {
            continue;
        }

        if (grid_cell_equals(candidate, app->food)) {
            continue;
        }

        app->otherFruit = candidate;
        app->otherFruitActive = true;
        return;
    }

    app->otherFruitActive = false;
}

static bool is_launcher_cell(const App *app, CellPos p) {
    CellPos left = {2, app->grid.height / 2};
    CellPos right = {app->grid.width - 3, app->grid.height / 2};
    return grid_cell_equals(p, left) || grid_cell_equals(p, right);
}

static bool add_boss_bush_neighbor(App *app, CellPos origin, int dx, int dy) {
    CellPos candidate = {origin.x + dx, origin.y + dy};

    if (app->obstacleCount >= app->maxObstacles) {
        return false;
    }

    if (!grid_in_bounds(&app->grid, candidate.x, candidate.y)) {
        return false;
    }

    if (snake_contains(app, candidate, app->length)) {
        return false;
    }

    if (obstacle_contains(app, candidate) || boss_rock_contains(app, candidate)) {
        return false;
    }

    if (is_launcher_cell(app, candidate) || grid_cell_equals(candidate, app->bossPos)) {
        return false;
    }

    app->obstacles[app->obstacleCount] = candidate;
    app->obstacleCount++;
    return true;
}

static void expand_boss_bush_clusters(App *app) {
    int seedCount = app->obstacleCount;
    int i;

    for (i = 0; i < seedCount; i++) {
        CellPos seed = app->obstacles[i];
        CellPos lastAdded = seed;
        bool added = false;
        int dirs[4] = {0, 1, 2, 3};
        int j;

        if (GetRandomValue(0, 99) > 55) {
            continue;
        }

        for (j = 0; j < 4; j++) {
            int k = GetRandomValue(j, 3);
            int t = dirs[j];
            dirs[j] = dirs[k];
            dirs[k] = t;
        }

        for (j = 0; j < 4 && !added; j++) {
            int dx = 0;
            int dy = 0;

            if (dirs[j] == 0) {
                dx = 1;
            } else if (dirs[j] == 1) {
                dx = -1;
            } else if (dirs[j] == 2) {
                dy = 1;
            } else {
                dy = -1;
            }

            if (add_boss_bush_neighbor(app, seed, dx, dy)) {
                lastAdded = (CellPos){seed.x + dx, seed.y + dy};
                added = true;
            }
        }

        if (added && GetRandomValue(0, 99) < 38) {
            int dx2 = lastAdded.x - seed.x;
            int dy2 = lastAdded.y - seed.y;
            if (dx2 != 0 || dy2 != 0) {
                add_boss_bush_neighbor(app, lastAdded, dx2, dy2);
            }
        }
    }
}

static void clear_boss_projectiles(App *app) {
    int i;
    for (i = 0; i < MAX_BOSS_PROJECTILES; i++) {
        app->bossProjectiles[i].active = false;
    }
}

static void schedule_next_boss_battle_fruit(App *app) {
    app->nextBossBattleFruitSpawnTime = app->gameplayTime + 1.2 + ((double)GetRandomValue(0, 6) / 10.0);
}

static int boss_battle_fruit_count(const App *app) {
    int i;
    int count = 0;

    for (i = 0; i < MAX_BOSS_AMMO_FRUITS; i++) {
        if (app->bossBattleFruitActive[i]) {
            count++;
        }
    }

    return count;
}

static bool spawn_boss_battle_fruit(App *app) {
    int tries;
    int slot;

    for (slot = 0; slot < MAX_BOSS_AMMO_FRUITS; slot++) {
        if (!app->bossBattleFruitActive[slot]) {
            break;
        }
    }

    if (slot >= MAX_BOSS_AMMO_FRUITS) {
        return false;
    }

    for (tries = 0; tries < 256; tries++) {
        CellPos candidate;
        int dx;
        int dy;
        int dist;

        candidate.x = GetRandomValue(0, app->grid.width - 1);
        candidate.y = GetRandomValue(0, app->grid.height - 1);

        if (snake_contains(app, candidate, app->length)) {
            continue;
        }

        if (obstacle_contains(app, candidate) || boss_rock_contains(app, candidate)) {
            continue;
        }

        if (grid_cell_equals(candidate, app->food) || is_launcher_cell(app, candidate) || grid_cell_equals(candidate, app->bossPos)) {
            continue;
        }

        dx = candidate.x - app->bossPos.x;
        dy = candidate.y - app->bossPos.y;
        dist = abs(dx) + abs(dy);
        if (dist < 2 || dist > 6) {
            continue;
        }

        app->bossBattleFruits[slot] = candidate;
        app->bossBattleFruitActive[slot] = true;
        return true;
    }

    return false;
}

static void generate_boss_rocks(App *app) {
    int tries = 0;

    app->bossRockCount = 0;

    while (app->bossRockCount < MAX_BOSS_ROCKS && tries < 2000) {
        CellPos candidate;
        int distBoss;
        tries++;

        candidate.x = GetRandomValue(0, app->grid.width - 1);
        candidate.y = GetRandomValue(0, app->grid.height - 1);

        if (snake_contains(app, candidate, app->length)) {
            continue;
        }

        if (obstacle_contains(app, candidate) || boss_rock_contains(app, candidate)) {
            continue;
        }

        if (grid_cell_equals(candidate, app->food) || grid_cell_equals(candidate, app->bossPos) || is_launcher_cell(app, candidate)) {
            continue;
        }

        distBoss = abs(candidate.x - app->bossPos.x) + abs(candidate.y - app->bossPos.y);
        if (distBoss < 2) {
            continue;
        }

        app->bossRocks[app->bossRockCount] = candidate;
        app->bossRockCount++;
    }
}

static void move_boss_predator(App *app) {
    CellPos head = app->segments[0];
    CellPos candidate = app->bossPos;
    int dx = head.x - app->bossPos.x;
    int dy = head.y - app->bossPos.y;

    if (GetRandomValue(0, 99) < 70) {
        if (abs(dx) >= abs(dy)) {
            candidate.x += (dx > 0) ? 1 : -1;
        } else {
            candidate.y += (dy > 0) ? 1 : -1;
        }
    } else {
        int r = GetRandomValue(0, 3);
        if (r == 0) {
            candidate.x += 1;
        } else if (r == 1) {
            candidate.x -= 1;
        } else if (r == 2) {
            candidate.y += 1;
        } else {
            candidate.y -= 1;
        }
    }

    if (!grid_in_bounds(&app->grid, candidate.x, candidate.y)) {
        return;
    }

    if (boss_rock_contains(app, candidate)) {
        return;
    }

    app->bossPos = candidate;
}

static void boss_fire_projectile(App *app, CellPos target) {
    int i;
    float dx = (float)target.x - (float)app->bossPos.x;
    float dy = (float)target.y - (float)app->bossPos.y;
    float len = sqrtf((dx * dx) + (dy * dy));
    float speed = BOSS_PROJECTILE_SPEED;

    if (len < 0.001f) {
        return;
    }

    for (i = 0; i < MAX_BOSS_PROJECTILES; i++) {
        BossProjectile *p = &app->bossProjectiles[i];
        if (!p->active) {
            p->active = true;
            p->x = (float)app->bossPos.x + 0.5f;
            p->y = (float)app->bossPos.y + 0.5f;
            p->vx = (dx / len) * speed;
            p->vy = (dy / len) * speed;
            return;
        }
    }
}

static void update_boss_projectiles(App *app, float dt) {
    int i;

    for (i = 0; i < MAX_BOSS_PROJECTILES; i++) {
        BossProjectile *p = &app->bossProjectiles[i];
        if (!p->active) {
            continue;
        }

        p->x += p->vx * dt;
        p->y += p->vy * dt;

        if (p->x < 0.0f || p->x >= (float)app->grid.width || p->y < 0.0f || p->y >= (float)app->grid.height) {
            p->active = false;
            continue;
        }

        {
            CellPos projCell = {(int)p->x, (int)p->y};
            if (obstacle_contains(app, projCell) || boss_rock_contains(app, projCell)) {
                p->active = false;
                continue;
            }
        }

        {
            int s;
            for (s = 0; s < app->length; s++) {
                float sx = (float)app->segments[s].x + 0.5f;
                float sy = (float)app->segments[s].y + 0.5f;
                float dx = sx - p->x;
                float dy = sy - p->y;
                if ((dx * dx) + (dy * dy) <= 0.16f) {
                    p->active = false;
                    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
                        if (app->playerHitCooldown <= 0.0) {
                            app->playerHp -= 1;
                            app->playerHitCooldown = BOSS_PLAYER_HIT_COOLDOWN;
                            if (app->playerHp <= 0) {
                                app->playerHp = 0;
                                app->alive = false;
                                app->paused = true;
                                return;
                            }
                        }
                    } else {
                        app->alive = false;
                        app->paused = true;
                        return;
                    }
                    break;
                }
            }
        }
    }
}

static bool apply_boss_touch_damage(App *app) {
    if (app->playerHitCooldown > 0.0) {
        return false;
    }

    app->playerHp -= 1;
    app->playerHitCooldown = BOSS_PLAYER_HIT_COOLDOWN;
    if (app->playerHp <= 0) {
        app->playerHp = 0;
        app->alive = false;
        app->paused = true;
        return true;
    }

    return false;
}

static void setup_snake(App *app) {
    int cx = app->grid.width / 2;
    int cy = app->grid.height / 2;

    app->length = 3;
    app->dir = DIR_RIGHT;
    app->nextDir = DIR_RIGHT;

    app->segments[0] = (CellPos){cx, cy};
    app->segments[1] = (CellPos){cx - 1, cy};
    app->segments[2] = (CellPos){cx - 2, cy};

    app->prevSegments[0] = app->segments[0];
    app->prevSegments[1] = app->segments[1];
    app->prevSegments[2] = app->segments[2];
}

static void setup_enemy_snake(App *app) {
    int ex = app->grid.width - 5;
    int ey = 3;

    app->enemyLength = 3;
    app->enemyDir = DIR_LEFT;
    app->enemyNextDir = DIR_LEFT;
    app->enemyAlive = true;

    app->enemySegments[0] = (CellPos){ex, ey};
    app->enemySegments[1] = (CellPos){ex + 1, ey};
    app->enemySegments[2] = (CellPos){ex + 2, ey};

    app->enemyPrevSegments[0] = app->enemySegments[0];
    app->enemyPrevSegments[1] = app->enemySegments[1];
    app->enemyPrevSegments[2] = app->enemySegments[2];
}

static bool add_zen_obstacle_neighbor(App *app, CellPos origin, int dx, int dy) {
    CellPos candidate = {origin.x + dx, origin.y + dy};

    if (app->obstacleCount >= app->maxObstacles) {
        return false;
    }

    if (!grid_in_bounds(&app->grid, candidate.x, candidate.y)) {
        return false;
    }

    if (snake_contains(app, candidate, app->length) || enemy_snake_contains(app, candidate, app->enemyLength)) {
        return false;
    }

    if (obstacle_contains(app, candidate)) {
        return false;
    }

    if (grid_cell_equals(candidate, app->food)) {
        return false;
    }

    app->obstacles[app->obstacleCount] = candidate;
    app->obstacleCount++;
    return true;
}

static void expand_zen_obstacle_clusters(App *app) {
    int seedCount = app->obstacleCount;
    int i;

    for (i = 0; i < seedCount; i++) {
        CellPos seed = app->obstacles[i];
        int dirs[4] = {0, 1, 2, 3};
        int branches = 1 + GetRandomValue(0, 1);
        int b;
        int j;

        for (j = 0; j < 4; j++) {
            int k = GetRandomValue(j, 3);
            int t = dirs[j];
            dirs[j] = dirs[k];
            dirs[k] = t;
        }

        for (b = 0; b < branches; b++) {
            int dx = 0;
            int dy = 0;

            if (dirs[b] == 0) {
                dx = 1;
            } else if (dirs[b] == 1) {
                dx = -1;
            } else if (dirs[b] == 2) {
                dy = 1;
            } else {
                dy = -1;
            }

            if (add_zen_obstacle_neighbor(app, seed, dx, dy) && GetRandomValue(0, 99) < 45) {
                CellPos second = {seed.x + dx, seed.y + dy};
                add_zen_obstacle_neighbor(app, second, dx, dy);
            }
        }
    }
}

static bool is_enemy_move_valid(const App *app, Direction dir) {
    CellPos next = wrap_cell(app, dir_next_cell(app->enemySegments[0], dir));

    if (obstacle_contains(app, next)) {
        return false;
    }

    if (enemy_snake_contains(app, next, app->enemyLength - 1)) {
        return false;
    }

    if (player_snake_body_contains(app, next)) {
        return false;
    }

    return true;
}

static void choose_enemy_direction(App *app) {
    CellPos head = app->enemySegments[0];
    int dx = app->food.x - head.x;
    int dy = app->food.y - head.y;
    Direction options[4];
    int count = 0;
    int i;

    if (abs(dx) >= abs(dy)) {
        options[count++] = (dx >= 0) ? DIR_RIGHT : DIR_LEFT;
        options[count++] = (dy >= 0) ? DIR_DOWN : DIR_UP;
    } else {
        options[count++] = (dy >= 0) ? DIR_DOWN : DIR_UP;
        options[count++] = (dx >= 0) ? DIR_RIGHT : DIR_LEFT;
    }

    options[count++] = app->enemyDir;
    options[count++] = (app->enemyDir == DIR_UP)
                           ? DIR_LEFT
                           : (app->enemyDir == DIR_DOWN)
                                 ? DIR_RIGHT
                                 : (app->enemyDir == DIR_LEFT) ? DIR_DOWN : DIR_UP;

    for (i = 0; i < count; i++) {
        if (!dir_is_opposite(app->enemyDir, options[i]) && is_enemy_move_valid(app, options[i])) {
            app->enemyNextDir = options[i];
            return;
        }
    }

    app->enemyNextDir = app->enemyDir;
}

static void move_player_snake(App *app, CellPos nextHead, bool grow) {
    int i;

    if (grow && app->length < app->maxLength) {
        for (i = app->length; i > 0; i--) {
            app->segments[i] = app->segments[i - 1];
        }
        app->segments[0] = nextHead;
        app->length++;
    } else {
        for (i = app->length - 1; i > 0; i--) {
            app->segments[i] = app->segments[i - 1];
        }
        app->segments[0] = nextHead;
    }
}

static void move_enemy_snake(App *app, CellPos nextHead, bool grow) {
    int i;

    if (grow && app->enemyLength < app->maxLength) {
        for (i = app->enemyLength; i > 0; i--) {
            app->enemySegments[i] = app->enemySegments[i - 1];
        }
        app->enemySegments[0] = nextHead;
        app->enemyLength++;
    } else {
        for (i = app->enemyLength - 1; i > 0; i--) {
            app->enemySegments[i] = app->enemySegments[i - 1];
        }
        app->enemySegments[0] = nextHead;
    }
}

static void zen_step(App *app) {
    CellPos nextPlayer;
    CellPos nextEnemy;
    bool playerBlocked = false;
    bool enemyBlocked = false;
    bool playerAte;
    bool enemyAte;
    int i;

    for (i = 0; i < app->length; i++) {
        app->prevSegments[i] = app->segments[i];
    }
    for (i = 0; i < app->enemyLength; i++) {
        app->enemyPrevSegments[i] = app->enemySegments[i];
    }

    app->dir = app->nextDir;
    choose_enemy_direction(app);
    app->enemyDir = app->enemyNextDir;

    nextPlayer = wrap_cell(app, dir_next_cell(app->segments[0], app->dir));
    nextEnemy = wrap_cell(app, dir_next_cell(app->enemySegments[0], app->enemyDir));

    if (enemy_snake_body_contains(app, nextPlayer)) {
        app->alive = false;
        app->zenMatchOver = true;
        app->paused = true;
        return;
    }

    if (player_snake_body_contains(app, nextEnemy)) {
        app->enemyAlive = false;
        app->zenMatchOver = true;
        app->paused = true;
        return;
    }

    if (snake_contains(app, nextPlayer, app->length - 1)) {
        app->alive = false;
        app->zenMatchOver = true;
        app->paused = true;
        return;
    }

    if (enemy_snake_contains(app, nextEnemy, app->enemyLength - 1)) {
        app->enemyAlive = false;
        app->zenMatchOver = true;
        app->paused = true;
        return;
    }

    if (obstacle_contains(app, nextPlayer)) {
        app->score -= 10;
        if (app->score < 0) {
            app->score = 0;
        }
        playerBlocked = true;
        nextPlayer = app->segments[0];
    }

    if (obstacle_contains(app, nextEnemy)) {
        app->zenEnemyScore -= 10;
        if (app->zenEnemyScore < 0) {
            app->zenEnemyScore = 0;
        }
        enemyBlocked = true;
        nextEnemy = app->enemySegments[0];
    }

    playerAte = !playerBlocked && grid_cell_equals(nextPlayer, app->food);
    enemyAte = !enemyBlocked && grid_cell_equals(nextEnemy, app->food);

    move_player_snake(app, nextPlayer, playerAte);
    move_enemy_snake(app, nextEnemy, enemyAte);

    if (playerAte) {
        app->score += 10;
        if (app->score > app->bestScore) {
            app->bestScore = app->score;
        }
    }

    if (enemyAte) {
        app->zenEnemyScore += 10;
    }

    if (playerAte || enemyAte) {
        spawn_food(app);
    }
}

void app_reset(App *app) {
    if (app == NULL) {
        return;
    }

    setup_snake(app);
    app->alive = true;
    app->paused = false;
    app->score = 0;
    app->zenEnemyScore = 0;
    app->zenEnemyScore = 0;
    app->coins = 0;
    app->gameplayTime = 0.0;
    app->zenTimeRemaining = 60.0;
    app->zenMatchOver = false;
    app->difficultyLevel = 1;
    app->nextDifficultyTime = DIFFICULTY_INTERVAL_SECONDS;
    app->stepInterval = 0.10;
    app->elapsed = 0.0;
    app->customizeNotEnoughCoins = false;
    app->waitingStart = false;
    app->enemyAlive = true;
    app->otherFruitActive = false;
    app->potionNoticeNoCoins = false;
    app->phasePotionTimeLeft = 0.0;
    app->potionFlashTime[0] = 0.0f;
    app->potionFlashTime[1] = 0.0f;
    app->potionFlashTime[2] = 0.0f;
    app->bossPos = (CellPos){app->grid.width / 2, app->grid.height / 2};
    app->bossMaxHp = 20;
    app->bossHp = app->bossMaxHp;
    app->playerMaxHp = BOSS_PLAYER_MAX_HP;
    app->playerHp = app->playerMaxHp;
    app->bossDefeated = false;
    app->bossAmmo = 0;
    {
        int i;
        for (i = 0; i < MAX_BOSS_AMMO_FRUITS; i++) {
            app->bossBattleFruitActive[i] = false;
            app->bossBattleFruits[i] = (CellPos){0, 0};
        }
    }
    app->bossShootCooldown = 0.0;
    app->bossMoveCooldown = 0.0;
    app->playerHitCooldown = 0.0;
    app->launcherCooldown = 0.0;
    app->launcherLastShotPos = (CellPos){0, 0};
    app->launcherLastShotValid = false;
    app->brokenObstaclePos = (CellPos){0, 0};
    app->brokenObstacleFlashTime = 0.0;
    app->bossRockCount = 0;
    clear_boss_projectiles(app);

    app->enemyLength = 0;

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        int sx = 4;
        int sy = app->grid.height - 4;
        app->length = 3;
        app->dir = DIR_RIGHT;
        app->nextDir = DIR_RIGHT;
        app->segments[0] = (CellPos){sx, sy};
        app->segments[1] = (CellPos){sx - 1, sy};
        app->segments[2] = (CellPos){sx - 2, sy};
        app->prevSegments[0] = app->segments[0];
        app->prevSegments[1] = app->segments[1];
        app->prevSegments[2] = app->segments[2];
    } else if (app->gameMode == GAME_MODE_ZEN) {
        setup_enemy_snake(app);
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        int initialCount = 0;
        while (initialCount < 4) {
            if (!spawn_boss_battle_fruit(app)) {
                break;
            }
            initialCount++;
        }
        schedule_next_boss_battle_fruit(app);
    } else if (app->gameMode != GAME_MODE_ZEN) {
        schedule_next_other_fruit_spawn(app);
    }

    if (app->gameMode == GAME_MODE_ZEN || app->gameMode == GAME_MODE_BOSS_FIGHT || app->gameMode == GAME_MODE_NORMAL) {
        generate_obstacles(app);

        if (app->gameMode == GAME_MODE_ZEN) {
            expand_zen_obstacle_clusters(app);
            app->stepInterval = 0.11;
        } else if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
            expand_boss_bush_clusters(app);
            generate_boss_rocks(app);
            app->stepInterval = 0.085;
        } else {
            app->stepInterval = 0.10;
        }
    } else {
        app->obstacleCount = 0;
        app->bossRockCount = 0;
        if (app->gameMode == GAME_MODE_ZEN) {
            app->stepInterval = 0.13;
        }
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        app->food = (CellPos){-1, -1};
    } else {
        spawn_food(app);
    }
}

static void app_start_play(App *app) {
    app_reset(app);
    app->screen = APP_SCREEN_PLAY;
}

void app_set_direction(App *app, Direction dir) {
    if (app == NULL || !app->alive) {
        return;
    }

    if (!dir_is_opposite(app->dir, dir)) {
        app->nextDir = dir;
    }
}

void app_toggle_pause(App *app) {
    if (app == NULL || !app->alive) {
        return;
    }

    app->paused = !app->paused;
}

static void snake_step(App *app) {
    CellPos nextHead;
    int ateFood;
    int ateOtherFruit;
    int enteredLauncher;
    bool phaseActive = app->phasePotionTimeLeft > 0.0;

    {
        int i;
        for (i = 0; i < app->length; i++) {
            app->prevSegments[i] = app->segments[i];
        }
    }

    app->dir = app->nextDir;
    nextHead = wrap_cell(app, dir_next_cell(app->segments[0], app->dir));

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        if (!phaseActive && boss_rock_contains(app, nextHead)) {
            remove_boss_rock_at(app, nextHead);
            app->playerHp -= 2;
            if (app->playerHp <= 0) {
                app->playerHp = 0;
                app->alive = false;
                app->paused = true;
                return;
            }
        }
    } else {
        if (!phaseActive && obstacle_contains(app, nextHead)) {
            app->alive = false;
            app->paused = true;
            return;
        }
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT && grid_cell_equals(nextHead, app->bossPos)) {
        if (apply_boss_touch_damage(app)) {
            return;
        }
    }

    ateFood = (app->gameMode != GAME_MODE_BOSS_FIGHT) && grid_cell_equals(nextHead, app->food);
    ateOtherFruit = app->otherFruitActive && grid_cell_equals(nextHead, app->otherFruit);
    {
        int collisionCheckLength = ateFood ? app->length : app->length - 1;
        if (snake_contains(app, nextHead, collisionCheckLength)) {
            app->alive = false;
            app->paused = true;
            return;
        }
    }

    if (ateFood && app->length < app->maxLength) {
        int i;
        for (i = app->length; i > 0; i--) {
            app->segments[i] = app->segments[i - 1];
        }
        app->segments[0] = nextHead;
        app->length++;
        app->score += 10;
        if (app->score > app->bestScore) {
            app->bestScore = app->score;
        }
        spawn_food(app);
    } else {
        int i;
        for (i = app->length - 1; i > 0; i--) {
            app->segments[i] = app->segments[i - 1];
        }
        app->segments[0] = nextHead;
    }

    if (ateOtherFruit) {
        app->otherFruitActive = false;
        app->coins += 3;
        app->bankCoins += 3;
        if (app->coins > app->bestCoins) {
            app->bestCoins = app->coins;
        }
        schedule_next_other_fruit_spawn(app);
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        int f;
        for (f = 0; f < MAX_BOSS_AMMO_FRUITS; f++) {
            if (app->bossBattleFruitActive[f] && grid_cell_equals(nextHead, app->bossBattleFruits[f])) {
                app->bossBattleFruitActive[f] = false;
                if (app->bossAmmo < BOSS_MAX_AMMO) {
                    app->bossAmmo += 1;
                }
                break;
            }
        }
    }

    enteredLauncher = is_launcher_cell(app, app->segments[0]) && !is_launcher_cell(app, app->prevSegments[0]);
    if (app->gameMode == GAME_MODE_BOSS_FIGHT && enteredLauncher && app->bossAmmo > 0) {
        int ammoSpent = app->bossAmmo;

        app->bossHp -= ammoSpent;
        app->bossAmmo = 0;
        app->launcherCooldown = 0.35;
        app->launcherLastShotPos = app->segments[0];
        app->launcherLastShotValid = true;
        if (app->bossHp <= 0) {
            app->bossHp = 0;
            app->coins += 10;
            app->bankCoins += 10;
            app->bossDefeated = true;
            app->paused = true;
            clear_boss_projectiles(app);
        }
    }
}

bool app_init(App *app) {
    int cellCount;
    int i;

    if (app == NULL) {
        return false;
    }

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Snake - Mini Projet C + Raylib");
    SetTargetFPS(60);

    app->cellSize = 28;
    app->offsetX = 36;
    app->offsetY = 64;
    app->stepInterval = 0.10;
    app->elapsed = 0.0;
    app->score = 0;
    app->bestScore = 0;
    app->coins = 0;
    app->bestCoins = 0;
    app->bankCoins = 100;
    app->lifePotionCount = 0;
    app->phasePotionCount = 0;
    app->thirdPotionCount = 0;
    app->gameplayTime = 0.0;
    app->bestGameplayTime = 0.0;
    app->zenTimeRemaining = 60.0;
    app->phasePotionTimeLeft = 0.0;
    app->potionFlashTime[0] = 0.0f;
    app->potionFlashTime[1] = 0.0f;
    app->potionFlashTime[2] = 0.0f;
    app->difficultyLevel = 1;
    app->nextDifficultyTime = DIFFICULTY_INTERVAL_SECONDS;
    app->screen = APP_SCREEN_MENU;
    app->menuIndex = 0;
    app->gameMode = GAME_MODE_ZEN;
    app->selectedGameMode = GAME_MODE_ZEN;
    app->colorIndex = 0;
    app->selectedColorIndex = 0;
    app->patternIndex = 0;
    app->selectedPatternIndex = 0;
    app->customizeSelectingPattern = false;
    app->otherFruitActive = false;
    app->nextOtherFruitSpawnTime = 0.0;
    app->bossPos = (CellPos){0, 0};
    app->bossHp = 0;
    app->bossMaxHp = 0;
    app->playerHp = 0;
    app->playerMaxHp = BOSS_PLAYER_MAX_HP;
    app->bossDefeated = false;
    app->enemyAlive = true;
    app->zenMatchOver = false;
    app->potionNoticeNoCoins = false;
    app->bossAmmo = 0;
    {
        int i;
        for (i = 0; i < MAX_BOSS_AMMO_FRUITS; i++) {
            app->bossBattleFruitActive[i] = false;
            app->bossBattleFruits[i] = (CellPos){0, 0};
        }
    }
    app->nextBossBattleFruitSpawnTime = 0.0;
    app->bossShootCooldown = 0.0;
    app->playerHitCooldown = 0.0;
    app->launcherCooldown = 0.0;
    app->launcherLastShotPos = (CellPos){0, 0};
    app->launcherLastShotValid = false;
    app->brokenObstaclePos = (CellPos){0, 0};
    app->brokenObstacleFlashTime = 0.0;
    clear_boss_projectiles(app);
    for (i = 0; i < COLOR_COUNT; i++) {
        app->ownedColors[i] = false;
    }
    app->ownedColors[0] = true;
    app->ownedColors[1] = true;
    app->customizeNotEnoughCoins = false;
    app->waitingStart = false;
    app->exitRequested = false;

    if (!grid_init(&app->grid, GRID_WIDTH, GRID_HEIGHT)) {
        CloseWindow();
        return false;
    }

    cellCount = GRID_WIDTH * GRID_HEIGHT;
    app->segments = (CellPos *)malloc((size_t)cellCount * sizeof(CellPos));
    if (app->segments == NULL) {
        grid_free(&app->grid);
        CloseWindow();
        return false;
    }

    app->prevSegments = (CellPos *)malloc((size_t)cellCount * sizeof(CellPos));
    if (app->prevSegments == NULL) {
        free(app->segments);
        app->segments = NULL;
        grid_free(&app->grid);
        CloseWindow();
        return false;
    }

    app->enemySegments = (CellPos *)malloc((size_t)cellCount * sizeof(CellPos));
    if (app->enemySegments == NULL) {
        free(app->prevSegments);
        free(app->segments);
        app->prevSegments = NULL;
        app->segments = NULL;
        grid_free(&app->grid);
        CloseWindow();
        return false;
    }

    app->enemyPrevSegments = (CellPos *)malloc((size_t)cellCount * sizeof(CellPos));
    if (app->enemyPrevSegments == NULL) {
        free(app->enemySegments);
        free(app->prevSegments);
        free(app->segments);
        app->enemySegments = NULL;
        app->prevSegments = NULL;
        app->segments = NULL;
        grid_free(&app->grid);
        CloseWindow();
        return false;
    }

    app->obstacles = (CellPos *)malloc((size_t)cellCount * sizeof(CellPos));
    if (app->obstacles == NULL) {
        free(app->enemyPrevSegments);
        free(app->enemySegments);
        free(app->prevSegments);
        free(app->segments);
        app->enemyPrevSegments = NULL;
        app->enemySegments = NULL;
        app->prevSegments = NULL;
        app->segments = NULL;
        grid_free(&app->grid);
        CloseWindow();
        return false;
    }

    app->maxLength = cellCount;
    app->maxObstacles = cellCount;
    app->obstacleCount = 0;
    app_start_play(app);
    app->screen = APP_SCREEN_MENU;

    return true;
}

void app_shutdown(App *app) {
    if (app == NULL) {
        return;
    }

    free(app->segments);
    free(app->prevSegments);
    free(app->enemySegments);
    free(app->enemyPrevSegments);
    free(app->obstacles);
    app->segments = NULL;
    app->prevSegments = NULL;
    app->enemySegments = NULL;
    app->enemyPrevSegments = NULL;
    app->obstacles = NULL;
    grid_free(&app->grid);
    CloseWindow();
}

void app_update(App *app) {
    if (app == NULL) {
        return;
    }

    input_handle(app);

    if (app->screen != APP_SCREEN_PLAY) {
        return;
    }

    if (!app->alive || app->paused) {
        return;
    }

    {
        float dt = GetFrameTime();
        app->gameplayTime += dt;

        if (app->launcherCooldown > 0.0) {
            app->launcherCooldown -= dt;
        }

        if (app->playerHitCooldown > 0.0) {
            app->playerHitCooldown -= dt;
        }

        if (app->phasePotionTimeLeft > 0.0) {
            app->phasePotionTimeLeft -= dt;
            if (app->phasePotionTimeLeft < 0.0) {
                app->phasePotionTimeLeft = 0.0;
            }
        }

        if (app->brokenObstacleFlashTime > 0.0) {
            app->brokenObstacleFlashTime -= dt;
            if (app->brokenObstacleFlashTime < 0.0) {
                app->brokenObstacleFlashTime = 0.0;
            }
        }

        if (app->gameMode == GAME_MODE_ZEN && !app->zenMatchOver) {
            app->zenTimeRemaining -= dt;
            if (app->zenTimeRemaining <= 0.0) {
                app->zenTimeRemaining = 0.0;
                app->zenMatchOver = true;
                app->paused = true;
                return;
            }
        }

        if (app->gameMode == GAME_MODE_BOSS_FIGHT && !app->bossDefeated) {
            CellPos head = app->segments[0];
            int distToBoss = abs(head.x - app->bossPos.x) + abs(head.y - app->bossPos.y);

            while (boss_battle_fruit_count(app) < 4 && app->gameplayTime >= app->nextBossBattleFruitSpawnTime) {
                if (!spawn_boss_battle_fruit(app)) {
                    break;
                }
                schedule_next_boss_battle_fruit(app);
            }

            app->bossShootCooldown -= dt;
            app->bossMoveCooldown -= dt;

            if (app->bossMoveCooldown <= 0.0) {
                move_boss_predator(app);
                app->bossMoveCooldown = BOSS_MOVE_INTERVAL_SECONDS;

                if (snake_contains(app, app->bossPos, app->length)) {
                    if (apply_boss_touch_damage(app)) {
                        if (app->gameplayTime > app->bestGameplayTime) {
                            app->bestGameplayTime = app->gameplayTime;
                        }
                        return;
                    }
                }
            }

            if (distToBoss <= 6 && app->bossShootCooldown <= 0.0) {
                boss_fire_projectile(app, head);
                app->bossShootCooldown = BOSS_SHOOT_INTERVAL_SECONDS;
            }

            update_boss_projectiles(app, dt);
            if (!app->alive) {
                if (app->gameplayTime > app->bestGameplayTime) {
                    app->bestGameplayTime = app->gameplayTime;
                }
                return;
            }
        }
    }

    if (app->gameMode != GAME_MODE_BOSS_FIGHT && app->gameMode != GAME_MODE_ZEN && !app->otherFruitActive &&
        app->gameplayTime >= app->nextOtherFruitSpawnTime) {
        spawn_other_fruit(app);
        if (!app->otherFruitActive) {
            schedule_next_other_fruit_spawn(app);
        }
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        double difficultyInterval = (app->gameMode == GAME_MODE_BOSS_FIGHT) ? 12.0 : DIFFICULTY_INTERVAL_SECONDS;
        double speedStep = (app->gameMode == GAME_MODE_BOSS_FIGHT) ? 0.006 : 0.004;

        while (app->gameplayTime >= app->nextDifficultyTime) {
            app->difficultyLevel++;
            app->nextDifficultyTime += difficultyInterval;

            add_random_obstacle(app);
            if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
                add_random_obstacle(app);
            }

            app->stepInterval -= speedStep;
            if (app->stepInterval < 0.05) {
                app->stepInterval = 0.05;
            }
        }
    }

    app->elapsed += GetFrameTime();
    while (app->elapsed >= app->stepInterval) {
        app->elapsed -= app->stepInterval;
        if (app->gameMode == GAME_MODE_ZEN) {
            zen_step(app);
        } else {
            snake_step(app);
        }

        if (!app->alive) {
            if (app->gameplayTime > app->bestGameplayTime) {
                app->bestGameplayTime = app->gameplayTime;
            }
            break;
        }

        if (app->gameMode == GAME_MODE_ZEN && app->zenMatchOver) {
            break;
        }
    }
}

void app_draw(const App *app) {
    render_frame(app);
}
