// main.c — Cannae prototype: game phases, player input and camera.
//
//   Briefing -> choose a formation -> Hannibal's army marches out of the bottom camp
//   -> the Roman army marches out of the top camp -> 10 turns of battle -> result
//
// The player commands groups (left cavalry, centre, ...), not single units:
//   click a group in the side panel, or right-click one of its units, to select it
//   right-click a unit       also opens the order menu: Advance / Hold / Charge
//   then left-click the map  the group moves there, keeping its shape
//   or left-click an enemy   the group charges it
// Left-clicking your own unit on the map does nothing.
// Camera (always): arrow keys / WASD or right mouse drag to scroll, wheel to zoom,
// F1 to show the grid and terrain.
#include "raylib.h"
#include "grid.h"
#include "unit.h"
#include "formation.h"
#include "battle.h"
#include "draw.h"
#include <time.h>

#define MAX_TURNS      10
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
    PHASE_DIFFICULTY,        // the player picks historical or fun
    PHASE_FORMATION,         // the player picks a formation
    PHASE_DEPLOY_CARTHAGE,   // Hannibal's army marches into position
    PHASE_DEPLOY_ROME,       // then the Roman army
    PHASE_PLAYER_TURN,
    PHASE_ROME_TURN,
    PHASE_RESULT
} Phase;

static Phase phase = PHASE_BRIEFING;
static float phaseTime = 0.0f;    // seconds since the phase started
static int turn = 1;
static int hoveredChoice = -1;        // button under the mouse in the difficulty/formation menus
static Difficulty difficulty = DIFFICULTY_HISTORICAL;

// Player's turn.
static int selectedGroup = -1;
static bool groupDone[GROUP_COUNT];   // this group has received its order this turn
static bool menuOpen = false;         // the right-click order menu
static Vector2 menuPos;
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

static void StartDeployment(Formation f)
{
    Slot slots[MAX_SLOTS];
    int count = CarthageFormation(f, slots);

    ClearUnits();
    ClearEffects();
    MarchOutOfCamp(slots, count, BOTTOM_CAMP);
    phase = PHASE_DEPLOY_CARTHAGE;
    phaseTime = 0.0f;
}

static void StartRomanDeployment(void)
{
    Slot slots[MAX_SLOTS];
    int count = RomanFormation(slots, difficulty);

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
    menuOpen = false;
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
    menuOpen = false;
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
    menuOpen = false;
    selectedGroup = -1;
    rangeGroup = -1;    // units moved: any saved range is out of date
}

static void OpenOrderMenu(int g)
{
    selectedGroup = g;
    menuOpen = true;
    menuPos = GetMousePosition();

    // Keep the menu on screen.
    Rectangle r = OrderMenuRect(menuPos);
    if (menuPos.x + r.width > SCREEN_WIDTH) menuPos.x = SCREEN_WIDTH - r.width;
    if (menuPos.y + r.height > SCREEN_HEIGHT - HUD_BOTTOM) menuPos.y = SCREEN_HEIGHT - HUD_BOTTOM - r.height;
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
    Vector2 mouse = GetMousePosition();

    // Order menu: pick an order, or click elsewhere to close it.
    if (menuOpen) {
        if (CheckCollisionPointRec(mouse, OrderMenuRect(menuPos))) {
            for (int o = 0; o < ORDER_COUNT; o++)
                if (CheckCollisionPointRec(mouse, OrderButtonRect(menuPos, (Order)o)) &&
                    !groupDone[selectedGroup]) {
                    GiveOrder((GroupId)selectedGroup, (Order)o);
                    FinishOrder(selectedGroup);
                }
        } else {
            menuOpen = false;
        }
        return;
    }

    // Side panel: select a group.
    if (CheckCollisionPointRec(mouse, GroupPanelRect())) {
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
        return;                                          // own unit: left-click does nothing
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

static void HandleRightClick(Cell hovered)
{
    // A right drag scrolls the map: only a short click counts.
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
        rightPressPos = GetMousePosition();
    if (!IsMouseButtonReleased(MOUSE_BUTTON_RIGHT))
        return;
    float dx = GetMousePosition().x - rightPressPos.x;
    float dy = GetMousePosition().y - rightPressPos.y;
    if (dx * dx + dy * dy >= 25)
        return;

    int row = GroupRowUnderMouse();
    int k = UnitAtCell(hovered);
    if (row >= 0) {
        OpenOrderMenu(row);
    } else if (!IsMouseOverHud() && k >= 0 && units[k].side == SIDE_CARTHAGE) {
        OpenOrderMenu(units[k].group);
    } else {
        menuOpen = false;
        selectedGroup = -1;
    }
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
                moved += GiveOrder((GroupId)g, ORDER_CHARGE);
                FinishOrder(g);
                ordered++;
            }
        if (ordered > 0 && moved == 0)
            ShowNotice("Units cannot advance further");
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        HandleLeftClick(hovered);
    HandleRightClick(hovered);
}

// Is the mouse over a window/panel (so it isn't pointing at the map)?
static bool MouseOverUi(void)
{
    Vector2 m = GetMousePosition();
    bool battle = phase == PHASE_PLAYER_TURN || phase == PHASE_ROME_TURN || phase == PHASE_RESULT;
    return IsMouseOverHud() ||
           (battle && CheckCollisionPointRec(m, GroupPanelRect())) ||
           (menuOpen && CheckCollisionPointRec(m, OrderMenuRect(menuPos)));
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
    CheckFormation("roman (historical)", slots, RomanFormation(slots, DIFFICULTY_HISTORICAL));
    CheckFormation("roman (fun)", slots, RomanFormation(slots, DIFFICULTY_FUN));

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
                phase = PHASE_DIFFICULTY;
            break;

        case PHASE_DIFFICULTY:
        case PHASE_FORMATION: {
            // Two big buttons: click one, or press 1 / 2.
            hoveredChoice = -1;
            for (int c = 0; c < 2; c++)
                if (CheckCollisionPointRec(GetMousePosition(), ChoiceButtonRect(c)))
                    hoveredChoice = c;

            int chosen = -1;
            if (IsKeyPressed(KEY_ONE)) chosen = 0;
            else if (IsKeyPressed(KEY_TWO)) chosen = 1;
            else if (hoveredChoice >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) chosen = hoveredChoice;

            if (chosen >= 0) {
                if (phase == PHASE_DIFFICULTY) {
                    difficulty = (Difficulty)chosen;
                    phase = PHASE_FORMATION;
                    hoveredChoice = -1;
                } else {
                    StartDeployment((Formation)chosen);
                }
            }
            break;
        }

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
                phase = PHASE_DIFFICULTY;
            }
            break;
        }

        // ------------------------------------------------ draw
        bool overUi = MouseOverUi();
        bool battle = phase == PHASE_PLAYER_TURN || phase == PHASE_ROME_TURN || phase == PHASE_RESULT;
        bool canOrder = phase == PHASE_PLAYER_TURN && !resolving && !menuOpen &&
                        selectedGroup >= 0 && !groupDone[selectedGroup];

        BeginDrawing();
        ClearBackground(DARKGRAY);

        BeginMode2D(camera);
            DrawTexture(map, 0, 0, WHITE);
            if (showOverlay)
                DrawDebugOverlay();
            if (phase == PHASE_FORMATION && hoveredChoice >= 0)
                DrawFormationPreview((Formation)hoveredChoice);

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
        case PHASE_DIFFICULTY: {
            const char *names[2] = { DifficultyName(DIFFICULTY_HISTORICAL), DifficultyName(DIFFICULTY_FUN) };
            const char *descs[2] = { DifficultyDescription(DIFFICULTY_HISTORICAL),
                                     DifficultyDescription(DIFFICULTY_FUN) };
            DrawChoiceMenu("Choose the difficulty", "Click (or press 1 / 2)", names, descs, hoveredChoice);
            break;
        }
        case PHASE_FORMATION: {
            const char *names[2] = { FormationName(FORMATION_STRAIGHT), FormationName(FORMATION_CRESCENT) };
            const char *descs[2] = { FormationDescription(FORMATION_STRAIGHT),
                                     FormationDescription(FORMATION_CRESCENT) };
            DrawChoiceMenu("Choose your formation",
                           "Hover to preview it on the map - click (or press 1 / 2) to deploy",
                           names, descs, hoveredChoice);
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
        if (phase == PHASE_PLAYER_TURN && menuOpen)
            DrawOrderMenu(menuPos, (GroupId)selectedGroup, groupDone[selectedGroup]);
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
