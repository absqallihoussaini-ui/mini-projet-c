#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <stdbool.h>

#include "grid.h"

typedef enum {
    DIR_UP = 0,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT
} Direction;

bool dir_is_opposite(Direction a, Direction b);
CellPos dir_next_cell(CellPos current, Direction dir);

#endif
