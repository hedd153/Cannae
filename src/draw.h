// draw.h — everything drawn on screen: units, highlights, menus and the HUD.
#ifndef DRAW_H
#define DRAW_H

#include "raylib.h"
#include "grid.h"
#include "unit.h"
#include "formation.h"
#include "battle.h"

#define SCREEN_WIDTH  1280
#define SCREEN_HEIGHT 800
#define HUD_TOP       44    // height of the top bar
#define HUD_BOTTOM    30    // height of the bottom bar

// --- In map coordinates (between BeginMode2D and EndMode2D) ---

// selectedGroup: its units get a yellow ring (-1 = none).
// groupDone: if not NULL, Hannibal's units whose group has acted are drawn darker.
void DrawUnits(int selectedGroup, const bool groupDone[]);
void DrawMovePreview(GroupId g, Cell destination);
void DrawGroupRange(bool range[GRID_ROWS][GRID_COLS]);   // outline of how far a group can go
void DrawChargeTarget(int enemy);
void DrawArrows(void);
void DrawPopups(void);
void DrawFormationPreview(Formation f);              // the custom one shows the deploy zone
void DrawSlots(const Slot slots[], int count, float alpha);   // units standing on formation slots
void DrawRomanPreview(RomanPlan p);                  // the Roman army in formation p, faded
void DrawDeployZone(void);                           // where custom blocks may be placed
void DrawBlockGhost(GroupId g, const Cell cells[], int count, bool valid);   // block under the mouse

// --- On screen (after EndMode2D) ---

Rectangle ChoiceButtonRect(int index, int count);   // the big buttons of a choice menu

// The block tray of the custom formation: it slides down from the top.
// slide goes from 0 (hidden above the screen) to 1 (fully down).
#define TRAY_SLIDE_TIME 0.35f                    // seconds to slide down
Rectangle TrayTileRect(int g, float slide);     // the tile of group g's block
float TrayBottom(float slide);                  // screen y where the tray ends
void DrawBlockTray(float slide, int held, const bool placed[], int hovered, const char *help);
Rectangle EndTurnButtonRect(void);
Rectangle UndoButtonRect(void);
Rectangle GroupPanelRect(void);
Rectangle GroupRowRect(int index);               // index 0..CARTHAGE_GROUP_COUNT-1
bool IsMouseOverHud(void);

void DrawBriefing(void);
// A screen with a title and `count` big buttons (the formation menu).
void DrawChoiceMenu(const char *title, const char *subtitle,
                    const char *names[], const char *descriptions[], int count, int hovered);
void DrawBanner(const char *text);
void DrawNotice(const char *text, float alpha);   // small message, top-right corner
void DrawHud(int turn, int maxTurns, const char *status, bool showButtons, bool canUndo);
void DrawGroupPanel(int selectedGroup, const bool groupDone[]);
void DrawResult(void);
void DrawUnitTooltip(int k);
void DrawDebugInfo(Cell hovered);

#endif
