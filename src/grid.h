// grid.h — the battle grid: cell size, terrain table, cell <-> map coordinates.
#ifndef GRID_H
#define GRID_H

#include "raylib.h"
#include <stdbool.h>

#define CELL_SIZE 32     // s: one cell is 32x32 px on the map image
#define GRID_COLS 48     // 1536 px / 32
#define GRID_ROWS 32     // 1024 px / 32

// What a cell contains. In assets/terrain.txt each cell is one character:
//   '.' open ground   '~' river   'C' camp   '^' mountain   'T' town   '#' out of bounds
typedef enum {
    TERRAIN_OPEN,
    TERRAIN_RIVER,
    TERRAIN_CAMP,
    TERRAIN_MOUNTAIN,
    TERRAIN_TOWN,
    TERRAIN_OUT,         // out of bounds
    TERRAIN_COUNT        // number of terrain types (not a real terrain)
} Terrain;

// A cell position on the grid: column i, row j.
typedef struct {
    int i;
    int j;
} Cell;

// Read the terrain table from a text file. Returns false if the file can't be read
// (the grid is then all open ground).
bool LoadTerrain(const char *path);

// Terrain of a cell. Cells outside the grid count as out of bounds.
Terrain GetTerrain(Cell c);

// Can a unit stand on this cell? (river, mountain, town and out of bounds: no)
bool IsPassable(Cell c);

// Short name of a terrain type, e.g. "river".
const char *TerrainName(Terrain t);

// Is this cell inside the grid?
bool IsInsideGrid(Cell c);

// Map (world) coordinates -> cell:  i = floor(x / s), j = floor(y / s)
Cell WorldToCell(Vector2 world);

// Cell -> map coordinates of its centre.
Vector2 CellCenter(Cell c);

// Debug overlay: terrain colours + grid lines, drawn in map coordinates
// (call it between BeginMode2D and EndMode2D).
void DrawDebugOverlay(void);

#endif
