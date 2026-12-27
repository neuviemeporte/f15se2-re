#ifndef F15_SE2_STTYPES
#define F15_SE2_STTYPES
/* start.exe hardware / comm-block / overlay constants. */
#include "const.h"

#define F15_SE2_START
#define OVL_HDR_CODESEG 0x18
#define OVL_HDR_FIRSTIDX 0x1c
#define OVL_HDR_SIZE1 0x1e
#define OVL_HDR_SIZE2 0x20
#define OVL_HDR_SLOTCOUNT 0x22
#define OVL_HDR_FIRSTPTR 0x24
#define SEGMENT_BDA 0x40
#define TIMEOUT_MPS 120
#define BDA_EGASW 0x88
#define TIMEOUT_ADV 180
#define BDA_CRTC 0x463
#define DOS_PRINT_STR 0x9
#define DOS_ERROR_RMDIR 0x10
#define DOS_SET_VECTOR 0x25
#define DOS_ALLOC_MEM 0x48
#define IRQ_PIT 0x8
#define INT_VIDEO 0x10
#define IRQ_KBD 0x16
#define IRQ_TIME 0x1a
#define INT_CTRL_BREAK 0x1b
#define IRQ_DOS 0x21
#define PORT_PIT_TIME0 0x40
#define PORT_PIT_CNTRL 0x43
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
#define FILE_READBUF_SIZE 0x200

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
#define PILOT_NAME_HEIGHT 8
#define MAX_PILOT_NAME_LEN 20

/* Mission generation */
#define DEFAULT_FUEL 19999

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
