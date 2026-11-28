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
void DrawFormationPreview(Formation f);

// --- On screen (after EndMode2D) ---

Rectangle ChoiceButtonRect(int index);            // the two big buttons of a choice menu
Rectangle EndTurnButtonRect(void);
Rectangle UndoButtonRect(void);
Rectangle GroupPanelRect(void);
Rectangle GroupRowRect(int index);               // index 0..CARTHAGE_GROUP_COUNT-1
Rectangle OrderMenuRect(Vector2 menuPos);
Rectangle OrderButtonRect(Vector2 menuPos, Order o);
bool IsMouseOverHud(void);

void DrawBriefing(void);
// A screen with a title and two big buttons (difficulty, formation).
void DrawChoiceMenu(const char *title, const char *subtitle,
                    const char *names[2], const char *descriptions[2], int hovered);
void DrawBanner(const char *text);
void DrawNotice(const char *text, float alpha);   // small message, top-right corner
void DrawHud(int turn, int maxTurns, const char *status, bool showButtons, bool canUndo);
void DrawGroupPanel(int selectedGroup, const bool groupDone[]);
void DrawOrderMenu(Vector2 menuPos, GroupId g, bool done);
void DrawResult(void);
void DrawUnitTooltip(int k);
void DrawDebugInfo(Cell hovered);

#endif
