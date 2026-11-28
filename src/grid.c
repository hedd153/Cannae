// grid.c — the battle grid: terrain table and coordinate conversions.
#include "grid.h"
#include <stdio.h>
#include <math.h>

// The terrain of every cell: terrain[row][column].
static Terrain terrain[GRID_ROWS][GRID_COLS];

// Turn one character of terrain.txt into a terrain type.
static Terrain TerrainFromChar(char ch)
{
    switch (ch) {
        case '~': return TERRAIN_RIVER;
        case 'C': return TERRAIN_CAMP;
        case '^': return TERRAIN_MOUNTAIN;
        case 'T': return TERRAIN_TOWN;
        case '#': return TERRAIN_OUT;
        default:  return TERRAIN_OPEN;   // '.' and anything unknown
    }
}

bool LoadTerrain(const char *path)
{
    // Start with open ground everywhere, so a short or missing file still works.
    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++)
            terrain[j][i] = TERRAIN_OPEN;

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        printf("Cannot open %s: the whole map is open ground.\n", path);
        return false;
    }

    // One line per row, one character per cell.
    char line[256];
    int j = 0;
    while (j < GRID_ROWS && fgets(line, sizeof line, file) != NULL) {
        for (int i = 0; i < GRID_COLS; i++) {
            char ch = line[i];
            if (ch == '\n' || ch == '\r' || ch == '\0')
                break;   // line is shorter than the grid: the rest stays open
            terrain[j][i] = TerrainFromChar(ch);
        }
        j++;
    }

    fclose(file);
    return true;
}

bool IsInsideGrid(Cell c)
{
    return c.i >= 0 && c.i < GRID_COLS && c.j >= 0 && c.j < GRID_ROWS;
}

Terrain GetTerrain(Cell c)
{
    if (!IsInsideGrid(c))
        return TERRAIN_OUT;
    return terrain[c.j][c.i];
}

bool IsPassable(Cell c)
{
    Terrain t = GetTerrain(c);
    return t == TERRAIN_OPEN || t == TERRAIN_CAMP;
}

const char *TerrainName(Terrain t)
{
    switch (t) {
        case TERRAIN_OPEN:     return "open ground";
        case TERRAIN_RIVER:    return "river";
        case TERRAIN_CAMP:     return "camp";
        case TERRAIN_MOUNTAIN: return "mountain";
        case TERRAIN_TOWN:     return "town of Cannae";
        default:               return "out of bounds";
    }
}

Cell WorldToCell(Vector2 world)
{
    // floor() and not a plain (int) cast, so that negative x/y give negative cells.
    Cell c;
    c.i = (int)floorf(world.x / CELL_SIZE);
    c.j = (int)floorf(world.y / CELL_SIZE);
    return c;
}

Vector2 CellCenter(Cell c)
{
    Vector2 v;
    v.x = c.i * CELL_SIZE + CELL_SIZE / 2.0f;
    v.y = c.j * CELL_SIZE + CELL_SIZE / 2.0f;
    return v;
}

// See-through colour for each terrain type in the debug overlay.
static Color OverlayColor(Terrain t)
{
    switch (t) {
        case TERRAIN_RIVER: return Fade(BLUE, 0.45f);
        case TERRAIN_CAMP:  return Fade(BROWN, 0.45f);
        case TERRAIN_MOUNTAIN: return Fade(DARKBROWN, 0.5f);
        case TERRAIN_TOWN:  return Fade(PURPLE, 0.4f);
        case TERRAIN_OUT:   return Fade(DARKGRAY, 0.6f);
        default:            return BLANK;   // open ground: no tint
    }
}

void DrawDebugOverlay(void)
{
    // 1. Terrain tint on each cell.
    for (int j = 0; j < GRID_ROWS; j++) {
        for (int i = 0; i < GRID_COLS; i++) {
            Color color = OverlayColor(terrain[j][i]);
            if (color.a > 0)
                DrawRectangle(i * CELL_SIZE, j * CELL_SIZE, CELL_SIZE, CELL_SIZE, color);
        }
    }

    // 2. Grid lines.
    Color lineColor = Fade(BLACK, 0.3f);
    int width = GRID_COLS * CELL_SIZE;
    int height = GRID_ROWS * CELL_SIZE;
    for (int i = 0; i <= GRID_COLS; i++)
        DrawLine(i * CELL_SIZE, 0, i * CELL_SIZE, height, lineColor);
    for (int j = 0; j <= GRID_ROWS; j++)
        DrawLine(0, j * CELL_SIZE, width, j * CELL_SIZE, lineColor);
}
