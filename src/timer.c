#include "timer.h"

#include <raylib.h>

double timer_now_ms(void) {
    return GetTime() * 1000.0;
}
