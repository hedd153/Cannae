// draw.c — everything drawn on screen: units, highlights, menus and the HUD.
#include "draw.h"
#include <stdio.h>
#include <math.h>

#define CARTHAGE_COLOR BLUE
#define ROME_COLOR     RED
#define CARTHAGE_TEXT  (Color){ 130, 190, 255, 255 }
#define ROME_TEXT      (Color){ 255, 130, 130, 255 }

#define UNIT_SIZE 11.0f   // half the size of a unit's shape, in map pixels

// Colour of a Carthaginian unit whose group has acted this turn: it pulses
// between light blue and dark blue, so it never looks like a dead (black) unit.
static Color DoneColor(void)
{
    float t = 0.5f + 0.5f * sinf((float)GetTime() * 4.0f);   // goes 0 -> 1 -> 0, about 0.6 times a second
    return ColorLerp(SKYBLUE, DARKBLUE, t);
}

// Format a number of men with a thousands separator: 48210 -> "48,210".
// Uses a few rotating buffers so it can be called several times in one printf.
static const char *Men(int n)
{
    static char buffers[4][16];
    static int next = 0;
    char *b = buffers[next];
    next = (next + 1) % 4;

    if (n >= 1000)
        snprintf(b, 16, "%d,%03d", n / 1000, n % 1000);
    else
        snprintf(b, 16, "%d", n);
    return b;
}

// A button-like panel: dark box with a border.
static void DrawPanel(Rectangle r, bool highlighted)
{
    DrawRectangleRec(r, highlighted ? Fade(DARKBLUE, 0.9f) : Fade(BLACK, 0.75f));
    DrawRectangleLinesEx(r, 2, highlighted ? GOLD : Fade(WHITE, 0.4f));
}

static void DrawTextCentered(const char *text, int centerX, int y, int size, Color color)
{
    DrawText(text, centerX - MeasureText(text, size) / 2, y, size, color);
}

// The shape of a class: infantry = circle, cavalry = square, archers = triangle.
static void DrawClassShape(Vector2 p, UnitClass c, float size, Color fill, Color outline)
{
    if (c == CLASS_INFANTRY) {
        DrawCircleV(p, size, fill);
        DrawCircleLines((int)p.x, (int)p.y, size, outline);
    } else if (c == CLASS_CAVALRY) {
        Rectangle r = { p.x - size, p.y - size, 2 * size, 2 * size };
        DrawRectangleRec(r, fill);
        DrawRectangleLinesEx(r, 1, outline);
    } else {
        // Vertices in counter-clockwise order (top, bottom-left, bottom-right).
        Vector2 top   = { p.x, p.y - size * 1.1f };
        Vector2 left  = { p.x - size, p.y + size * 0.8f };
        Vector2 right = { p.x + size, p.y + size * 0.8f };
        DrawTriangle(top, left, right, fill);
        DrawTriangleLines(top, left, right, outline);
    }
}

// ================================================================ map space

void DrawUnits(int selectedGroup, const bool groupDone[])
{
    // Dead units first (black), so the living are drawn on top of them.
    for (int k = 0; k < unitCount; k++) {
        const Unit *u = &units[k];
        if (u->visible && !IsAlive(u))
            DrawClassShape(u->pos, u->unitClass, UNIT_SIZE, BLACK, DARKGRAY);
    }

    for (int k = 0; k < unitCount; k++) {
        const Unit *u = &units[k];
        if (!u->visible || !IsAlive(u))
            continue;

        Color color = (u->side == SIDE_CARTHAGE) ? CARTHAGE_COLOR : ROME_COLOR;
        if (groupDone != NULL && u->side == SIDE_CARTHAGE && groupDone[u->group])
            color = DoneColor();   // this group has acted

        if ((int)u->group == selectedGroup)
            DrawRing(u->pos, UNIT_SIZE + 3, UNIT_SIZE + 6, 0, 360, 32, YELLOW);

        DrawClassShape(u->pos, u->unitClass, UNIT_SIZE, color, Fade(BLACK, 0.7f));

        // Strength bar under the unit once it has lost men.
        if (u->men < u->startMen) {
            float width = 22.0f;
            float left = (float)u->men / u->startMen;
            Color barColor = (left > 0.5f) ? LIME : (left > 0.25f) ? YELLOW : ORANGE;
            Vector2 at = { u->pos.x - width / 2, u->pos.y + UNIT_SIZE + 3 };
            DrawRectangleV(at, (Vector2){ width, 3 }, Fade(BLACK, 0.6f));
            DrawRectangleV(at, (Vector2){ width * left, 3 }, barColor);
        }
    }
}

void DrawMovePreview(GroupId g, Cell destination)
{
    // Where each unit would like to go: its cell shifted like the group's centre.
    Cell centre = GroupCentre(g);
    int di = destination.i - centre.i;
    int dj = destination.j - centre.j;

    for (int k = 0; k < unitCount; k++) {
        if (units[k].group != g || !IsAlive(&units[k]))
            continue;
        Cell c = { units[k].cell.i + di, units[k].cell.j + dj };
        if (IsInsideGrid(c))
            DrawClassShape(CellCenter(c), units[k].unitClass, UNIT_SIZE * 0.8f,
                           Fade(SKYBLUE, 0.45f), Fade(WHITE, 0.6f));
    }
}

void DrawGroupRange(bool range[GRID_ROWS][GRID_COLS])
{
    Color fill = Fade(SKYBLUE, 0.18f);
    Color edge = Fade(SKYBLUE, 0.9f);

    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++) {
            if (!range[j][i])
                continue;
            int x = i * CELL_SIZE, y = j * CELL_SIZE;
            DrawRectangle(x, y, CELL_SIZE, CELL_SIZE, fill);

            // Border: draw each side of the cell that touches a cell out of range.
            bool up    = j > 0             && range[j - 1][i];
            bool down  = j < GRID_ROWS - 1 && range[j + 1][i];
            bool left  = i > 0             && range[j][i - 1];
            bool right = i < GRID_COLS - 1 && range[j][i + 1];
            if (!up)    DrawLineEx((Vector2){ x, y }, (Vector2){ x + CELL_SIZE, y }, 2, edge);
            if (!down)  DrawLineEx((Vector2){ x, y + CELL_SIZE }, (Vector2){ x + CELL_SIZE, y + CELL_SIZE }, 2, edge);
            if (!left)  DrawLineEx((Vector2){ x, y }, (Vector2){ x, y + CELL_SIZE }, 2, edge);
            if (!right) DrawLineEx((Vector2){ x + CELL_SIZE, y }, (Vector2){ x + CELL_SIZE, y + CELL_SIZE }, 2, edge);
        }
}

void DrawChargeTarget(int enemy)
{
    DrawRing(units[enemy].pos, UNIT_SIZE + 4, UNIT_SIZE + 8, 0, 360, 32, ORANGE);
}

void DrawArrows(void)
{
    for (int a = 0; a < arrowCount; a++) {
        Vector2 from = arrows[a].from;
        Vector2 to = arrows[a].to;
        float dx = to.x - from.x;
        float dy = to.y - from.y;
        float t = arrows[a].age / ARROW_FLIGHT;   // 0 -> 1 along the flight

        // Position on a small arc: straight line, lifted by a parabola in the middle.
        float lift = 0.3f * sqrtf(dx * dx + dy * dy);
        Vector2 tip  = { from.x + dx * t, from.y + dy * t - lift * 4 * t * (1 - t) };
        float t0 = (t > 0.05f) ? t - 0.05f : 0.0f;
        Vector2 back = { from.x + dx * t0, from.y + dy * t0 - lift * 4 * t0 * (1 - t0) };

        // Direction of flight, to draw the shaft and the head.
        float ux = tip.x - back.x, uy = tip.y - back.y;
        float len = sqrtf(ux * ux + uy * uy);
        if (len < 0.001f) { ux = dx; uy = dy; len = sqrtf(dx * dx + dy * dy); }
        if (len < 0.001f) continue;
        ux /= len;
        uy /= len;

        Color c = (Color){ 60, 40, 20, 255 };
        Vector2 tail  = { tip.x - ux * 20, tip.y - uy * 20 };
        Vector2 headL = { tip.x - ux * 8 - uy * 5, tip.y - uy * 8 + ux * 5 };
        Vector2 headR = { tip.x - ux * 8 + uy * 5, tip.y - uy * 8 - ux * 5 };
        DrawLineEx(tail, tip, 2.5f, c);
        DrawLineEx(tip, headL, 2.5f, c);
        DrawLineEx(tip, headR, 2.5f, c);
    }
}

void DrawPopups(void)
{
    for (int p = 0; p < popupCount; p++) {
        if (popups[p].age < 0)
            continue;                           // its arrow hasn't landed yet
        float t = popups[p].age / POPUP_LIFE;   // 0 -> 1
        char text[16];
        snprintf(text, sizeof text, "-%d", popups[p].men);

        int size = 16;
        int x = (int)popups[p].pos.x - MeasureText(text, size) / 2;
        int y = (int)(popups[p].pos.y - 24 * t);   // rises...
        float alpha = 1.0f - t;                    // ...and fades out
        DrawText(text, x + 1, y + 1, size, Fade(BLACK, alpha));
        DrawText(text, x, y, size, Fade(WHITE, alpha));
    }
}

void DrawSlots(const Slot slots[], int count, float alpha)
{
    for (int s = 0; s < count; s++)
        DrawClassShape(CellCenter(slots[s].cell), GROUPS[slots[s].group].unitClass, UNIT_SIZE,
                       Fade(CARTHAGE_COLOR, alpha), Fade(BLACK, 0.3f));
}

void DrawFormationPreview(Formation f)
{
    if (f == FORMATION_CUSTOM) {
        DrawDeployZone();
        return;
    }
    Slot slots[MAX_SLOTS];
    int count = CarthageFormation(f, slots);
    DrawSlots(slots, count, 0.5f);
}

void DrawRomanPreview(RomanPlan p)
{
    Slot slots[MAX_SLOTS];
    int count = RomanFormation(p, slots);
    for (int s = 0; s < count; s++)
        DrawClassShape(CellCenter(slots[s].cell), GROUPS[slots[s].group].unitClass, UNIT_SIZE,
                       Fade(ROME_COLOR, 0.5f), Fade(BLACK, 0.3f));
}

void DrawDeployZone(void)
{
    static bool zone[GRID_ROWS][GRID_COLS];
    for (int j = 0; j < GRID_ROWS; j++)
        for (int i = 0; i < GRID_COLS; i++)
            zone[j][i] = InDeployZone((Cell){ i, j });
    DrawGroupRange(zone);   // same light-blue outline as a group's range
}

void DrawBlockGhost(GroupId g, const Cell cells[], int count, bool valid)
{
    Color fill = valid ? Fade(SKYBLUE, 0.6f) : Fade(RED, 0.5f);
    for (int n = 0; n < count; n++)
        DrawClassShape(CellCenter(cells[n]), GROUPS[g].unitClass, UNIT_SIZE, fill, Fade(WHITE, 0.7f));
}

// ================================================================ screen space

Rectangle ChoiceButtonRect(int index, int count)
{
    float width = 340, gap = 20;
    float total = count * width + (count - 1) * gap;
    return (Rectangle){ SCREEN_WIDTH / 2.0f - total / 2 + index * (width + gap), SCREEN_HEIGHT - 130, width, 90 };
}

// ---------------------------------------------------------------- block tray

#define TRAY_HEIGHT 160
#define TILE_WIDTH  196
#define TILE_GAP    10

// Top of the tray on screen: it eases in, fast at first and slowing at the end.
static float TrayTop(float slide)
{
    float eased = 1 - (1 - slide) * (1 - slide);
    return (eased - 1) * TRAY_HEIGHT;
}

float TrayBottom(float slide)
{
    return TrayTop(slide) + TRAY_HEIGHT;
}

Rectangle TrayTileRect(int g, float slide)
{
    float total = CARTHAGE_GROUP_COUNT * TILE_WIDTH + (CARTHAGE_GROUP_COUNT - 1) * TILE_GAP;
    float x = SCREEN_WIDTH / 2.0f - total / 2 + g * (TILE_WIDTH + TILE_GAP);
    return (Rectangle){ x, TrayTop(slide) + 34, TILE_WIDTH, 96 };
}

void DrawBlockTray(float slide, int held, const bool placed[], int hovered, const char *help)
{
    float top = TrayTop(slide);
    DrawRectangle(0, (int)top, SCREEN_WIDTH, TRAY_HEIGHT, Fade(BLACK, 0.8f));
    DrawLine(0, (int)(top + TRAY_HEIGHT), SCREEN_WIDTH, (int)(top + TRAY_HEIGHT), GOLD);
    DrawTextCentered("Build your formation", SCREEN_WIDTH / 2, (int)top + 8, 22, GOLD);

    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++) {
        Rectangle r = TrayTileRect(g, slide);
        DrawPanel(r, g == held || g == hovered);
        if (g == held)
            DrawRectangleLinesEx(r, 3, GOLD);

        char name[48];
        snprintf(name, sizeof name, "%d. %s", g + 1, GROUPS[g].name);
        Color textColor = placed[g] ? GRAY : WHITE;
        DrawText(name, (int)r.x + 8, (int)r.y + 6, 16, textColor);

        // A small picture of the block, centred in the tile below the name.
        Cell cells[MAX_BLOCK_CELLS];
        int count = BlockCells((GroupId)g, 0, (Cell){ 0, 0 }, cells);
        int minI = cells[0].i, maxI = cells[0].i, minJ = cells[0].j, maxJ = cells[0].j;
        for (int n = 1; n < count; n++) {
            if (cells[n].i < minI) minI = cells[n].i;
            if (cells[n].i > maxI) maxI = cells[n].i;
            if (cells[n].j < minJ) minJ = cells[n].j;
            if (cells[n].j > maxJ) maxJ = cells[n].j;
        }
        float spacing = 12, size = 4.5f;
        float midI = (minI + maxI) / 2.0f, midJ = (minJ + maxJ) / 2.0f;
        Vector2 centre = { r.x + r.width / 2, r.y + 54 };
        Color fill = placed[g] ? Fade(SKYBLUE, 0.25f) : SKYBLUE;
        for (int n = 0; n < count; n++) {
            Vector2 p = { centre.x + (cells[n].i - midI) * spacing, centre.y + (cells[n].j - midJ) * spacing };
            DrawClassShape(p, GROUPS[g].unitClass, size, fill, Fade(BLACK, 0.5f));
        }

        if (placed[g])
            DrawTextCentered("placed", (int)(r.x + r.width / 2), (int)(r.y + r.height - 20), 14, GREEN);
    }

    DrawTextCentered(help, SCREEN_WIDTH / 2, (int)(top + TRAY_HEIGHT - 24), 18, LIGHTGRAY);
}

// ---------------------------------------------------------------- buttons

Rectangle EndTurnButtonRect(void)
{
    return (Rectangle){ SCREEN_WIDTH - 150, 6, 140, 32 };
}

Rectangle UndoButtonRect(void)
{
    return (Rectangle){ SCREEN_WIDTH - 300, 6, 140, 32 };
}

Rectangle GroupPanelRect(void)
{
    return (Rectangle){ 10, HUD_TOP + 10, 300, 34 + CARTHAGE_GROUP_COUNT * 44 };
}

Rectangle GroupRowRect(int index)
{
    return (Rectangle){ 14, HUD_TOP + 42 + index * 44.0f, 292, 40 };
}

bool IsMouseOverHud(void)
{
    float y = GetMousePosition().y;
    return y < HUD_TOP || y > SCREEN_HEIGHT - HUD_BOTTOM;
}

void DrawBriefing(void)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
    Rectangle box = { SCREEN_WIDTH / 2.0f - 400, 120, 800, 500 };
    DrawPanel(box, false);

    int x = (int)box.x + 40;
    DrawText("Cannae, Apulia - 2 August 216 BC", x, 155, 34, GOLD);
    DrawText("A Roman army of about 37,000 men under the consuls Varro and\n"
             "Paullus has come to crush you on the plain between the river\n"
             "Aufidus and the hills of Cannae.\n\n"
             "You command about 50,000: Gallic and Spanish infantry, African\n"
             "veterans, Balearic slingers and the best cavalry of the age.\n\n"
             "You command your army group by group: the cavalry wings, the\n"
             "African blocks, the centre and the skirmishers.\n"
             "Surround the Romans: the more of your units touch an enemy unit,\n"
             "the harder it is hit.\n\n"
             "After 15 turns you win if Rome has lost a larger share of its army.",
             x, 215, 20, RAYWHITE);
    DrawTextCentered("Press Enter to continue", SCREEN_WIDTH / 2, 580, 20, GOLD);
}

void DrawChoiceMenu(const char *title, const char *subtitle,
                    const char *names[], const char *descriptions[], int count, int hovered)
{
    Rectangle box = { SCREEN_WIDTH / 2.0f - 300, 20, 600, 70 };
    DrawPanel(box, false);
    DrawTextCentered(title, SCREEN_WIDTH / 2, 30, 30, GOLD);
    DrawTextCentered(subtitle, SCREEN_WIDTH / 2, 66, 16, LIGHTGRAY);

    for (int c = 0; c < count; c++) {
        Rectangle r = ChoiceButtonRect(c, count);
        DrawPanel(r, c == hovered);
        char name[64];
        snprintf(name, sizeof name, "%d. %s", c + 1, names[c]);
        DrawText(name, (int)r.x + 16, (int)r.y + 12, 24, WHITE);
        DrawText(descriptions[c], (int)r.x + 16, (int)r.y + 44, 16, LIGHTGRAY);
    }
}

void DrawNotice(const char *text, float alpha)
{
    int width = MeasureText(text, 20) + 30;
    Rectangle r = { SCREEN_WIDTH - width - 10.0f, HUD_TOP + 10.0f, (float)width, 38 };
    DrawRectangleRec(r, Fade(BLACK, 0.8f * alpha));
    DrawRectangleLinesEx(r, 2, Fade(ORANGE, alpha));
    DrawText(text, (int)r.x + 15, (int)r.y + 10, 20, Fade(WHITE, alpha));
}

void DrawBanner(const char *text)
{
    int width = MeasureText(text, 22) + 40;
    Rectangle r = { SCREEN_WIDTH / 2.0f - width / 2.0f, 12, (float)width, 40 };
    DrawPanel(r, false);
    DrawTextCentered(text, SCREEN_WIDTH / 2, 21, 22, WHITE);
}

void DrawHud(int turn, int maxTurns, const char *status, bool showButtons, bool canUndo)
{
    // Top bar: turn, status and both armies' strength, one after the other.
    DrawRectangle(0, 0, SCREEN_WIDTH, HUD_TOP, Fade(BLACK, 0.75f));

    char text[128];
    snprintf(text, sizeof text, "Turn %d / %d   %s", turn, maxTurns, status);
    DrawText(text, 12, 12, 22, WHITE);
    int x = 12 + MeasureText(text, 22) + 36;

    int startC = StartMen(SIDE_CARTHAGE), startR = StartMen(SIDE_ROME);
    int aliveC = TotalMen(SIDE_CARTHAGE), aliveR = TotalMen(SIDE_ROME);
    snprintf(text, sizeof text, "Carthage %s men (-%.1f%%)", Men(aliveC),
             100.0f * (startC - aliveC) / startC);
    DrawText(text, x, 15, 18, CARTHAGE_TEXT);
    x += MeasureText(text, 18) + 30;
    snprintf(text, sizeof text, "Rome %s men (-%.1f%%)", Men(aliveR),
             100.0f * (startR - aliveR) / startR);
    DrawText(text, x, 15, 18, ROME_TEXT);

    if (showButtons) {
        Rectangle u = UndoButtonRect();
        DrawPanel(u, canUndo && CheckCollisionPointRec(GetMousePosition(), u));
        DrawTextCentered("Undo turn", (int)(u.x + u.width / 2), (int)u.y + 7, 20, canUndo ? WHITE : GRAY);

        Rectangle b = EndTurnButtonRect();
        DrawPanel(b, CheckCollisionPointRec(GetMousePosition(), b));
        DrawTextCentered("End turn", (int)(b.x + b.width / 2), (int)b.y + 7, 20, WHITE);
    }

    // Bottom bar: controls.
    DrawRectangle(0, SCREEN_HEIGHT - HUD_BOTTOM, SCREEN_WIDTH, HUD_BOTTOM, Fade(BLACK, 0.75f));
    DrawText("Click a unit or a panel row: select its group, then click the map to move it / an enemy to charge"
             "   Right-click: deselect   G: all charge   Z: undo   Space: end turn",
             12, SCREEN_HEIGHT - HUD_BOTTOM + 8, 14, LIGHTGRAY);
}

void DrawGroupPanel(int selectedGroup, const bool groupDone[])
{
    Rectangle panel = GroupPanelRect();
    DrawRectangleRec(panel, Fade(BLACK, 0.7f));
    DrawText("Your groups", (int)panel.x + 10, (int)panel.y + 8, 18, GOLD);

    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++) {
        Rectangle r = GroupRowRect(g);
        bool hovered = CheckCollisionPointRec(GetMousePosition(), r);
        int alive = GroupUnitsAlive((GroupId)g);

        if (g == selectedGroup)
            DrawRectangleRec(r, Fade(GOLD, 0.25f));
        else if (hovered)
            DrawRectangleRec(r, Fade(WHITE, 0.1f));

        Color icon = groupDone[g] ? DoneColor() : CARTHAGE_COLOR;
        DrawClassShape((Vector2){ r.x + 16, r.y + 20 }, GROUPS[g].unitClass, 9, icon, BLACK);

        DrawText(GROUPS[g].name, (int)r.x + 34, (int)r.y + 3, 18, WHITE);
        char line[64];
        snprintf(line, sizeof line, "%d units, %s men", alive, Men(GroupMen((GroupId)g)));
        DrawText(line, (int)r.x + 34, (int)r.y + 23, 14, LIGHTGRAY);

        const char *status = (alive == 0) ? "destroyed" : groupDone[g] ? "done" : "ready";
        Color statusColor = (alive == 0) ? GRAY : groupDone[g] ? GRAY : LIME;
        DrawText(status, (int)(r.x + r.width) - MeasureText(status, 16) - 8, (int)r.y + 12, 16, statusColor);
    }
}

void DrawResult(void)
{
    int startC = StartMen(SIDE_CARTHAGE), startR = StartMen(SIDE_ROME);
    float rC = (float)(startC - TotalMen(SIDE_CARTHAGE)) / startC;   // share of men lost
    float rR = (float)(startR - TotalMen(SIDE_ROME)) / startR;
    bool victory = rR > rC;   // Rome lost a larger share of its army

    Rectangle box = { SCREEN_WIDTH / 2.0f - 300, SCREEN_HEIGHT / 2.0f - 140, 600, 280 };
    DrawPanel(box, false);

    int cx = SCREEN_WIDTH / 2;
    int y = (int)box.y + 25;
    DrawTextCentered(victory ? "VICTORY" : "DEFEAT", cx, y, 50, victory ? GOLD : RED);

    char text[128];
    snprintf(text, sizeof text, "The Romans have lost %.0f%% of their power", 100 * rR);
    DrawTextCentered(text, cx, y + 90, 24, ROME_TEXT);
    snprintf(text, sizeof text, "Carthage has lost %.0f%% of its power", 100 * rC);
    DrawTextCentered(text, cx, y + 130, 24, CARTHAGE_TEXT);
    DrawTextCentered("Press Enter to play again", cx, y + 195, 20, GOLD);
}

void DrawUnitTooltip(int k)
{
    const Unit *u = &units[k];
    const ClassStats *s = StatsOf(u);

    char line1[64], line2[64], line3[64], line4[64];
    snprintf(line1, sizeof line1, "%s", GROUPS[u->group].troops);
    snprintf(line2, sizeof line2, "%s - %s", GROUPS[u->group].name, s->name);
    snprintf(line3, sizeof line3, "Men: %s / %s", Men(u->men), Men(u->startMen));
    if (s->ranged)
        snprintf(line4, sizeof line4, "Attack %d  Defense %d  Move %d  Range %d",
                 s->attack, s->defense, s->move, RANGED_RANGE);
    else
        snprintf(line4, sizeof line4, "Attack %d  Defense %d  Move %d",
                 s->attack, s->defense, s->move);

    Vector2 m = GetMousePosition();
    int width = MeasureText(line4, 16) + 20;
    if (MeasureText(line1, 18) + 20 > width)
        width = MeasureText(line1, 18) + 20;
    int height = 92;
    int x = (int)m.x + 18, y = (int)m.y + 18;
    if (x + width > SCREEN_WIDTH) x = SCREEN_WIDTH - width;
    if (y + height > SCREEN_HEIGHT - HUD_BOTTOM) y = SCREEN_HEIGHT - HUD_BOTTOM - height;

    DrawRectangle(x, y, width, height, Fade(BLACK, 0.8f));
    DrawText(line1, x + 10, y + 8, 18, u->side == SIDE_CARTHAGE ? CARTHAGE_TEXT : ROME_TEXT);
    DrawText(line2, x + 10, y + 30, 16, LIGHTGRAY);
    DrawText(line3, x + 10, y + 50, 16, WHITE);
    DrawText(line4, x + 10, y + 70, 16, LIGHTGRAY);
}

void DrawDebugInfo(Cell hovered)
{
    char text[128];
    if (IsInsideGrid(hovered))
        snprintf(text, sizeof text, "cell (%d, %d)  %s", hovered.i, hovered.j,
                 TerrainName(GetTerrain(hovered)));
    else
        snprintf(text, sizeof text, "outside the grid");

    int y = SCREEN_HEIGHT - HUD_BOTTOM - 66;
    DrawRectangle(10, y, 360, 56, Fade(BLACK, 0.6f));
    DrawText(text, 20, y + 8, 20, WHITE);
    DrawText("blue river  brown camp  dark mountain  purple town", 20, y + 34, 14, LIGHTGRAY);
}
