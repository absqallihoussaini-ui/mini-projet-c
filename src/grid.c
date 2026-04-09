#include "grid.h"

#include <stddef.h>

bool grid_init(Grid *grid, int width, int height) {
    if (grid == NULL || width < 8 || height < 8) {
        return false;
    }

    grid->width = width;
    grid->height = height;
    return true;
}

void grid_free(Grid *grid) {
    if (grid == NULL) {
        return;
    }

    grid->width = 0;
    grid->height = 0;
}

bool grid_in_bounds(const Grid *grid, int x, int y) {
    return grid != NULL && x >= 0 && y >= 0 && x < grid->width && y < grid->height;
}

bool grid_cell_equals(CellPos a, CellPos b) {
    return a.x == b.x && a.y == b.y;
}

int grid_cell_to_index(const Grid *grid, CellPos p) {
    if (grid == NULL) {
        return -1;
    }

    return p.y * grid->width + p.x;
}
