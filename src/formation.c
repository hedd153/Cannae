// formation.c — where each unit stands when an army is deployed.
//
// The battlefield (48 x 32 cells): the river runs down the left side (about
// columns 3-10), the mountains down the right side (about columns 37-43), so
// the armies fight in columns 11-36. Rome deploys at the top, Hannibal below.
#include "formation.h"
#include <stdio.h>

// Add one unit of `group` on every cell of a row, from column colFrom to colTo.
static void AddLine(Slot slots[], int *count, GroupId group, int colFrom, int colTo, int row)
{
    for (int i = colFrom; i <= colTo; i++) {
        slots[*count].group = group;
        slots[*count].cell = (Cell){ i, row };
        (*count)++;
    }
}

const char *FormationName(Formation f)
{
    if (f == FORMATION_STRAIGHT) return "Straight line";
    if (f == FORMATION_CRESCENT) return "Hannibal's crescent";
    return "Your own formation";
}

const char *FormationDescription(Formation f)
{
    if (f == FORMATION_STRAIGHT)
        return "One even line: infantry in the\ncentre, cavalry on both wings.";
    if (f == FORMATION_CRESCENT)
        return "Gauls and Spaniards bulge toward\nRome, Africans wait on the wings.";
    return "Place each group's block yourself\nin the blue zone (R: rotate).";
}

int CarthageFormation(Formation f, Slot slots[])
{
    int n = 0;

    if (f == FORMATION_STRAIGHT) {
        AddLine(slots, &n, GROUP_SKIRMISHERS, 20, 28, 18);       // slingers in front
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 12, 15, 20);      // left wing, by the river
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 12, 15, 21);
        AddLine(slots, &n, GROUP_LEFT_AFRICANS, 16, 18, 20);
        AddLine(slots, &n, GROUP_LEFT_AFRICANS, 17, 18, 21);
        AddLine(slots, &n, GROUP_CENTRE, 19, 28, 20);            // centre, two ranks
        AddLine(slots, &n, GROUP_CENTRE, 19, 28, 21);
        AddLine(slots, &n, GROUP_RIGHT_AFRICANS, 29, 31, 20);
        AddLine(slots, &n, GROUP_RIGHT_AFRICANS, 29, 30, 21);
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 32, 35, 20);     // right wing, by the hills
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 32, 35, 21);
    } else if (f == FORMATION_CRESCENT) {
        // Centre: a crescent 13 columns wide (17 to 29), symmetric around column 23.
        // bulge[c] = how many rows column c is pushed toward the Romans, taken from
        // a circle: round(4 * (1 - (x/6)^2)) for x = -6 .. 6.
        static const int bulge[13] = { 0, 1, 2, 3, 4, 4, 4, 4, 4, 3, 2, 1, 0 };
        for (int c = 0; c < 13; c++) {
            int col = 17 + c;
            int front = 21 - bulge[c];
            AddLine(slots, &n, GROUP_CENTRE, col, col, front);             // the arc (13 units)
            if (c >= 3 && c <= 9)
                AddLine(slots, &n, GROUP_CENTRE, col, col, front + 1);     // 2nd rank in the middle (7)
            if (c >= 2 && c <= 10)
                AddLine(slots, &n, GROUP_SKIRMISHERS, col, col, front - 2); // slinger screen (9)
        }

        // African veterans: a deep column on each side, set back behind the tips.
        for (int row = 21; row <= 25; row++) {
            AddLine(slots, &n, GROUP_LEFT_AFRICANS, 15, 15, row);
            AddLine(slots, &n, GROUP_RIGHT_AFRICANS, 31, 31, row);
        }

        // Cavalry on both flanks.
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 10, 13, 21);
        AddLine(slots, &n, GROUP_LEFT_CAVALRY, 10, 13, 22);
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 33, 36, 21);
        AddLine(slots, &n, GROUP_RIGHT_CAVALRY, 33, 36, 22);
    }
    return n;
}

// Rome: 51 units, 45,600 men, a bit weaker than Hannibal's 50,100.
int RomanFormation(Slot slots[])
{
    int n = 0;
    AddLine(slots, &n, GROUP_VELITES, 19, 27, 10);           // light troops in front (9)
    for (int row = 5; row <= 8; row++)
        AddLine(slots, &n, GROUP_LEGIONS, 19, 27, row);      // 9 wide, 4 deep (36)
    AddLine(slots, &n, GROUP_ROMAN_CAVALRY, 14, 16, 7);      // Roman cavalry by the river (3)
    AddLine(slots, &n, GROUP_ALLIED_CAVALRY, 30, 32, 7);     // allied cavalry by the hills (3)
    return n;
}

// ================================================================ custom formation

bool InDeployZone(Cell c)
{
    return c.j >= DEPLOY_TOP && c.j <= DEPLOY_BOTTOM &&
           c.i >= DEPLOY_LEFT && c.i <= DEPLOY_RIGHT && IsPassable(c);
}

// The shape of each of Hannibal's groups, as in the straight line:
// one string per row, 'X' = a unit, '.' = empty, rows separated by '/'.
static const char *BLOCK_SHAPES[CARTHAGE_GROUP_COUNT] = {
    "XXXX/XXXX",                    // left cavalry (8)
    "XXX/.XX",                      // left Africans (5)
    "XXXXXXXXXX/XXXXXXXXXX",        // centre (20)
    "XXX/XX.",                      // right Africans (5)
    "XXXX/XXXX",                    // right cavalry (8)
    "XXXXXXXXX",                    // slingers (9)
};

int BlockCells(GroupId g, int rotation, Cell centre, Cell cells[])
{
    // Read the shape: x = column, y = row inside the block.
    int count = 0, x = 0, y = 0, width = 0;
    for (const char *p = BLOCK_SHAPES[g]; *p != '\0'; p++) {
        if (*p == '/') {
            y++;
            x = 0;
            continue;
        }
        if (*p == 'X')
            cells[count++] = (Cell){ x, y };
        x++;
        if (x > width)
            width = x;
    }
    int height = y + 1;

    // Each quarter turn clockwise: (x, y) -> (height - 1 - y, x), and width/height swap.
    for (int r = 0; r < rotation % 4; r++) {
        for (int n = 0; n < count; n++)
            cells[n] = (Cell){ height - 1 - cells[n].j, cells[n].i };
        int swap = width;
        width = height;
        height = swap;
    }

    // Centre the block on `centre`.
    for (int n = 0; n < count; n++) {
        cells[n].i += centre.i - width / 2;
        cells[n].j += centre.j - height / 2;
    }
    return count;
}

void CheckFormation(const char *name, const Slot slots[], int count)
{
    for (int a = 0; a < count; a++) {
        if (!IsPassable(slots[a].cell))
            printf("WARNING: %s: slot %d (%d, %d) is not passable\n",
                   name, a, slots[a].cell.i, slots[a].cell.j);
        for (int b = a + 1; b < count; b++)
            if (slots[a].cell.i == slots[b].cell.i && slots[a].cell.j == slots[b].cell.j)
                printf("WARNING: %s: slots %d and %d share cell (%d, %d)\n",
                       name, a, b, slots[a].cell.i, slots[a].cell.j);
    }
}
