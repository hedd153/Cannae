// main.c — Cannae prototype: game phases, player input and camera.
//
//   Briefing -> choose the Roman formation to face
//   -> choose your formation (or place your own blocks)
//   -> Hannibal's army marches out of the bottom camp
//   -> the Roman army marches out of the top camp -> 15 turns of battle -> result
//
// The player commands groups (left cavalry, centre, ...), not single units:
//   left-click a unit (or a row of the side panel)  select its group
//   then left-click the map  the group moves there, keeping its shape
//   or left-click an enemy   the group charges it
//   right-click              deselect
//   G                        every group that hasn't acted charges
// Camera (always): arrow keys / WASD or right mouse drag to scroll, wheel to zoom,
// F1 to show the grid and terrain.
#include "raylib.h"
#include "grid.h"
#include "unit.h"
#include "formation.h"
#include "battle.h"
#include "draw.h"
#include <stdio.h>
#include <time.h>

#define MAX_TURNS      15
#define SPAWN_INTERVAL 0.04f    // seconds between two units leaving the camp
#define ROME_PAUSE     1.2f     // seconds to look at the Roman attacks before your turn
#define SCROLL_SPEED   600.0f   // screen pixels per second, for the keys
#define ZOOM_MIN       0.78f    // the whole map fits on screen
#define ZOOM_MAX       3.0f

// Centres of the two camps on the map, in pixels.
static const Vector2 BOTTOM_CAMP = { 334.0f, 842.0f };   // Hannibal's camp
static const Vector2 TOP_CAMP    = { 392.0f, 309.0f };   // Roman camp

typedef enum {
    PHASE_BRIEFING,
    PHASE_OPPONENT,          // the player picks the Roman formation to face
    PHASE_FORMATION,         // the player picks a formation
    PHASE_CUSTOM,            // the player places one block per group
    PHASE_DEPLOY_CARTHAGE,   // Hannibal's army marches into position
    PHASE_DEPLOY_ROME,       // then the Roman army
    PHASE_PLAYER_TURN,
    PHASE_ROME_TURN,
    PHASE_RESULT
} Phase;

static Phase phase = PHASE_BRIEFING;
static float phaseTime = 0.0f;    // seconds since the phase started
static int turn = 1;
static int hoveredChoice = -1;        // button under the mouse in a choice menu
static RomanPlan romanPlan = ROME_BLOCK;   // the Roman formation the player chose to face

// Custom formation: the player picks a block from the tray at the top, then places it.
static bool blockPlaced[CARTHAGE_GROUP_COUNT];                    // this group's block is on the map
static Cell blockCells[CARTHAGE_GROUP_COUNT][MAX_BLOCK_CELLS];    // where it stands
static int blockCellCount[CARTHAGE_GROUP_COUNT];
static int heldBlock = -1;                         // block picked from the tray (-1 = none)
static int blockRotation = 0;                      // quarter turns of the held block
static int hoveredTile = -1;                       // tray tile under the mouse

// Player's turn.
static int selectedGroup = -1;
static bool groupDone[GROUP_COUNT];   // this group has received its order this turn
static bool resolving = false;        // an order's units are moving; attacks come next
static Vector2 rightPressPos;

// Range of the selected group (computed only when the selection changes).
static bool groupRange[GRID_ROWS][GRID_COLS];
static int rangeGroup = -1;           // which group groupRange belongs to (-1 = none/outdated)

// Undo: a copy of every unit taken at the start of the player's turn.
static Unit savedUnits[MAX_UNITS];
static int savedUnitCount = 0;
static bool ordersGiven = false;      // has the player done anything this turn?

// Roman turn: 0 = units moving, 1 = attacks done, short pause.
static int romeStage = 0;
static float romePause = 0.0f;

// Short message in the top-right corner.
#define NOTICE_TIME 2.5f
static const char *noticeText = "";
static float noticeTimer = 0.0f;

static void ShowNotice(const char *text)
{
    noticeText = text;
    noticeTimer = NOTICE_TIME;
}

// ================================================================ camera

static void UpdateCameraControls(Camera2D *camera, Texture2D map)
{
    // Keys: dividing by the zoom keeps the on-screen speed the same at every zoom.
    float step = SCROLL_SPEED * GetFrameTime() / camera->zoom;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) camera->target.x += step;
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) camera->target.x -= step;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) camera->target.y += step;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) camera->target.y -= step;

    // Right mouse drag: the map follows the mouse.
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 delta = GetMouseDelta();
        camera->target.x -= delta.x / camera->zoom;
        camera->target.y -= delta.y / camera->zoom;
    }

    // Wheel: zoom toward the mouse (the point under the mouse stays in place).
    float wheel = GetMouseWheelMove();
    if (wheel != 0) {
        Vector2 mouse = GetMousePosition();
        camera->target = GetScreenToWorld2D(mouse, *camera);
        camera->offset = mouse;
        camera->zoom *= (wheel > 0) ? 1.1f : 1.0f / 1.1f;
        if (camera->zoom < ZOOM_MIN) camera->zoom = ZOOM_MIN;
        if (camera->zoom > ZOOM_MAX) camera->zoom = ZOOM_MAX;
    }

    // Keep the view inside the map. The screen shows map x from
    // target.x - offset.x / zoom  to  target.x + (SCREEN_WIDTH - offset.x) / zoom  (same for y).
    float minX = camera->offset.x / camera->zoom;
    float maxX = map.width - (SCREEN_WIDTH - camera->offset.x) / camera->zoom;
    float minY = camera->offset.y / camera->zoom;
    float maxY = map.height - (SCREEN_HEIGHT - camera->offset.y) / camera->zoom;

    if (minX > maxX)                         // map narrower than the screen: centre it
        camera->target.x = (minX + maxX) / 2;
    else if (camera->target.x < minX)        camera->target.x = minX;
    else if (camera->target.x > maxX)        camera->target.x = maxX;

    if (minY > maxY)
        camera->target.y = (minY + maxY) / 2;
    else if (camera->target.y < minY)        camera->target.y = minY;
    else if (camera->target.y > maxY)        camera->target.y = maxY;
}

// ================================================================ phases

// Create the units of a formation in a camp; they leave it one after the other.
static void MarchOutOfCamp(const Slot slots[], int count, Vector2 camp)
{
    for (int s = 0; s < count; s++)
        AddUnit(slots[s].group, slots[s].cell, camp, s * SPAWN_INTERVAL);
}

static void StartDeployment(const Slot slots[], int count)
{
    ClearUnits();
    ClearEffects();
    MarchOutOfCamp(slots, count, BOTTOM_CAMP);
    phase = PHASE_DEPLOY_CARTHAGE;
    phaseTime = 0.0f;
}

static void StartRomanDeployment(void)
{
    Slot slots[MAX_SLOTS];
    int count = RomanFormation(romanPlan, slots);

    MarchOutOfCamp(slots, count, TOP_CAMP);
    phase = PHASE_DEPLOY_ROME;
    phaseTime = 0.0f;
}

// Every unit of one side may attack again.
static void ReadySide(Side side)
{
    for (int k = 0; k < unitCount; k++)
        if (units[k].side == side) {
            units[k].attacked = false;
            units[k].wantsAttack = false;
        }
}

// Reset the player's per-turn state (used at the start of a turn and by Undo).
static void ResetPlayerTurnState(void)
{
    ReadySide(SIDE_CARTHAGE);
    for (int g = 0; g < GROUP_COUNT; g++)
        groupDone[g] = (g >= CARTHAGE_GROUP_COUNT) || GroupUnitsAlive((GroupId)g) == 0;
    selectedGroup = -1;
    rangeGroup = -1;
    resolving = false;
    ordersGiven = false;
    phase = PHASE_PLAYER_TURN;
}

static void StartPlayerTurn(void)
{
    ResetPlayerTurnState();

    // Remember the battlefield as it is now, for "Undo turn".
    for (int k = 0; k < unitCount; k++)
        savedUnits[k] = units[k];
    savedUnitCount = unitCount;
}

// Undo turn: put every unit back where it was at the start of this turn.
static void UndoTurn(void)
{
    for (int k = 0; k < savedUnitCount; k++)
        units[k] = savedUnits[k];
    unitCount = savedUnitCount;
    SnapAllUnits();
    ClearEffects();
    ResetPlayerTurnState();
}

static void StartRomeTurn(void)
{
    ReadySide(SIDE_ROME);
    PlanRomanTurn();         // every Roman unit gets its new cell at once...
    romeStage = 0;           // ...and they all march together
    phase = PHASE_ROME_TURN;
}

static void EndPlayerTurn(void)
{
    // Groups without an order hold their ground and fight what is in range.
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
        if (!groupDone[g])
            HoldGroup((GroupId)g);
    ResolveAttacks();

    selectedGroup = -1;
    if (TotalMen(SIDE_ROME) == 0)
        phase = PHASE_RESULT;
    else
        StartRomeTurn();
}

static void UpdateRomeTurn(float dt)
{
    if (romeStage == 0) {
        if (AllUnitsSettled()) {      // everyone has arrived: all attacks at once
            ResolveAttacks();
            romeStage = 1;
            romePause = ROME_PAUSE;
        }
    } else {
        romePause -= dt;
        if (romePause <= 0) {
            if (turn >= MAX_TURNS || TotalMen(SIDE_CARTHAGE) == 0 || TotalMen(SIDE_ROME) == 0) {
                phase = PHASE_RESULT;
            } else {
                turn++;
                StartPlayerTurn();
            }
        }
    }
}

// ================================================================ player input

// The group has its order: its units move now, attacks follow once they arrive.
static void FinishOrder(int g)
{
    groupDone[g] = true;
    resolving = true;
    ordersGiven = true;
    selectedGroup = -1;
    rangeGroup = -1;    // units moved: any saved range is out of date
}

// Which group row of the side panel is under the mouse, or -1.
static int GroupRowUnderMouse(void)
{
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
        if (CheckCollisionPointRec(GetMousePosition(), GroupRowRect(g)))
            return g;
    return -1;
}

static void HandleLeftClick(Cell hovered)
{
    // Side panel: select a group.
    if (CheckCollisionPointRec(GetMousePosition(), GroupPanelRect())) {
        int row = GroupRowUnderMouse();
        if (row >= 0)
            selectedGroup = row;
        return;
    }
    if (IsMouseOverHud())
        return;

    // On the map.
    int k = UnitAtCell(hovered);
    if (k >= 0 && units[k].side == SIDE_CARTHAGE) {
        selectedGroup = units[k].group;                 // select this unit's group
    } else if (selectedGroup >= 0 && !groupDone[selectedGroup]) {
        if (k >= 0) {
            ChargeEnemy((GroupId)selectedGroup, k);      // clicked a Roman unit
            FinishOrder(selectedGroup);
        } else if (IsPassable(hovered)) {
            MoveGroupTo((GroupId)selectedGroup, hovered); // clicked open ground
            FinishOrder(selectedGroup);
        }
    } else {
        selectedGroup = -1;
    }
}

// True on the frame a short right-click ends (a right drag scrolls the map instead).
// Call it once per frame.
static bool ShortRightClick(void)
{
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        rightPressPos = GetMousePosition();
    if (!IsMouseButtonReleased(MOUSE_BUTTON_RIGHT))
        return false;
    float dx = GetMousePosition().x - rightPressPos.x;
    float dy = GetMousePosition().y - rightPressPos.y;
    return dx * dx + dy * dy < 25;
}

// A short right-click deselects.
static void HandleRightClick(void)
{
    if (ShortRightClick())
        selectedGroup = -1;
}

static void UpdatePlayerTurn(Cell hovered)
{
    // Undo turn (Z or the button): back to how things were when this turn began.
    bool undoClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                       CheckCollisionPointRec(GetMousePosition(), UndoButtonRect());
    if (ordersGiven && (IsKeyPressed(KEY_Z) || undoClicked)) {
        UndoTurn();
        return;
    }

    // An order is being carried out: wait for the units to arrive, then fight.
    if (resolving) {
        if (AllUnitsSettled()) {
            ResolveAttacks();
            resolving = false;
        }
        return;
    }

    bool endTurnClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                          CheckCollisionPointRec(GetMousePosition(), EndTurnButtonRect());
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER) || endTurnClicked) {
        EndPlayerTurn();
        return;
    }

    if (IsKeyPressed(KEY_G)) {   // every group that hasn't acted charges
        int ordered = 0, moved = 0;
        for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
            if (!groupDone[g]) {
                moved += ChargeGroup((GroupId)g);
                FinishOrder(g);
                ordered++;
            }
        if (ordered > 0 && moved == 0)
            ShowNotice("Units cannot advance further");
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        HandleLeftClick(hovered);
    HandleRightClick();
}

// ================================================================ custom formation

static void StartCustomFormation(void)
{
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
        blockPlaced[g] = false;
    heldBlock = -1;
    blockRotation = 0;
    phase = PHASE_CUSTOM;
    phaseTime = 0.0f;    // the tray slides down from the top
}

// Turn every placed block into formation slots (in group order). Returns the number of slots.
static int CustomSlots(Slot slots[])
{
    int count = 0;
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++) {
        if (!blockPlaced[g])
            continue;
        for (int n = 0; n < blockCellCount[g]; n++) {
            slots[count].group = (GroupId)g;
            slots[count].cell = blockCells[g][n];
            count++;
        }
    }
    return count;
}

static int BlocksPlaced(void)
{
    int n = 0;
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
        if (blockPlaced[g])
            n++;
    return n;
}

// Which placed block covers cell c, or -1.
static int BlockAtCell(Cell c)
{
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++) {
        if (!blockPlaced[g])
            continue;
        for (int n = 0; n < blockCellCount[g]; n++)
            if (blockCells[g][n].i == c.i && blockCells[g][n].j == c.j)
                return g;
    }
    return -1;
}

// Can a block go on these cells? All in the deploy zone, none already taken.
static bool BlockFits(const Cell cells[], int count)
{
    for (int n = 0; n < count; n++)
        if (!InDeployZone(cells[n]) || BlockAtCell(cells[n]) >= 0)
            return false;
    return true;
}

// Pick block g up (from the tray, or off the map if it was placed).
static void HoldBlock(int g)
{
    blockPlaced[g] = false;
    heldBlock = g;
}

static void UpdateCustomFormation(Cell hovered)
{
    float slide = phaseTime / TRAY_SLIDE_TIME;
    if (slide > 1) slide = 1;

    hoveredTile = -1;
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
        if (CheckCollisionPointRec(GetMousePosition(), TrayTileRect(g, slide)))
            hoveredTile = g;
    bool overTray = GetMousePosition().y < TrayBottom(slide);

    if (IsKeyPressed(KEY_R))
        blockRotation = (blockRotation + 1) % 4;

    // Keys 1-6 pick a block, like clicking its tile.
    for (int g = 0; g < CARTHAGE_GROUP_COUNT; g++)
        if (IsKeyPressed(KEY_ONE + g))
            HoldBlock(g);

    // Right-click: put the held block back in the tray,
    // or (holding nothing) take a placed block off the map.
    if (ShortRightClick()) {
        if (heldBlock >= 0) {
            heldBlock = -1;
        } else {
            int g = BlockAtCell(hovered);
            if (g >= 0)
                blockPlaced[g] = false;
        }
        return;
    }

    // Every block placed: Enter sends the army out of the camp.
    if (BlocksPlaced() == CARTHAGE_GROUP_COUNT && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))) {
        Slot slots[MAX_SLOTS];
        int count = CustomSlots(slots);
        StartDeployment(slots, count);
        return;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return;

    // Click a tile of the tray: pick that block (click it again to put it back).
    if (overTray) {
        if (hoveredTile >= 0) {
            if (hoveredTile == heldBlock)
                heldBlock = -1;
            else
                HoldBlock(hoveredTile);
        }
        return;
    }
    if (IsMouseOverHud())
        return;

    if (heldBlock >= 0) {
        // Place the held block where the mouse is, if it fits.
        Cell cells[MAX_BLOCK_CELLS];
        int count = BlockCells((GroupId)heldBlock, blockRotation, hovered, cells);
        if (BlockFits(cells, count)) {
            for (int n = 0; n < count; n++)
                blockCells[heldBlock][n] = cells[n];
            blockCellCount[heldBlock] = count;
            blockPlaced[heldBlock] = true;
            heldBlock = -1;
        }
    } else {
        // Holding nothing: clicking a placed block picks it up again.
        int g = BlockAtCell(hovered);
        if (g >= 0)
            HoldBlock(g);
    }
}

// ================================================================ main helpers

// A menu of `count` big buttons: updates hoveredChoice and returns the button
// clicked (or the number key pressed, 1 = first), or -1 if none this frame.
static int UpdateChoiceMenu(int count)
{
    hoveredChoice = -1;
    for (int c = 0; c < count; c++)
        if (CheckCollisionPointRec(GetMousePosition(), ChoiceButtonRect(c, count)))
            hoveredChoice = c;

    for (int c = 0; c < count; c++)
        if (IsKeyPressed(KEY_ONE + c))
            return c;
    if (hoveredChoice >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return hoveredChoice;
    return -1;
}

// Is the mouse over a window/panel (so it isn't pointing at the map)?
static bool MouseOverUi(void)
{
    Vector2 m = GetMousePosition();
    bool battle = phase == PHASE_PLAYER_TURN || phase == PHASE_ROME_TURN || phase == PHASE_RESULT;
    return IsMouseOverHud() ||
           (battle && CheckCollisionPointRec(m, GroupPanelRect()));
}

// ================================================================ main

int main(void)
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Cannae - 216 BC");
    SetTargetFPS(60);
    SetRandomSeed((unsigned int)time(NULL));

    // Find assets/ even when the game is started from another folder.
    ChangeDirectory(GetApplicationDirectory());

    Texture2D map = LoadTexture("assets/updated map 2.png");
    LoadTerrain("assets/terrain.txt");

    // Check that no formation puts a unit on an impassable cell or two units on one cell.
    Slot slots[MAX_SLOTS];
    CheckFormation("straight line", slots, CarthageFormation(FORMATION_STRAIGHT, slots));
    CheckFormation("crescent", slots, CarthageFormation(FORMATION_CRESCENT, slots));
    CheckFormation("roman block", slots, RomanFormation(ROME_BLOCK, slots));
    CheckFormation("roman wedge", slots, RomanFormation(ROME_WEDGE, slots));

    Camera2D camera = { 0 };
    camera.offset = (Vector2){ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
    camera.target = (Vector2){ map.width / 2.0f, map.height / 2.0f };
    camera.zoom = ZOOM_MIN;

    bool showOverlay = false;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // ------------------------------------------------ update
        if (IsKeyPressed(KEY_F1))
            showOverlay = !showOverlay;

        UpdateCameraControls(&camera, map);
        Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
        Cell hovered = WorldToCell(mouseWorld);

        phaseTime += dt;
        UpdateUnitMovement(phaseTime, dt);
        UpdateEffects(dt);
        noticeTimer -= dt;

        switch (phase) {
        case PHASE_BRIEFING:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                phase = PHASE_OPPONENT;
            break;

        case PHASE_OPPONENT: {
            // One big button per Roman formation: click one, or press 1 / 2.
            int chosen = UpdateChoiceMenu(ROME_FORMATION_COUNT);
            if (chosen >= 0) {
                romanPlan = (RomanPlan)chosen;
                phase = PHASE_FORMATION;
            }
            break;
        }

        case PHASE_FORMATION: {
            // One big button per formation: click one, or press 1 / 2 / 3.
            int chosen = UpdateChoiceMenu(FORMATION_COUNT);
            if (chosen == FORMATION_CUSTOM) {
                StartCustomFormation();
            } else if (chosen >= 0) {
                Slot chosenSlots[MAX_SLOTS];
                int count = CarthageFormation((Formation)chosen, chosenSlots);
                StartDeployment(chosenSlots, count);
            }
            break;
        }

        case PHASE_CUSTOM:
            UpdateCustomFormation(hovered);
            break;

        case PHASE_DEPLOY_CARTHAGE:
        case PHASE_DEPLOY_ROME:
            if (IsKeyPressed(KEY_SPACE))
                SnapAllUnits();
            if (AllUnitsSettled()) {
                if (phase == PHASE_DEPLOY_CARTHAGE) {
                    StartRomanDeployment();
                } else {
                    turn = 1;
                    StartPlayerTurn();
                }
            }
            break;

        case PHASE_PLAYER_TURN:
            UpdatePlayerTurn(hovered);
            break;

        case PHASE_ROME_TURN:
            UpdateRomeTurn(dt);
            break;

        case PHASE_RESULT:
            if (IsKeyPressed(KEY_ENTER)) {
                ClearUnits();
                ClearEffects();
                phase = PHASE_OPPONENT;
            }
            break;
        }

        // ------------------------------------------------ draw
        bool overUi = MouseOverUi();
        bool battle = phase == PHASE_PLAYER_TURN || phase == PHASE_ROME_TURN || phase == PHASE_RESULT;
        bool canOrder = phase == PHASE_PLAYER_TURN && !resolving &&
                        selectedGroup >= 0 && !groupDone[selectedGroup];

        BeginDrawing();
        ClearBackground(DARKGRAY);

        BeginMode2D(camera);
            DrawTexture(map, 0, 0, WHITE);
            if (showOverlay)
                DrawDebugOverlay();
            // Menus: preview the formation under the mouse (and, while you pick yours,
            // the Romans you chose to face).
            if (phase == PHASE_OPPONENT && hoveredChoice >= 0)
                DrawRomanPreview((RomanPlan)hoveredChoice);
            if (phase == PHASE_FORMATION) {
                DrawRomanPreview(romanPlan);
                if (hoveredChoice >= 0)
                    DrawFormationPreview((Formation)hoveredChoice);
            }

            // Custom formation: the zone, the blocks already placed, the held one under the mouse.
            if (phase == PHASE_CUSTOM) {
                DrawDeployZone();
                Slot slots[MAX_SLOTS];
                DrawSlots(slots, CustomSlots(slots), 0.9f);
                if (heldBlock >= 0 && IsInsideGrid(hovered) &&
                    GetMousePosition().y >= TrayBottom(1.0f)) {
                    Cell cells[MAX_BLOCK_CELLS];
                    int count = BlockCells((GroupId)heldBlock, blockRotation, hovered, cells);
                    DrawBlockGhost((GroupId)heldBlock, cells, count, BlockFits(cells, count));
                }
            }

            // How far the selected group can go this turn.
            if (canOrder) {
                if (rangeGroup != selectedGroup) {
                    ComputeGroupRange((GroupId)selectedGroup, groupRange);
                    rangeGroup = selectedGroup;
                }
                DrawGroupRange(groupRange);
            }

            // Preview of the order under the mouse: where the group would go, or whom it would charge.
            if (canOrder && !overUi) {
                int k = UnitAtCell(hovered);
                if (k >= 0 && units[k].side == SIDE_ROME)
                    DrawChargeTarget(k);
                else if (k < 0 && IsPassable(hovered))
                    DrawMovePreview((GroupId)selectedGroup, hovered);
            }

            DrawUnits(phase == PHASE_PLAYER_TURN ? selectedGroup : -1,
                      phase == PHASE_PLAYER_TURN ? groupDone : NULL);
            DrawArrows();
            DrawPopups();
            if (showOverlay && IsInsideGrid(hovered))
                DrawRectangleLines(hovered.i * CELL_SIZE, hovered.j * CELL_SIZE,
                                   CELL_SIZE, CELL_SIZE, RED);
        EndMode2D();

        switch (phase) {
        case PHASE_BRIEFING:
            DrawBriefing();
            break;
        case PHASE_OPPONENT: {
            const char *names[ROME_FORMATION_COUNT], *descs[ROME_FORMATION_COUNT];
            for (int p = 0; p < ROME_FORMATION_COUNT; p++) {
                names[p] = RomanFormationName((RomanPlan)p);
                descs[p] = RomanFormationDescription((RomanPlan)p);
            }
            DrawChoiceMenu("Choose your opponent",
                           "How will the Romans line up? Hover to preview - click (or press 1 / 2)",
                           names, descs, ROME_FORMATION_COUNT, hoveredChoice);
            break;
        }
        case PHASE_FORMATION: {
            const char *names[FORMATION_COUNT], *descs[FORMATION_COUNT];
            for (int f = 0; f < FORMATION_COUNT; f++) {
                names[f] = FormationName((Formation)f);
                descs[f] = FormationDescription((Formation)f);
            }
            DrawChoiceMenu("Choose your formation",
                           "Hover to preview it on the map - click (or press 1 / 2 / 3)",
                           names, descs, FORMATION_COUNT, hoveredChoice);
            break;
        }
        case PHASE_CUSTOM: {
            float slide = phaseTime / TRAY_SLIDE_TIME;
            if (slide > 1) slide = 1;
            const char *help;
            if (BlocksPlaced() == CARTHAGE_GROUP_COUNT)
                help = "Every block is placed - press Enter to march out   (click a block to move it)";
            else if (heldBlock >= 0)
                help = "Click the blue zone to place it   R: rotate   right-click: put it back";
            else
                help = "Click a block (or press 1-6), then place it in the blue zone   Right-click a placed block: remove it";
            DrawBlockTray(slide, heldBlock, blockPlaced, hoveredTile, help);
            break;
        }
        case PHASE_DEPLOY_CARTHAGE:
            DrawBanner("Hannibal's army marches out of the camp   (Space: skip)");
            break;
        case PHASE_DEPLOY_ROME:
            DrawBanner("The Roman army deploys   (Space: skip)");
            break;
        case PHASE_PLAYER_TURN:
            DrawHud(turn, MAX_TURNS, resolving ? "Your troops move..." : "Your turn",
                    !resolving, ordersGiven);
            break;
        case PHASE_ROME_TURN:
            DrawHud(turn, MAX_TURNS, "Roman turn...", false, false);
            break;
        case PHASE_RESULT:
            DrawHud(turn, MAX_TURNS, "Battle over", false, false);
            break;
        }

        if (battle) {
            DrawGroupPanel(phase == PHASE_PLAYER_TURN ? selectedGroup : -1, groupDone);
            int hoveredUnit = UnitAtCell(hovered);
            if (hoveredUnit >= 0 && !overUi && phase != PHASE_RESULT)
                DrawUnitTooltip(hoveredUnit);
        }
        if (noticeTimer > 0)   // fades out during its last half second
            DrawNotice(noticeText, noticeTimer < 0.5f ? noticeTimer / 0.5f : 1.0f);
        if (phase == PHASE_RESULT)
            DrawResult();
        if (showOverlay)
            DrawDebugInfo(hovered);

        EndDrawing();
    }

    UnloadTexture(map);
    CloseWindow();
    return 0;
}
