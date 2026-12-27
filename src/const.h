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
/* "Other Areas" is the fifth row of both theater menus: in the first it opens the scenario
 * disk menu, in the second (rows start at THEATER_NORTH_CAPE) it goes back. */
#define THEATER_OTHER 4
#define THEATER_OTHER_BACK (THEATER_NORTH_CAPE + 4)

/* Values of Game.difficulty, in the order of missDiffLevels[]. */
#define DIFFICULTY_ROOKIE 0
#define DIFFICULTY_PILOT 1
#define DIFFICULTY_VETERAN 2
#define DIFFICULTY_ACE 3
#define DIFFICULTY_DEMO 4 /* egame plays it as DIFFICULTY_VETERAN on autopilot */
#define HALLFAME_SLOTS 8

#define MPS_TIMEOUT 120
#define ADV_TIMEOUT 180
#define PRINTMISS_TIMESTEP 100

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 200

// briefing screen description text color, normal and highlighted
#define COLOR_BRIEF_DESC_NORMAL 7
#define COLOR_BRIEF_DESC_HL 8

#define FILENAME_LENGTH 13 // 8 + . + 3 + NULL

#define KEYCODE_ENTER 0xd
#define KEYCODE_ESC 0x1b
#define KEYCODE_UPARROW 0x4800
#define KEYCODE_LEFTARROW 0x4b00
#define KEYCODE_RIGHTARROW 0x4d00
#define KEYCODE_DNARROW 0x5000

#define CHAR_BELL 0x7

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

/* EGA DIP switch detection */
#define EGA_SWITCH_MASK 0xf
#define EGA_SWITCH_VALUE 9

/* font indices */
#define FONT_NORMAL 1
#define FONT_SMALL 4

/* How text is drawn, textMode of struct PageDesc. The last two are the same as
 * TEXTMODE_TRANSPARENT, except on CGA. */
#define TEXTMODE_TRANSPARENT 0
#define TEXTMODE_OPAQUE 1     /* on a background of bgColor */
#define TEXTMODE_VIEW 2       /* CGA: opaque down to row 120 */
#define TEXTMODE_OPAQUE_CGA 4 /* CGA: opaque */

/* theaters in the base game, without the scenario disks */
#define NUM_THEATERS 4
/* highest difficulty that can be played */
#define MAX_DIFFICULTY DIFFICULTY_ACE

/* pilot roster layout */
#define PILOTS_PER_COLUMN 4
#define PILOT_COL_LEFT 16
#define PILOT_COL_RIGHT 160
#define PILOT_ROW_HEIGHT 44
#define PILOT_TOP_MARGIN 20
#define PILOT_ENTRY_WIDTH 143
#define PILOT_NAME_HEIGHT 8
#define MAX_PILOT_NAME_LEN 20

/* mission/world generation */
#define FIRST_REAL_ITEM 3
#define WORLD_COORD_SHIFT 5
#define DEFAULT_FUEL 19999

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
#define COLOR_LIGHTGREEN 0xa
#define COLOR_LIGHTCYAN 0xb
#define COLOR_LIGHTRED 0xc
#define COLOR_FLAMING 0xd
#define COLOR_YELLOW 0xe
#define COLOR_WHITE 0xf

#define WORLD_BUFSZ 750 // 750
#define GRID_MAGIC 0x3232
#define TERRAIN_MAGIC 0x3131

#define SIGNATURE_3DG 0x3232
#define SIGNATURE_3DT 0x3131
#define SIGNATURE_3D3 0x3333
#define MAX_TILE_DATA 4000

#endif /* F15_SE2_CONST */
