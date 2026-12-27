#ifndef F15_SE2_ENDTYPES
#define F15_SE2_ENDTYPES
/* Shared debrief types and constants (not owned by a single translation unit). */
#include "inttype.h"
#include "struct.h"
#include "sassert.h"

/* Map coordinate conversion divisors */
#define MAP_SCALE_X 0x92 /* horizontal: (coord << 7) / 0x92 */
#define MAP_SCALE_Y 0xC3 /* vertical:   (coord << 7) / 0xC3 */

/* Unit ID / slot index mask */
#define UNIT_ID_MASK 0x7F

/* Popup overlay dimensions (pixels) */
#define POPUP_WIDTH 48
#define POPUP_HEIGHT 40
#define POPUP_SAVE_Y 150 /* Y offset for popup save area */

/* The pictures for the popup in dbicons.spr, six in a row. The places in between are empty. */
#define POPUP_PIC_RADAR_DESTROYED 0
#define POPUP_PIC_PLANE_SHOT_DOWN 1
#define POPUP_PIC_EXPLOSION 2
#define POPUP_PIC_HIT_BY_MISSILE 3
#define POPUP_PIC_LANDING 7
#define POPUP_PIC_TAKEOFF 8
#define POPUP_PIC_REARMING 10
#define POPUP_PIC_CAPTURED 11
#define POPUP_PIC_EJECTED 13
#define POPUP_PIC_CRASHED 14
#define POPUP_PIC_SHIP_DESTROYED 15

/* VGA double-buffer size in paragraphs */
#define VGA_BUF_SIZE 15500

/* Color of the titles in the panel */
#define COLOR_PANEL_TITLE 13

/* Color of a menu item that isn't selected. The selected one is COLOR_LIGHTBLUE */
#define COLOR_MENU_NORMAL 6

/* Max record count sentinel for drawFlightPath */
#define ALL_RECORDS 9999

/* calcMissionScore: compute score for all events */
#define SCORE_ALL_EVENTS 0x100

typedef uint16 MenuItemFlags;

#define MENUITEM_TYPE_MASK 0x0007    // 0b0000000000000111
#define MENUITEM_TYPE_EXIT 0x0007    // "Exit Debriefing"; the other item has type 0
#define MENUITEM_SELECTABLE 0x0008   // 0b0000000000001000
#define MENUITEM_ENABLED 0x0100      // 0b0000000100000000
#define MENUITEM_HAS_SPRITE 0x0800   // 0b0000100000000000
#define MENUITEM_SPRITE_BLINK 0x1000 // 0b0001000000000000

/* Values of MenuItem.state */
#define MENUSTATE_NORMAL 0
#define MENUSTATE_HIGHLIGHTED 1
#define MENUSTATE_INITIAL 2 /* initMenu() starts on this item, and highlights it */
#define MENUSTATE_KEEP 3    /* initMenu() doesn't reset it; nothing sets this */

#pragma pack(1)
typedef struct MenuItem {
    int16 hitX1; /* 0x00 */
    int16 hitY1; /* 0x02 */
    int16 hitX2; /* 0x04 */
    int16 hitY2; /* 0x06 */

    int16 colorX1;       /* 0x08 */
    int16 colorY1;       /* 0x0a */
    int16 colorX2;       /* 0x0c */
    int16 colorY2;       /* 0x0e */
    int16 colorTableIdx; /* 0x10 */
    int16 colorPair;     /* 0x12 */

    /* Nothing reads the label fields. The first looks like a rectangle (x1, y1, x2, y2) and a color. */
    int16 labelData1[5];               /* 0x14-0x1D */
    struct PageDesc *pagePtr;          /* 0x1E */
    int16 labelData2[4];               /* 0x20-0x27 */
    struct SpriteParams *spriteNormal; /* 0x28 */
    struct SpriteParams *spriteBlink;  /* 0x2A */

    int16 groupId;       /* 0x2c: items sharing a groupId blink together */
    int16 state;         /* 0x2e: MENUSTATE_* */
    MenuItemFlags flags; /* 0x30 */
} MenuItem;
#pragma pack()
STATIC_ASSERT(sizeof(struct MenuItem) == 44 + 3 * sizeof(void *));

/* How far a key press moves the cursor, and the area it stays in */
#pragma pack(1)
struct CursorBounds {
    int16 stepX, stepY; /* 0x00 */
    int16 minX, maxX;   /* 0x04 */
    int16 minY, maxY;   /* 0x08 */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct CursorBounds) == 12);

#endif /* F15_SE2_ENDTYPES */
