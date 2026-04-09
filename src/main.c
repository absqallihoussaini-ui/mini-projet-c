#include <raylib.h>

#include "app.h"

int main(void) {
    App app;

    if (!app_init(&app)) {
        return 1;
    }

    while (!WindowShouldClose() && !app.exitRequested) {
        app_update(&app);
        app_draw(&app);
    }

    app_shutdown(&app);
    return 0;
}
