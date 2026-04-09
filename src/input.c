#include "input.h"

#include <stddef.h>
#include <stdio.h>

#include <raylib.h>

static void play_purchase_sfx(void) {
    fputc('\a', stdout);
    fflush(stdout);
}

static void handle_menu(App *app) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        app->menuIndex = (app->menuIndex + 5) % 6;
    }

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        app->menuIndex = (app->menuIndex + 1) % 6;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (app->menuIndex == 0) {
            app->gameMode = GAME_MODE_NORMAL;
            app_reset(app);
            app->paused = true;
            app->waitingStart = true;
            app->screen = APP_SCREEN_PLAY;
        } else if (app->menuIndex == 1) {
            app->selectedGameMode = app->gameMode;
            app->screen = APP_SCREEN_MODES;
        } else if (app->menuIndex == 2) {
            app->selectedColorIndex = app->colorIndex;
            app->selectedPatternIndex = app->patternIndex;
            app->customizeSelectingPattern = false;
            app->customizeNotEnoughCoins = false;
            app->screen = APP_SCREEN_CUSTOMIZE;
        } else if (app->menuIndex == 3) {
            app->screen = APP_SCREEN_STORE;
        } else if (app->menuIndex == 4) {
            app->screen = APP_SCREEN_COMMANDS;
        } else {
            app->exitRequested = true;
        }
    }
}

static void handle_modes(App *app) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        app->selectedGameMode = (GameMode)(((int)app->selectedGameMode + 1) % 2);
    }

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        app->selectedGameMode = (GameMode)(((int)app->selectedGameMode + 1) % 2);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        app->gameMode = app->selectedGameMode;
        app_reset(app);
        app->paused = false;
        app->waitingStart = false;
        app->screen = APP_SCREEN_PLAY;
    }

    if (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_ESCAPE)) {
        app->screen = APP_SCREEN_MENU;
    }
}

static void handle_store(App *app) {
    {
        float dt = GetFrameTime();
        int i;
        for (i = 0; i < 3; i++) {
            if (app->potionFlashTime[i] > 0.0f) {
                app->potionFlashTime[i] -= dt;
                if (app->potionFlashTime[i] < 0.0f) {
                    app->potionFlashTime[i] = 0.0f;
                }
            }
        }
    }

    if (IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) {
        if (app->bankCoins >= POTION_LIFE_PRICE) {
            app->bankCoins -= POTION_LIFE_PRICE;
            app->lifePotionCount++;
            app->potionNoticeNoCoins = false;
            app->potionFlashTime[0] = 0.55f;
            play_purchase_sfx();
        } else {
            app->potionNoticeNoCoins = true;
        }
    }

    if (IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) {
        if (app->bankCoins >= POTION_PHASE_PRICE) {
            app->bankCoins -= POTION_PHASE_PRICE;
            app->phasePotionCount++;
            app->potionNoticeNoCoins = false;
            app->potionFlashTime[1] = 0.55f;
            play_purchase_sfx();
        } else {
            app->potionNoticeNoCoins = true;
        }
    }

    if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) {
        if (app->bankCoins >= POTION_THIRD_PRICE) {
            app->bankCoins -= POTION_THIRD_PRICE;
            app->thirdPotionCount++;
            app->potionNoticeNoCoins = false;
            app->potionFlashTime[2] = 0.55f;
            play_purchase_sfx();
        } else {
            app->potionNoticeNoCoins = true;
        }
    }

    if (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE)) {
        app->potionNoticeNoCoins = false;
        app->screen = APP_SCREEN_MENU;
    }
}

static void handle_commands(App *app) {
    if (IsKeyPressed(KEY_Q)) {
        app->stepInterval += 0.01;
        if (app->stepInterval > 0.3) {
            app->stepInterval = 0.3;
        }
    }

    if (IsKeyPressed(KEY_E)) {
        app->stepInterval -= 0.01;
        if (app->stepInterval < 0.05) {
            app->stepInterval = 0.05;
        }
    }

    if (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ESCAPE)) {
        app->screen = APP_SCREEN_MENU;
    }
}

static void handle_customize(App *app) {
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        app->customizeSelectingPattern = !app->customizeSelectingPattern;
        app->customizeNotEnoughCoins = false;
    }

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        if (app->customizeSelectingPattern) {
            app->selectedPatternIndex = (app->selectedPatternIndex + (PATTERN_COUNT - 1)) % PATTERN_COUNT;
        } else {
            app->selectedColorIndex = (app->selectedColorIndex + (COLOR_COUNT - 1)) % COLOR_COUNT;
        }
        app->customizeNotEnoughCoins = false;
    }

    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        if (app->customizeSelectingPattern) {
            app->selectedPatternIndex = (app->selectedPatternIndex + 1) % PATTERN_COUNT;
        } else {
            app->selectedColorIndex = (app->selectedColorIndex + 1) % COLOR_COUNT;
        }
        app->customizeNotEnoughCoins = false;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        if (app->selectedColorIndex == app->colorIndex) {
            app->customizeNotEnoughCoins = false;
            app->patternIndex = app->selectedPatternIndex;
            app->screen = APP_SCREEN_MENU;
        } else if (app->ownedColors[app->selectedColorIndex]) {
            app->colorIndex = app->selectedColorIndex;
            app->patternIndex = app->selectedPatternIndex;
            app->customizeNotEnoughCoins = false;
            app->screen = APP_SCREEN_MENU;
        } else if (app->bankCoins >= COLOR_PRICE) {
            app->bankCoins -= COLOR_PRICE;
            app->ownedColors[app->selectedColorIndex] = true;
            app->colorIndex = app->selectedColorIndex;
            app->patternIndex = app->selectedPatternIndex;
            app->customizeNotEnoughCoins = false;
            app->screen = APP_SCREEN_MENU;
        } else {
            app->customizeNotEnoughCoins = true;
        }
    }

    if (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_ESCAPE)) {
        app->customizeNotEnoughCoins = false;
        app->screen = APP_SCREEN_MENU;
    }
}

static void handle_play(App *app) {
    if (!app->alive) {
        if ((IsKeyPressed(KEY_ONE) || IsKeyPressed(KEY_KP_1)) && app->lifePotionCount > 0 &&
            app->gameMode != GAME_MODE_ZEN) {
            app->lifePotionCount--;
            app->alive = true;
            app->paused = false;

            if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
                int halfHp = app->playerMaxHp / 2;
                if (halfHp < 1) {
                    halfHp = 1;
                }
                app->playerHp = halfHp;
            }
        }

        if (IsKeyPressed(KEY_R)) {
            app_reset(app);
            return;
        }

        if (IsKeyPressed(KEY_M)) {
            app->screen = APP_SCREEN_MENU;
            app->paused = true;
        }
        return;
    }

    if (app->waitingStart) {
        if (IsKeyPressed(KEY_SPACE)) {
            app->waitingStart = false;
            app->paused = false;
        } else if (IsKeyPressed(KEY_M)) {
            app->screen = APP_SCREEN_MENU;
            app->paused = true;
        }
        return;
    }

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        app_set_direction(app, DIR_UP);
    }
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        app_set_direction(app, DIR_DOWN);
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        app_set_direction(app, DIR_LEFT);
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        app_set_direction(app, DIR_RIGHT);
    }

    if (IsKeyPressed(KEY_SPACE)) {
        app_toggle_pause(app);
    }

    if (IsKeyPressed(KEY_R)) {
        app_reset(app);
    }

    if ((IsKeyPressed(KEY_TWO) || IsKeyPressed(KEY_KP_2)) && app->phasePotionCount > 0 &&
        app->gameMode != GAME_MODE_ZEN && app->phasePotionTimeLeft <= 0.0) {
        app->phasePotionCount--;
        app->phasePotionTimeLeft = 12.0;
    }

    if ((IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) && app->thirdPotionCount > 0) {
        app->thirdPotionCount--;
        if (app->gameMode == GAME_MODE_BOSS_FIGHT) {
            if (app->bossAmmo < BOSS_MAX_AMMO) {
                app->bossAmmo += 1;
            }
        } else {
            app->score += 10;
            if (app->score > app->bestScore) {
                app->bestScore = app->score;
            }
        }
    }

    if (IsKeyPressed(KEY_M)) {
        app->screen = APP_SCREEN_MENU;
        app->paused = true;
    }

}

void input_handle(App *app) {
    if (app == NULL) {
        return;
    }

    if (app->screen == APP_SCREEN_MENU) {
        handle_menu(app);
        return;
    }

    if (app->screen == APP_SCREEN_CUSTOMIZE) {
        handle_customize(app);
        return;
    }

    if (app->screen == APP_SCREEN_MODES) {
        handle_modes(app);
        return;
    }

    if (app->screen == APP_SCREEN_STORE) {
        handle_store(app);
        return;
    }

    if (app->screen == APP_SCREEN_COMMANDS) {
        handle_commands(app);
        return;
    }

    handle_play(app);
}
