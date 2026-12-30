#ifndef COMM_H
#define COMM_H

#include "const.h"
#include "inttype.h"
#include "sassert.h"

/* the communication structure used for exchanging data between the parts of the game has 320 paragraphs, 5120 bytes, 0x1400 */
#define COMM_SIZE_PARA 320
#define COMM_MCB_OFFSET_MAGIC1 0xc /* magic values written into COMM's MCB by f15.com, later checked by egame.exe */
#define COMM_MCB_OFFSET_MAGIC2 0xe
#define COMM_MCB_VALUE_MAGIC 0x3b9aca01
#define COMM_MCB_VALUE_MAGIC1 0xca01
#define COMM_MCB_VALUE_MAGIC2 0x3b9a

#pragma pack(1)
struct GameComm {
    char gfxOvlName[FILENAME_LENGTH];
    char sndOvlName[FILENAME_LENGTH];
    uint16 gfxOvlAddr;
    uint16 sndOvlAddr;
    uint16 miscOvlAddr;
    int16 gfxInitResult;
    int16 startDone;             /* set to 1 when start finishes pilot/mission selection */
    int16 setupMono;             /* set to 1 when hercules? */
    int16 landingType;           /* LANDING_*. The setup program sets it to 1 when it is done */
    int16 missionOutcome;        /* OUTCOME_* */
    int16 setup2;                /* unknown purpose */
    int16 enemyMissilesLaunched; /* counted by egame, nothing reads it */
    int16 unk4;                  /* not used by start, egame or end */
    int16 trainingFlag;          /* nonzero for a training mission. The setup program leaves the letter of the gfx driver here */
    int16 setupDetail;           /* 3 == max, default 0xffff */
    int16 bombDamage;            /* egame writes mission bomb-damage result here for the debrief */
    int16 gunHits;               /* egame writes mission gun-hit count here for the debrief */
    uint16 weaponType[4];        /* weapon type indices into playerWeapons[] (0=Sidewinder,1=AMRAAM,etc) */
    int16 weaponCount[4];        /* weapon quantities per slot. After the flight see WEAPONCOUNT_* */
    uint8 joyData[20];           /* joystick-related data from su.exe */
    uint8 pad2[20];
    int16 setupT; /* when /T on cmdline present */
    int16 setupUseJoy;
    uint16 mapX;       /* egame writes the final map X of the player here for the debrief */
    uint16 mapY;       /* and the final map Y */
    uint16 gfxModeNum; /* GFX_MODE_* */
    uint16 worldBuf;
};
#pragma pack()
STATIC_ASSERT(sizeof(struct GameComm) == 124);

/* What egame leaves in weaponCount after the flight */
#define WEAPONCOUNT_THREAT_RATING 0 /* how dangerous the enemy was, for the score */
#define WEAPONCOUNT_LOADS 1         /* 1 plus the number of resupplies. end counts the events instead */

/* Values of landingType. egame starts with LANDING_CRASHED and changes it when the player ejects or lands. */
#define LANDING_CRASHED 1
#define LANDING_EJECTED 2
#define LANDING_SAFE 3

/* Values of missionOutcome, from finalizeMission(). end only checks for OUTCOME_SURVIVED. */
#define OUTCOME_SURVIVED 0       /* landed at a base, or came down by parachute */
#define OUTCOME_CRASHED 1        /* flew into the ground, or quit */
#define OUTCOME_COLLISION 2      /* flew into an object */
#define OUTCOME_CRASH_LANDING 5  /* touched down too hard, banked or with the gear up */
#define OUTCOME_EJECTION_FATAL 6 /* ejected with too much speed, roll and pitch */

/* the communication structure contains a buffer at offset 0x120, whose contents seem to have some different purpose than config values */
#define COMM_BUFFER_OFFSET 0x120
#define COMM_GAMEDATA_OFFSET 0x120e

#pragma pack(1)
struct Game {
    uint16 pilotIdx;
    char pilotName[22];
    uint8 pad1[8];
    uint16 rank;
    uint16 medals;
    uint8 pad5[10];
    uint16 bestScore;    /* of a single mission */
    uint16 timesEjected; /* and survived. The third time ends the career */
    int32 totalScore;
    uint8 pad2[2];
    uint16 theater;
    int16 isCampaignMission;
    uint16 missionReady;
    int16 difficulty;
    /* egame always sets this to 1, so its code for 0 and 2 never runs.
     * 0: no turbulence, and most crashes into the ground or on landing are not fatal.
     * 2: stalls drop the nose faster, brakes are weaker, no automatic pull-up near the ground. */
    uint16 flightRealism;
    int16 rand;
    int16 missionScore; /* of the last mission, 0 for training. If not 0 the pilot can move up in the hall of fame */
    uint8 pad4[8];
    int16 careerState; /* CAREER_* */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct Game) == 80);

/* Values of careerState */
#define CAREER_ACTIVE 0
#define CAREER_DESK_JOB 1 /* ejected too often */
#define CAREER_DEAD 2

/* Exit codes of start and end when the game goes on. f15 stops at any other. */
#define EXIT_MENU 12
#define EXIT_DEBRIEF 0x23

#endif /* COMM_H */
