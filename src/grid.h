#ifndef GRID_H
#define GRID_H

#include <stdbool.h>

typedef struct {
    int x;
    int y;
} CellPos;

typedef struct {
    int width;
    int height;
} Grid;

bool grid_init(Grid *grid, int width, int height);
void grid_free(Grid *grid);

bool grid_in_bounds(const Grid *grid, int x, int y);
bool grid_cell_equals(CellPos a, CellPos b);
int grid_cell_to_index(const Grid *grid, CellPos p);

#endif
