#include "render.h"

#include <math.h>
#include <stdio.h>

#include <raylib.h>

static const Color SNAKE_PALETTE[COLOR_COUNT] = {
    {245, 245, 245, 255},
    {111, 196, 255, 255},
    {155, 89, 182, 255},
    {241, 196, 15, 255},
    {230, 126, 34, 255},
    {231, 76, 60, 255},
    {26, 188, 156, 255}};

static const char *MODE_NAMES[2] = {
    "Zen Mode",
    "Boss Fight"};

static const char *PATTERN_NAMES[PATTERN_COUNT] = {
    "Plain",
    "Stripes",
    "Squares",
    "Wavy"};

static float clamp01(float v) {
    if (v < 0.0f) {
        return 0.0f;
    }
    if (v > 1.0f) {
        return 1.0f;
    }
    return v;
}

static float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
}

static float lerp_wrapf(float a, float b, float t, int size) {
    float delta = b - a;
    float half = (float)size * 0.5f;

    if (delta > half) {
        delta -= (float)size;
    } else if (delta < -half) {
        delta += (float)size;
    }

    {
        float v = a + (delta * t);
        while (v < 0.0f) {
            v += (float)size;
        }
        while (v >= (float)size) {
            v -= (float)size;
        }
        return v;
    }
}

static Color lerp_color(Color a, Color b, float t) {
    Color out;
    out.r = (unsigned char)lerpf((float)a.r, (float)b.r, t);
    out.g = (unsigned char)lerpf((float)a.g, (float)b.g, t);
    out.b = (unsigned char)lerpf((float)a.b, (float)b.b, t);
    out.a = (unsigned char)lerpf((float)a.a, (float)b.a, t);
    return out;
}

static Color pattern_accent(Color base) {
    bool isWhiteBase = (base.r >= 235 && base.g >= 235 && base.b >= 235);
    bool isBlueBase = (base.b >= 180 && base.g >= 110 && base.r <= 120);

    if (isWhiteBase) {
        return (Color){10, 10, 10, 255};
    }

    if (isBlueBase) {
        return (Color){10, 44, 106, 255};
    }

    return lerp_color(base, (Color){255, 255, 255, 255}, 0.30f);
}

static const char* format_time(double seconds) {
    static char buffer[20];
    int mins = (int)seconds / 60;
    int secs = (int)seconds % 60;
    snprintf(buffer, sizeof(buffer), "%02d:%02d", mins, secs);
    return buffer;
}

static void draw_gradient_background(const App *app) {
    if (app->screen == APP_SCREEN_PLAY && app->gameMode == GAME_MODE_NORMAL) {
        DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){243, 205, 138, 255},
                               (Color){209, 161, 96, 255});

        DrawCircleGradient((int)((float)GetScreenWidth() * 0.72f), (int)((float)GetScreenHeight() * 0.22f),
                           (float)GetScreenHeight() * 0.55f, (Color){255, 236, 188, 110}, (Color){0, 0, 0, 0});
        DrawCircleGradient((int)((float)GetScreenWidth() * 0.25f), (int)((float)GetScreenHeight() * 0.86f),
                           (float)GetScreenWidth() * 0.45f, (Color){178, 130, 74, 80}, (Color){0, 0, 0, 0});
        return;
    }

    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){20, 29, 40, 255},
                           (Color){10, 14, 21, 255});

    DrawCircleGradient(GetScreenWidth() / 2, GetScreenHeight() / 2, (float)GetScreenHeight() * 0.72f,
                       (Color){70, 110, 145, 34}, (Color){0, 0, 0, 0});
}

static void draw_potion_bottle(int x, int y, Color bottleColor) {
    DrawRectangleRounded((Rectangle){(float)x, (float)y + 14.0f, 28.0f, 36.0f}, 0.35f, 8, bottleColor);
    DrawRectangleRounded((Rectangle){(float)x + 9.0f, (float)y + 6.0f, 10.0f, 14.0f}, 0.2f, 4,
                         (Color){200, 200, 200, 255});
    DrawRectangle((int)x + 7, (int)y + 2, 14, 6, (Color){160, 120, 80, 255});
    DrawRectangle((int)x + 4, (int)y + 20, 4, 18, (Color){255, 255, 255, 45});
}

static void draw_cell_xy(const App *app, float gx, float gy, Color color) {
    int px = app->offsetX + (int)(gx * (float)app->cellSize);
    int py = app->offsetY + (int)(gy * (float)app->cellSize);
    DrawRectangle(px + 1, py + 1, app->cellSize - 2, app->cellSize - 2, color);
}

static void draw_rock_cell(const App *app, int gx, int gy) {
    if (app->gameMode == GAME_MODE_NORMAL) {
        int px = app->offsetX + gx * app->cellSize;
        int py = app->offsetY + gy * app->cellSize;
        int cs = app->cellSize;

        DrawRectangle(px + 1, py + 1, cs - 2, cs - 2, (Color){153, 113, 70, 255});
        DrawRectangle(px + 4, py + 4, cs - 8, cs - 8, (Color){178, 134, 88, 255});
        DrawCircle(px + cs / 3, py + cs / 3, 2.0f, (Color){124, 89, 55, 220});
        DrawCircle(px + (cs * 2) / 3, py + (cs * 2) / 3, 2.0f, (Color){124, 89, 55, 220});
        return;
    }

    draw_cell_xy(app, (float)gx, (float)gy, (Color){58, 62, 68, 255});
}

static void draw_bush_cell(const App *app, int gx, int gy) {
    int px = app->offsetX + gx * app->cellSize;
    int py = app->offsetY + gy * app->cellSize;
    int cs = app->cellSize;
    Color leafA = (Color){39, 174, 96, 255};
    Color leafB = (Color){22, 130, 68, 255};
    float rMain = (float)cs * 0.31f;
    float rSide = (float)cs * 0.24f;

    DrawRectangleRounded((Rectangle){(float)(px + 1), (float)(py + 1), (float)(cs - 2), (float)(cs - 2)},
                         0.48f, 8, leafA);
    DrawCircle(px + cs / 2, py + cs / 2 + 1, rMain, leafA);
    DrawCircle(px + cs / 2 - cs / 4, py + cs / 2 + 2, rSide, leafB);
    DrawCircle(px + cs / 2 + cs / 4, py + cs / 2 - 1, rSide, leafB);
    DrawCircle(px + cs / 2, py + cs / 2 - cs / 4, rSide * 0.9f, leafB);
}

static void draw_launcher_cell(const App *app, CellPos p, bool firing) {
    int px = app->offsetX + p.x * app->cellSize;
    int py = app->offsetY + p.y * app->cellSize;
    int cs = app->cellSize;
    Color shell = (Color){18, 18, 18, 255};
    Color inner = (Color){46, 46, 46, 255};

    DrawRectangleRounded((Rectangle){(float)(px + 1), (float)(py + 1), (float)(cs - 2), (float)(cs - 2)},
                         0.22f, 6, shell);
    DrawRectangleRounded((Rectangle){(float)(px + 5), (float)(py + 5), (float)(cs - 10), (float)(cs - 10)},
                         0.20f, 6, inner);
    DrawCircle(px + cs / 2, py + cs / 2, (float)cs * 0.14f, (Color){88, 88, 88, 255});

    if (firing) {
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 30.0f);
        Color flash = lerp_color((Color){255, 95, 40, 255}, (Color){255, 220, 120, 255}, pulse);
        DrawRectangleLinesEx((Rectangle){(float)(px + 1), (float)(py + 1), (float)(cs - 2), (float)(cs - 2)}, 3.0f,
                             flash);
        DrawCircle(px + cs / 2, py + cs / 2, (float)cs * 0.18f, flash);
    }
}

static void draw_pattern_overlay(int px, int py, int size, int pattern, Color base, bool allowWavyVisual) {
    int midX = px + size / 2;
    int midY = py + size / 2;
    int pad = 3;
    int thick = (size >= 40) ? 5 : 3;
    Color accent = pattern_accent(base);

    if (pattern == 1) {
        DrawRectangleRounded((Rectangle){(float)(midX - thick / 2), (float)(py + pad), (float)thick,
                                         (float)(size - (pad * 2))},
                             0.85f, 12, accent);
    } else if (pattern == 2) {
        int outerSize = (size >= 40) ? 16 : 12;
        int innerSize = (size >= 40) ? 8 : 6;
        int outerX = midX - outerSize / 2;
        int outerY = midY - outerSize / 2;
        int innerX = midX - innerSize / 2;
        int innerY = midY - innerSize / 2;

        DrawRectangleRounded((Rectangle){(float)outerX, (float)outerY, (float)outerSize, (float)outerSize},
                             0.25f, 6, accent);
        DrawRectangleRounded((Rectangle){(float)innerX, (float)innerY, (float)innerSize, (float)innerSize},
                             0.20f, 4, base);
    } else if (pattern == 3) {
        if (!allowWavyVisual) {
            return;
        }

        {
            int y;
            float phase = (float)GetTime() * 4.0f;
            float amplitude = (size >= 40) ? 4.0f : 3.0f;
            float freq = 0.75f;
            int waveThickness = (size >= 40) ? 3 : 2;
            Color wavyDark = lerp_color(base, (Color){12, 12, 12, 255}, 0.45f);
            Color wavyLight = lerp_color(base, (Color){255, 255, 255, 255}, 0.25f);
            for (y = pad + 2; y < size - pad - 1; y += 4) {
                float offset = sinf(((float)y * freq) + phase) * amplitude;
                Color waveColor = ((y / 4) % 2 == 0) ? wavyDark : wavyLight;
                DrawLineEx((Vector2){(float)(px + pad), (float)(py + y + offset)},
                           (Vector2){(float)(px + size - pad), (float)(py + y - offset)},
                           (float)waveThickness, waveColor);
            }
        }
    }
}

static void draw_status_bar(int x, int y, int w, int h, int value, int maxValue, Color fillColor, Color backColor) {
    int fillW = 0;
    float ratio = 0.0f;

    if (maxValue > 0) {
        ratio = (float)value / (float)maxValue;
        if (ratio < 0.0f) {
            ratio = 0.0f;
        }
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
        fillW = (int)((float)w * ratio);
    }

    DrawRectangle(x, y, w, h, backColor);
    if (fillW > 0) {
        DrawRectangle(x, y, fillW, h, fillColor);
    }
    DrawRectangleLines(x, y, w, h, (Color){230, 230, 230, 210});
}

static void draw_snake_cell_xy(const App *app, float gx, float gy, Color color, bool isHead, int pattern, int segmentIndex) {
    int px = app->offsetX + (int)(gx * (float)app->cellSize);
    int py = app->offsetY + (int)(gy * (float)app->cellSize);
    int size = app->cellSize - 2;

    DrawRectangle(px + 1, py + 1, size, size, color);
    {
        int overlayPattern = isHead ? 0 : pattern;
        if (pattern == 1) {
            int innerX = px + 1;
            int innerY = py + 1;
            int midX = innerX + size / 2;
            int midY = innerY + size / 2;
            int stripeThick = (size >= 40) ? 6 : 4;
            bool drawH = false;
            bool drawV = false;
            Color stripeColor = pattern_accent(color);

            if (!isHead) {
                CellPos cur = app->segments[segmentIndex];
                if (segmentIndex > 0) {
                    CellPos prev = app->segments[segmentIndex - 1];
                    if (prev.x != cur.x) {
                        drawH = true;
                    }
                    if (prev.y != cur.y) {
                        drawV = true;
                    }
                }
                if (segmentIndex < app->length - 1) {
                    CellPos next = app->segments[segmentIndex + 1];
                    if (next.x != cur.x) {
                        drawH = true;
                    }
                    if (next.y != cur.y) {
                        drawV = true;
                    }
                }
            }

            if (drawH) {
                DrawRectangleRounded((Rectangle){(float)(innerX + 1), (float)(midY - stripeThick / 2),
                                                 (float)(size - 2), (float)stripeThick},
                                     0.95f, 16, stripeColor);
            }
            if (drawV) {
                DrawRectangleRounded((Rectangle){(float)(midX - stripeThick / 2), (float)(innerY + 1),
                                                 (float)stripeThick, (float)(size - 2)},
                                     0.95f, 16, stripeColor);
            }

            overlayPattern = 0;
        }
        draw_pattern_overlay(px + 1, py + 1, size, overlayPattern, color, false);
    }

    if (isHead) {
        int eyeRadius = (size >= 20) ? 2 : 1;
        int eyeYTop = py + 8;
        int leftEyeX = px + 8;
        int rightEyeX = px + size - 7;

        DrawRectangle(px + 6, py + 6, size - 10, size - 10, lerp_color(color, (Color){255, 255, 255, 255}, 0.22f));

        switch (app->dir) {
            case DIR_UP:
                eyeYTop = py + 8;
                leftEyeX = px + 8;
                rightEyeX = px + size - 7;
                break;
            case DIR_DOWN:
                eyeYTop = py + size - 7;
                leftEyeX = px + 8;
                rightEyeX = px + size - 7;
                break;
            case DIR_LEFT:
                eyeYTop = py + 8;
                leftEyeX = px + 7;
                rightEyeX = px + 7;
                break;
            case DIR_RIGHT:
                eyeYTop = py + 8;
                leftEyeX = px + size - 6;
                rightEyeX = px + size - 6;
                break;
        }

        if (app->dir == DIR_LEFT || app->dir == DIR_RIGHT) {
            DrawCircle(leftEyeX, eyeYTop, (float)eyeRadius, (Color){20, 20, 20, 255});
            DrawCircle(rightEyeX, py + size - 8, (float)eyeRadius, (Color){20, 20, 20, 255});
        } else {
            DrawCircle(leftEyeX, eyeYTop, (float)eyeRadius, (Color){20, 20, 20, 255});
            DrawCircle(rightEyeX, eyeYTop, (float)eyeRadius, (Color){20, 20, 20, 255});
        }
    }
}

static void draw_board(const App *app) {
    int y;
    float t = 1.0f;
    int pattern = app->patternIndex % PATTERN_COUNT;
    Color selectedBase = SNAKE_PALETTE[app->colorIndex % COLOR_COUNT];
    Color headBase = selectedBase;
    Color bodyTail = lerp_color(headBase, (Color){20, 20, 20, 255}, 0.25f);

    if (pattern == 1 || pattern == 2) {
        bodyTail = selectedBase;
    } else if (pattern == 3) {
        headBase = lerp_color(selectedBase, (Color){10, 10, 10, 255}, 0.55f);
        bodyTail = lerp_color(selectedBase, (Color){255, 255, 255, 255}, 0.25f);
    }

    if (app->alive && !app->paused && app->stepInterval > 0.0) {
        t = clamp01((float)(app->elapsed / app->stepInterval));
    }

    for (y = 0; y < app->grid.height; y++) {
        int x;
        for (x = 0; x < app->grid.width; x++) {
            int px = app->offsetX + x * app->cellSize;
            int py = app->offsetY + y * app->cellSize;
            Color gridColor = (app->gameMode == GAME_MODE_NORMAL) ? (Color){153, 114, 69, 140}
                                                                   : (Color){58, 74, 88, 125};
            DrawRectangleLines(px, py, app->cellSize, app->cellSize, gridColor);
        }
    }

    {
        int i;
        for (i = 0; i < app->obstacleCount; i++) {
            if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
                draw_bush_cell(app, app->obstacles[i].x, app->obstacles[i].y);
            } else {
                draw_rock_cell(app, app->obstacles[i].x, app->obstacles[i].y);
            }
        }
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        int r;
        for (r = 0; r < app->bossRockCount; r++) {
            draw_rock_cell(app, app->bossRocks[r].x, app->bossRocks[r].y);
        }
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT && app->brokenObstacleFlashTime > 0.0) {
        int fx = app->offsetX + app->brokenObstaclePos.x * app->cellSize;
        int fy = app->offsetY + app->brokenObstaclePos.y * app->cellSize;
        int cs = app->cellSize;
        float pulse = (float)(app->brokenObstacleFlashTime / 0.20);

        DrawCircle(fx + cs / 2, fy + cs / 2, 6.0f + (8.0f * (1.0f - pulse)), (Color){255, 170, 60, 180});
        DrawCircleLines(fx + cs / 2, fy + cs / 2, 8.0f + (10.0f * (1.0f - pulse)), (Color){255, 230, 120, 255});
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        CellPos leftLauncher = {2, app->grid.height / 2};
        CellPos rightLauncher = {app->grid.width - 3, app->grid.height / 2};
        CellPos activeLauncher = app->launcherLastShotValid ? app->launcherLastShotPos : leftLauncher;

        draw_launcher_cell(app, leftLauncher,
                           app->launcherCooldown > 0.0 && grid_cell_equals(activeLauncher, leftLauncher));
        draw_launcher_cell(app, rightLauncher,
                           app->launcherCooldown > 0.0 && grid_cell_equals(activeLauncher, rightLauncher));

        draw_cell_xy(app, (float)app->bossPos.x, (float)app->bossPos.y, (Color){192, 57, 43, 255});

        {
            int bossPx = app->offsetX + app->bossPos.x * app->cellSize;
            int bossPy = app->offsetY + app->bossPos.y * app->cellSize;
            DrawCircle(bossPx + app->cellSize / 2, bossPy + app->cellSize / 2, 6.0f, (Color){255, 220, 120, 255});

            if (app->launcherCooldown > 0.0) {
                int lx = app->offsetX + activeLauncher.x * app->cellSize + app->cellSize / 2;
                int ly = app->offsetY + activeLauncher.y * app->cellSize + app->cellSize / 2;
                int bx = bossPx + app->cellSize / 2;
                int by = bossPy + app->cellSize / 2;
                float beamT = (float)(app->launcherCooldown / 0.35);
                float beamW = 3.0f + 3.0f * clamp01(beamT);
                Color beam = lerp_color((Color){255, 120, 60, 255}, (Color){255, 230, 160, 255}, clamp01(beamT));

                DrawLineEx((Vector2){(float)lx, (float)ly}, (Vector2){(float)bx, (float)by}, beamW, beam);
                DrawCircle(bx, by, 6.0f + 4.0f * clamp01(beamT), beam);
            }
        }
    }

    if (app->gameMode != GAME_MODE_BOSS_FIGHT) {
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 7.5f);
        Color foodA = (Color){255, 82, 82, 255};
        Color foodB = (Color){255, 193, 7, 255};
        Color foodColor = lerp_color(foodA, foodB, pulse);
        draw_cell_xy(app, (float)app->food.x, (float)app->food.y, foodColor);
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        int f;
        for (f = 0; f < MAX_BOSS_AMMO_FRUITS; f++) {
            if (app->bossBattleFruitActive[f]) {
                int bfx = app->offsetX + app->bossBattleFruits[f].x * app->cellSize;
                int bfy = app->offsetY + app->bossBattleFruits[f].y * app->cellSize;
                int csf = app->cellSize;
                float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 8.0f + (float)f);
                Color battleFruitOuter = lerp_color((Color){255, 64, 129, 255}, (Color){255, 179, 0, 255}, pulse);
                DrawRectangleRounded((Rectangle){(float)(bfx + 5), (float)(bfy + 5), (float)(csf - 10), (float)(csf - 10)},
                                     0.30f, 6, battleFruitOuter);
                DrawCircle(bfx + csf / 2, bfy + csf / 2, 3.5f, (Color){250, 250, 250, 255});
            }
        }
    } else if (app->otherFruitActive) {
        int bx = app->offsetX + app->otherFruit.x * app->cellSize;
        int by = app->offsetY + app->otherFruit.y * app->cellSize;
        int cs = app->cellSize;
        float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 6.0f);
        Color otherFruitOuter = lerp_color((Color){138, 43, 226, 255}, (Color){72, 209, 204, 255}, pulse);
        Color otherFruitCore = (Color){250, 250, 250, 255};

        DrawRectangleRounded((Rectangle){(float)(bx + 4), (float)(by + 4), (float)(cs - 8), (float)(cs - 8)},
                             0.30f, 6, otherFruitOuter);
        DrawCircle(bx + cs / 2, by + cs / 2, 4.0f, otherFruitCore);
        DrawLineEx((Vector2){(float)(bx + cs / 2), (float)(by + 5)},
                   (Vector2){(float)(bx + cs / 2), (float)(by + cs - 5)}, 2.0f, otherFruitCore);
        DrawLineEx((Vector2){(float)(bx + 5), (float)(by + cs / 2)},
                   (Vector2){(float)(bx + cs - 5), (float)(by + cs / 2)}, 2.0f, otherFruitCore);
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        int i;
        for (i = 0; i < MAX_BOSS_PROJECTILES; i++) {
            const BossProjectile *p = &app->bossProjectiles[i];
            if (!p->active) {
                continue;
            }
            {
                int px = app->offsetX + (int)(p->x * (float)app->cellSize);
                int py = app->offsetY + (int)(p->y * (float)app->cellSize);
                DrawCircle(px, py, 5.0f, (Color){255, 80, 80, 255});
            }
        }
    }

    if (app->length > 0) {
        float hx = lerp_wrapf((float)app->prevSegments[0].x, (float)app->segments[0].x, t, app->grid.width);
        float hy = lerp_wrapf((float)app->prevSegments[0].y, (float)app->segments[0].y, t, app->grid.height);
        draw_snake_cell_xy(app, hx, hy, headBase, true, pattern, 0);
    }

    {
        int i;
        for (i = 1; i < app->length; i++) {
            float bodyT = (float)i / (float)app->length;
            Color c = lerp_color(headBase, bodyTail, bodyT);
            float bx = lerp_wrapf((float)app->prevSegments[i].x, (float)app->segments[i].x, t, app->grid.width);
            float by = lerp_wrapf((float)app->prevSegments[i].y, (float)app->segments[i].y, t, app->grid.height);
            draw_snake_cell_xy(app, bx, by, c, false, pattern, i);
        }
    }

    if (app->gameMode == GAME_MODE_ZEN && app->enemyLength > 0) {
        Color enemyHead = (Color){231, 76, 60, 255};
        Color enemyBody = (Color){192, 57, 43, 255};

        {
            float ehx = lerp_wrapf((float)app->enemyPrevSegments[0].x, (float)app->enemySegments[0].x, t,
                                   app->grid.width);
            float ehy = lerp_wrapf((float)app->enemyPrevSegments[0].y, (float)app->enemySegments[0].y, t,
                                   app->grid.height);
            draw_snake_cell_xy(app, ehx, ehy, enemyHead, true, 0, 0);
        }

        {
            int i;
            for (i = 1; i < app->enemyLength; i++) {
                float ebx = lerp_wrapf((float)app->enemyPrevSegments[i].x, (float)app->enemySegments[i].x, t,
                                       app->grid.width);
                float eby = lerp_wrapf((float)app->enemyPrevSegments[i].y, (float)app->enemySegments[i].y, t,
                                       app->grid.height);
                draw_snake_cell_xy(app, ebx, eby, enemyBody, false, 0, 0);
            }
        }
    }
}

static void draw_panel(const App *app) {
    int titleSize = 58;
    int titleW = MeasureText("SNAKE", titleSize);
    int titleX = (GetScreenWidth() - titleW) / 2;
    int topY = 10;
    const char *coinsText = TextFormat("Coins: %d", app->bankCoins);
    int coinsW = MeasureText(coinsText, 30);
    int coinsX = GetScreenWidth() - coinsW - 26;
    int coinIconX = coinsX - 26;
    int coinIconY = topY + 36;
    int scoreX = coinsX;

    DrawText("SNAKE", titleX, topY, titleSize, (Color){236, 240, 241, 255});
    DrawText(TextFormat("Score: %d", app->score), scoreX, topY + 72, 24, (Color){236, 240, 241, 255});
    DrawText(TextFormat("Meilleur: %d", app->bestScore), scoreX, topY + 100, 22, (Color){236, 240, 241, 255});

    DrawCircle(coinIconX, coinIconY, 10.0f, (Color){241, 196, 15, 255});
    DrawCircleLines(coinIconX, coinIconY, 10.0f, (Color){180, 130, 25, 255});
    DrawText("C", coinIconX - 5, coinIconY - 8, 16, (Color){110, 80, 12, 255});
    DrawText(coinsText, coinsX, topY + 22, 30, (Color){241, 196, 15, 255});
    DrawText(TextFormat("Time: %s", format_time(app->gameplayTime)), scoreX, topY + 126, 22,
             (Color){100, 200, 255, 255});

    DrawText(TextFormat("P1 Vie: %d", app->lifePotionCount), scoreX - 230, topY + 72, 20,
             (Color){255, 120, 120, 255});
    DrawText(TextFormat("P2 Phase: %d", app->phasePotionCount), scoreX - 230, topY + 98, 20,
             (Color){120, 180, 255, 255});
    DrawText(TextFormat("P3 Bonus: %d", app->thirdPotionCount), scoreX - 230, topY + 124, 20,
             (Color){255, 220, 120, 255});

    if (app->phasePotionTimeLeft > 0.0) {
        DrawText(TextFormat("Phase active: %.1fs", app->phasePotionTimeLeft), scoreX - 230, topY + 150, 20,
                 (Color){120, 220, 255, 255});
    }

    if (app->gameMode == GAME_MODE_ZEN) {
        DrawText(TextFormat("Zen Time: %s", format_time(app->zenTimeRemaining)), scoreX, topY + 154, 22,
                 (Color){100, 200, 255, 255});
        DrawText(TextFormat("You: %d", app->score / 10), scoreX, topY + 182, 22, (Color){120, 220, 120, 255});
        DrawText(TextFormat("Enemy: %d", app->zenEnemyScore / 10), scoreX, topY + 210, 22,
                 (Color){255, 120, 120, 255});
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
        DrawText(TextFormat("Boss HP: %d/%d", app->bossHp, app->bossMaxHp), scoreX, topY + 154, 22,
                 (Color){255, 120, 120, 255});
        draw_status_bar(scoreX, topY + 180, 230, 14, app->bossHp, app->bossMaxHp,
                        (Color){231, 76, 60, 255}, (Color){70, 25, 25, 255});

        DrawText(TextFormat("Player HP: %d/%d", app->playerHp, app->playerMaxHp), scoreX, topY + 202, 22,
                 (Color){120, 220, 120, 255});
        draw_status_bar(scoreX, topY + 228, 230, 14, app->playerHp, app->playerMaxHp,
                        (Color){46, 204, 113, 255}, (Color){24, 62, 36, 255});

        DrawText(TextFormat("Ammo: %d/%d", app->bossAmmo, BOSS_MAX_AMMO), scoreX, topY + 248, 22,
                 (Color){255, 179, 0, 255});
    }
}

static void draw_menu(const App *app) {
    int cx = GetScreenWidth() / 2;
    int y = 170;
    const char *items[6] = {"1 Play", "2 Modes", "3 Customize", "4 Store", "5 Commands", "6 Leave"};
    int i;

    DrawText("SNAKE", cx - 120, y, 72, (Color){236, 240, 241, 255});
    y += 120;

    for (i = 0; i < 6; i++) {
        Color c = (i == app->menuIndex) ? (Color){241, 196, 15, 255} : (Color){189, 195, 199, 255};
        DrawText(items[i], cx - 100, y + i * 54, 40, c);
    }

    DrawText("UP/DOWN + ENTER", cx - 130, y + 320, 22, (Color){149, 165, 166, 255});
}

static void draw_modes_screen(const App *app) {
    int cx = GetScreenWidth() / 2;
    int y = 250;
    int i;

    DrawText("SELECT MODE", cx - 150, 80, 54, (Color){236, 240, 241, 255});

    for (i = 0; i < 2; i++) {
        Color modeColor = (app->selectedGameMode == (GameMode)i)
                              ? (Color){241, 196, 15, 255}
                              : (Color){189, 195, 199, 255};
        DrawText(TextFormat("%d. %s", i + 1, MODE_NAMES[i]), cx - 135, y + i * 56, 40, modeColor);
    }

    DrawText("UP/DOWN or LEFT/RIGHT to choose", cx - 200, y + 190, 24, (Color){189, 195, 199, 255});
    DrawText("ENTER to play, B to menu", cx - 180, y + 224, 24, (Color){189, 195, 199, 255});
}

static void draw_store_screen(const App *app) {
    int cx = GetScreenWidth() / 2;
    int y = 60;
    int cardY = 195;
    int cardW = 210;
    int cardH = 290;
    int gap = 22;
    int totalW = (cardW * 3) + (gap * 2);
    int startX = cx - (totalW / 2);
    int i;
    Color bottleColors[3] = {
        (Color){231, 76, 60, 255},
        (Color){52, 152, 219, 255},
        (Color){241, 196, 15, 255}};
    const char *titles[3] = {
        "1. Potion Vie",
        "2. Potion Phase",
        "3. Potion Bonus"};
    const char *descA[3] = {
        "Continue apres la mort",
        "Traverse les rochers",
        "Effet instantane"};
    const char *descB[3] = {
        "Boss: +moitie HP",
        "12 sec (hors Zen)",
        "+1 fruit / +1 ammo"};
    int prices[3] = {POTION_LIFE_PRICE, POTION_PHASE_PRICE, POTION_THIRD_PRICE};
    int counts[3] = {app->lifePotionCount, app->phasePotionCount, app->thirdPotionCount};

    DrawText("STORE", cx - 95, y, 62, (Color){236, 240, 241, 255});

    DrawRectangleRounded((Rectangle){(float)(cx - 175), (float)(y + 62), 350.0f, 54.0f}, 0.2f, 10,
                         (Color){24, 38, 53, 230});
    DrawText(TextFormat("Coins disponibles : %d", app->bankCoins), cx - 145, y + 76, 30,
             (Color){241, 196, 15, 255});

    for (i = 0; i < 3; i++) {
        int cardX = startX + i * (cardW + gap);

        DrawRectangleRounded((Rectangle){(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.08f, 10,
                             (Color){34, 49, 63, 195});
        DrawRectangleLinesEx((Rectangle){(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 2.0f,
                             (Color){149, 165, 166, 180});

        DrawRectangleRounded((Rectangle){(float)(cardX + 10), (float)(cardY + 10), (float)(cardW - 20), 52.0f},
                             0.15f, 8, (Color){24, 38, 53, 210});
        DrawText(titles[i], cardX + 20, cardY + 26, 26, (Color){236, 240, 241, 255});

        draw_potion_bottle(cardX + 92, cardY + 78, bottleColors[i]);

        {
            int descSize = 19;
            int descAX = cardX + (cardW - MeasureText(descA[i], descSize)) / 2;
            int descBX = cardX + (cardW - MeasureText(descB[i], descSize)) / 2;
            DrawText(descA[i], descAX, cardY + 164, descSize, (Color){189, 195, 199, 255});
            DrawText(descB[i], descBX, cardY + 188, descSize, (Color){189, 195, 199, 255});
        }

        DrawRectangleRounded((Rectangle){(float)(cardX + 12), (float)(cardY + 226), (float)(cardW - 24), 50.0f},
                             0.15f, 8, (Color){22, 34, 46, 220});
        DrawText(TextFormat("Prix: %d", prices[i]), cardX + 22, cardY + 240, 24, (Color){241, 196, 15, 255});
        DrawText(TextFormat("Stock: %d", counts[i]), cardX + cardW - 100, cardY + 242, 22,
                 (Color){236, 240, 241, 255});

        if (app->potionFlashTime[i] > 0.0f) {
            float t = app->potionFlashTime[i] / 0.55f;
            int alpha = 55 + (int)(160.0f * t);
            if (alpha > 255) {
                alpha = 255;
            }
            DrawRectangleRounded((Rectangle){(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 0.08f, 10,
                                 (Color){46, 204, 113, (unsigned char)alpha});
            DrawRectangleLinesEx((Rectangle){(float)cardX, (float)cardY, (float)cardW, (float)cardH}, 4.0f,
                                 (Color){120, 255, 170, 255});
            DrawText("ACHETE !", cardX + 58, cardY + 12, 24, (Color){245, 255, 245, 255});
        }
    }

    DrawRectangleRounded((Rectangle){(float)(cx - 300), (float)(cardY + cardH + 16), 600.0f, 96.0f}, 0.12f, 10,
                         (Color){24, 38, 53, 200});
    DrawText("Acheter: touches 1 / 2 / 3", cx - 155, cardY + cardH + 32, 26, (Color){189, 195, 199, 255});
    DrawText("En jeu: 1=Vie, 2=Phase, 3=Bonus", cx - 180, cardY + cardH + 62, 22,
             (Color){149, 165, 166, 255});
    DrawText("B ou ESC pour revenir", cx - 120, cardY + cardH + 88, 22, (Color){149, 165, 166, 255});

    if (app->potionNoticeNoCoins) {
        DrawText("Pas assez de coins", cx - 105, cardY + cardH + 116, 26, (Color){231, 76, 60, 255});
    }
}

static void draw_commands_screen(const App *app) {
    int cx = GetScreenWidth() / 2;
    int y = 150;

    DrawText("COMMANDS", cx - 165, y, 58, (Color){236, 240, 241, 255});
    y += 120;

    DrawText("1) Fleches/WASD : deplacer", cx - 210, y, 30, (Color){189, 195, 199, 255});
    y += 52;
    DrawText("2) Espace : pause / reprise", cx - 210, y, 30, (Color){189, 195, 199, 255});
    y += 52;
    DrawText("3) M : retour menu", cx - 210, y, 30, (Color){189, 195, 199, 255});
    y += 52;
    DrawText("4) Q/E : changer vitesse", cx - 210, y, 30, (Color){189, 195, 199, 255});
    y += 58;
    DrawText(TextFormat("Vitesse actuelle: %.0f%%", (0.31 - app->stepInterval) / 0.26 * 100.0), cx - 210, y, 28,
             (Color){241, 196, 15, 255});

    DrawText("ENTER / ESC pour revenir", cx - 170, y + 110, 24, (Color){149, 165, 166, 255});
}

static void draw_customize(const App *app) {
    int cx = GetScreenWidth() / 2;
    int titleY = 56;
    int colorsY = 190;
    int skinsY = 360;
    int i;
    const char *coinsText = TextFormat("Coins: %d", app->bankCoins);
    int coinsW = MeasureText(coinsText, 30);
    int coinsX = GetScreenWidth() - coinsW - 26;
    int coinIconX = coinsX - 26;
    int coinIconY = titleY + 20;

    DrawText("CUSTOMIZE", cx - 170, titleY, 56, (Color){236, 240, 241, 255});
    DrawCircle(coinIconX, coinIconY, 10.0f, (Color){241, 196, 15, 255});
    DrawCircleLines(coinIconX, coinIconY, 10.0f, (Color){180, 130, 25, 255});
    DrawText("C", coinIconX - 5, coinIconY - 8, 16, (Color){110, 80, 12, 255});
    DrawText(coinsText, coinsX, titleY + 6, 30, (Color){241, 196, 15, 255});

    DrawRectangleRounded((Rectangle){(float)(cx - 290), (float)(colorsY - 54), 580.0f, 126.0f}, 0.08f, 10,
                         (Color){34, 49, 63, 175});
    DrawText("Colors", cx - 56, colorsY - 42, 30, (Color){236, 240, 241, 255});

    for (i = 0; i < COLOR_COUNT; i++) {
        int x = cx - 210 + i * 65;
        Color swatch = SNAKE_PALETTE[i];
        if (!app->ownedColors[i]) {
            swatch = lerp_color(swatch, (Color){20, 20, 20, 255}, 0.6f);
        }

        DrawRectangle(x, colorsY, 44, 44, swatch);

        if (!app->ownedColors[i]) {
            int lockFontSize = 10;
            int lockTextW = MeasureText("LOCK", lockFontSize);
            DrawRectangle(x, colorsY, 44, 44, (Color){0, 0, 0, 85});
            DrawText("LOCK", x + (44 - lockTextW) / 2, colorsY + (44 - lockFontSize) / 2, lockFontSize,
                     (Color){230, 230, 230, 255});
        }

        if (!app->customizeSelectingPattern && i == app->selectedColorIndex) {
            DrawRectangleLinesEx((Rectangle){(float)x - 3, (float)colorsY - 3, 50.0f, 50.0f}, 3.0f,
                                 (Color){241, 196, 15, 255});
        }
        if (i == app->colorIndex) {
            DrawRectangleLinesEx((Rectangle){(float)x - 1, (float)colorsY - 1, 46.0f, 46.0f}, 2.0f,
                                 (Color){236, 240, 241, 255});
        }
    }

    DrawRectangleRounded((Rectangle){(float)(cx - 260), (float)(skinsY - 60), 520.0f, 168.0f}, 0.08f, 10,
                         (Color){34, 49, 63, 175});
    DrawText("Skins", cx - 36, skinsY - 48, 30, (Color){236, 240, 241, 255});

    {
        for (i = 0; i < PATTERN_COUNT; i++) {
            int x = cx - 135 + i * 96;
            Color tileColor = SNAKE_PALETTE[app->selectedColorIndex];
            DrawRectangle(x, skinsY, 52, 52, tileColor);
            draw_pattern_overlay(x, skinsY, 52, i, tileColor, true);
            if (app->patternIndex == i) {
                DrawRectangleLinesEx((Rectangle){(float)x - 1, (float)skinsY - 1, 54.0f, 54.0f}, 2.0f,
                                     (Color){236, 240, 241, 255});
            }
            if (app->customizeSelectingPattern && app->selectedPatternIndex == i) {
                DrawRectangleLinesEx((Rectangle){(float)x - 3, (float)skinsY - 3, 58.0f, 58.0f}, 3.0f,
                                     (Color){241, 196, 15, 255});
            }
            DrawText(PATTERN_NAMES[i], x - 6, skinsY + 62, 18, (Color){189, 195, 199, 255});
        }
    }

    DrawText(TextFormat("ENTER to buy/use (%d coins)", COLOR_PRICE), cx - 195, 560, 24,
             (Color){189, 195, 199, 255});

    if (app->customizeNotEnoughCoins) {
        DrawText(TextFormat("Pas assez de coins (%d requis)", COLOR_PRICE), cx - 190, 596, 24,
                 (Color){231, 76, 60, 255});
    }
}

void render_frame(const App *app) {
    BeginDrawing();
    draw_gradient_background(app);

    if (app->screen == APP_SCREEN_MENU) {
        draw_menu(app);
        EndDrawing();
        return;
    }

    if (app->screen == APP_SCREEN_CUSTOMIZE) {
        draw_customize(app);
        EndDrawing();
        return;
    }

    if (app->screen == APP_SCREEN_MODES) {
        draw_modes_screen(app);
        EndDrawing();
        return;
    }

    if (app->screen == APP_SCREEN_STORE) {
        draw_store_screen(app);
        EndDrawing();
        return;
    }

    if (app->screen == APP_SCREEN_COMMANDS) {
        draw_commands_screen(app);
        EndDrawing();
        return;
    }

    draw_board(app);
    draw_panel(app);

    if (app->waitingStart) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 10, 10, 90});
        DrawText("READY?", app->offsetX + 300, app->offsetY + 210, 64, (Color){255, 255, 255, 255});
        DrawText("Appuie sur ESPACE pour commencer", app->offsetX + 130, app->offsetY + 300, 34,
                 (Color){255, 255, 255, 255});
        DrawText("M pour retourner au menu", app->offsetX + 245, app->offsetY + 350, 28,
                 (Color){189, 195, 199, 255});
        EndDrawing();
        return;
    }

    if (app->gameMode == GAME_MODE_BOSS_FIGHT && app->bossDefeated) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 10, 10, 90});
        DrawText("BOSS DEFEATED", app->offsetX + 165, app->offsetY + 210, 64, (Color){255, 255, 255, 255});
        DrawText("R pour rejouer", app->offsetX + 280, app->offsetY + 320, 28, (Color){255, 255, 255, 255});
        DrawText("M pour menu", app->offsetX + 285, app->offsetY + 360, 28, (Color){255, 255, 255, 255});
        EndDrawing();
        return;
    }

    if (app->gameMode == GAME_MODE_ZEN && app->zenMatchOver) {
        const char *result = "MATCH NUL";

        if (!app->alive) {
            result = "TU AS PERDU";
        } else if (!app->enemyAlive) {
            result = "TU AS GAGNE";
        } else if (app->score > app->zenEnemyScore) {
            result = "TU AS GAGNE";
        } else if (app->score < app->zenEnemyScore) {
            result = "TU AS PERDU";
        }

        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 10, 10, 90});
        DrawText("ZEN MODE FINISHED", app->offsetX + 120, app->offsetY + 190, 60, (Color){255, 255, 255, 255});
        DrawText(result, app->offsetX + 285, app->offsetY + 275, 44, (Color){241, 196, 15, 255});
        DrawText(TextFormat("You: %d  Enemy: %d", app->score / 10, app->zenEnemyScore / 10),
                 app->offsetX + 250, app->offsetY + 325, 30, (Color){236, 240, 241, 255});
        DrawText("R pour rejouer", app->offsetX + 280, app->offsetY + 370, 28, (Color){255, 255, 255, 255});
        DrawText("M pour menu", app->offsetX + 285, app->offsetY + 405, 28, (Color){255, 255, 255, 255});
        EndDrawing();
        return;
    }

    if (!app->alive) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 10, 10, 90});
        DrawText("GAME OVER", app->offsetX + 220, app->offsetY + 210, 64, (Color){255, 255, 255, 255});
        DrawText(TextFormat("Time: %s", format_time(app->gameplayTime)), app->offsetX + 260, app->offsetY + 300, 28, (Color){100, 200, 255, 255});
        if (app->gameMode != GAME_MODE_ZEN && app->lifePotionCount > 0) {
            DrawText("Press 1 pour utiliser Potion Vie", app->offsetX + 180, app->offsetY + 335, 26,
                     (Color){255, 160, 160, 255});
        }
        DrawText("R pour rejouer", app->offsetX + 280, app->offsetY + 370, 28, (Color){255, 255, 255, 255});
        DrawText("M pour menu", app->offsetX + 285, app->offsetY + 405, 28, (Color){255, 255, 255, 255});
    }

    EndDrawing();
}
