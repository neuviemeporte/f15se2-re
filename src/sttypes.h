#ifndef F15_SE2_STTYPES
#define F15_SE2_STTYPES
/* Constants of start.exe. */
#include "const.h"

/* Values of missionPick, in the order of missHistorical1Names[] and missHistorical2Names[] */
#define HISTORICAL_NONE (-1) /* a generated mission */
#define HISTORICAL_SADDAMS_EYES 0
#define HISTORICAL_COMMAND_CONTROL 1
#define HISTORICAL_SCUD_BUSTING 2
#define HISTORICAL_NO_NUKES 3
#define HISTORICAL_BABY_MILK_FACTORY 4
#define HISTORICAL_STOP_THE_SPILL 5
#define HISTORICAL_BRIDGES_TO_NOWHERE 6
#define HISTORICAL_REPUBLICAN_GUARDS 7

/* "Other Areas" is the fifth row of both theater menus: in the first it opens the scenario
 * disk menu, in the second (rows start at THEATER_NORTH_CAPE) it goes back. */
#define THEATER_OTHER 4
#define THEATER_OTHER_BACK (THEATER_NORTH_CAPE + 4)

/* theaters in the base game, without the scenario disks */
#define NUM_THEATERS 4
/* highest difficulty that can be played */
#define MAX_DIFFICULTY DIFFICULTY_ACE

/* The pilot roster: how many there are, and the layout */
#define HALLFAME_SLOTS 8
#define PILOTS_PER_COLUMN 4
#define PILOT_COL_LEFT 16
#define PILOT_COL_RIGHT 160
#define PILOT_ROW_HEIGHT 44
#define PILOT_TOP_MARGIN 20
#define PILOT_ENTRY_WIDTH 143
/* FONT_NORMAL is proportional, with up to eight pixels per character. */
#define PILOT_NAME_MAX_CHAR_WIDTH 8
#define PILOT_NAME_HEIGHT 8
#define MAX_PILOT_NAME_LEN 20

/* Mission generation */
#define DEFAULT_FUEL 19999

/* Room for the objects of the map tiles, in bytes. egame has more */
#define MAX_TILE_DATA_START 3500

/* Times in timer ticks */
#define MPS_TIMEOUT 120        /* how long labs.pic stays */
#define ADV_TIMEOUT 180        /* half of how long adv.pic stays */
#define PRINTMISS_TIMESTEP 100 /* between the moves of the arm at the briefing */

/* The briefing board on the wall, where the mission menus and the briefing are written */
#define BOARD_LEFT 113
#define BOARD_WIDTH 185
#define BOARD_RIGHT (BOARD_LEFT + BOARD_WIDTH - 1)

/* Color of the descriptions on the briefing screens, normal and highlighted */
#define COLOR_BRIEF_DESC_NORMAL 7
#define COLOR_BRIEF_DESC_HL 8

#define CHAR_BELL 0x7

/* EGA DIP switch detection */
#define EGA_SWITCH_MASK 0xf
#define EGA_SWITCH_VALUE 9

#endif /* F15_SE2_STTYPES */
