#ifndef F15_SE2_CONST
#define F15_SE2_CONST

#define INT_VIDEO 0x10

#define DOS_ERROR_RMDIR 0x10

/* Values of Game.theater, in the order of worldFiles[] and theaterFiles[]. */
#define THEATER_LIBYA 0
#define THEATER_PERSIAN_GULF 1
#define THEATER_VIETNAM 2
#define THEATER_MIDDLE_EAST 3
#define THEATER_NORTH_CAPE 4 /* first of the four that come on scenario disks */
#define THEATER_CENTRAL_EUROPE 5
#define THEATER_DESERT_STORM 6
#define THEATER_NORTH_ATLANTIC 7

/* Values of Game.difficulty, in the order of missDiffLevels[]. */
#define DIFFICULTY_ROOKIE 0
#define DIFFICULTY_PILOT 1
#define DIFFICULTY_VETERAN 2
#define DIFFICULTY_ACE 3
#define DIFFICULTY_DEMO 4 /* egame plays it as DIFFICULTY_VETERAN on autopilot */

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 200
#define SCREEN_MAXX (SCREEN_WIDTH - 1)
#define SCREEN_MAXY (SCREEN_HEIGHT - 1)

#define FILENAME_LENGTH 13 // 8 + . + 3 + NULL

#define KEYCODE_ENTER 0xd
#define KEYCODE_ESC 0x1b
#define KEYCODE_UPARROW 0x4800
#define KEYCODE_LEFTARROW 0x4b00
#define KEYCODE_RIGHTARROW 0x4d00
#define KEYCODE_DNARROW 0x5000
#define KEYCODE_ALTQ 0x1000
#define KEYCODE_BACKSPACE 0x8
#define KEYCODE_CTRLX 0x18

/* joystick axis values */
#define JOY_CENTER 128
#define JOY_DEADZONE_LO 78
#define JOY_DEADZONE_HI 178

/* graphics mode numbers from driver function 3f */
#define GFX_MODE_MDA 1
#define GFX_MODE_EGA 2
#define GFX_MODE_VGA 3

/* font indices */
#define FONT_NORMAL 1
#define FONT_TINY 3
#define FONT_SMALL 4

/* How text is drawn, textMode of struct PageDesc. The last two are the same as
 * TEXTMODE_TRANSPARENT, except on CGA. */
#define TEXTMODE_TRANSPARENT 0
#define TEXTMODE_OPAQUE 1     /* on a background of bgColor */
#define TEXTMODE_VIEW 2       /* CGA: opaque down to row 120 */
#define TEXTMODE_OPAQUE_CGA 4 /* CGA: opaque */

#define WORLD_COORD_SHIFT 5 /* world = map << 5; altitudes are in world units too */

/* bearing constants (binary angle measurement) */
#define BEARING_NORTH 0x0000
#define BEARING_EAST 0x4000
#define BEARING_SOUTH 0x8000
#define BEARING_WEST 0xC000

/* color indices */
#define COLOR_BLACK 0
#define COLOR_BLUE 1
#define COLOR_GREEN 2
#define COLOR_CYAN 3
#define COLOR_RED 4
#define COLOR_LIGHTGRAY 7
#define COLOR_DARKGRAY 8
#define COLOR_LIGHTBLUE 9
#define COLOR_LIGHTGREEN 0xa
#define COLOR_LIGHTCYAN 0xb
#define COLOR_LIGHTRED 0xc
#define COLOR_FLAMING 0xd
#define COLOR_YELLOW 0xe
#define COLOR_WHITE 0xf

/* A character with this bit changes the color of the text after it to the other 7 bits */
#define TEXT_COLOR_CODE 0x80
/* the same as strings */
#define TEXT_BLACK "\x80"
#define TEXT_RED "\x84"
#define TEXT_LIGHTRED "\x8c"
#define TEXT_PANEL_TITLE "\x8d" /* COLOR_PANEL_TITLE of end */

#define WORLD_BUFSZ 750 /* the texts of a .wld file */
#define PLACE_NAME_COUNT 100

#define SIGNATURE_3DG 0x3232
#define SIGNATURE_3DT 0x3131
#define SIGNATURE_3D3 0x3333
#define MAX_TILE_DATA 4000

#endif /* F15_SE2_CONST */
