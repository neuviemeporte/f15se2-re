#ifndef STRUCT_H
#define STRUCT_H

#include "inttype.h"
#include "sassert.h"

struct JoyAxes {
    uint8 x, y;
};
STATIC_ASSERT(sizeof(struct JoyAxes) == 2);

/* Bits in Aircraft.flags. The .wld files set IN_USE, AWACS, PATROL and ESCORT.
 * Nothing sets the UNUSED one. */
#define AIRCRAFTF_IN_USE 0x01            /* slot takes part in the mission */
#define AIRCRAFTF_PRESENT 0x02           /* in the world, flying or parked */
#define AIRCRAFTF_RETURNING 0x04         /* heading for its base to land */
#define AIRCRAFTF_TRACKING 0x08          /* its radar has the player in range */
#define AIRCRAFTF_NEAR_MISS 0x10         /* missile or gunfire close by; cleared every frame */
#define AIRCRAFTF_SHOT_DOWN 0x20         /* falling */
#define AIRCRAFTF_AWACS 0x40             /* only set on the IL-76: keeps to its route, reacts only to a fresh alert */
#define AIRCRAFTF_PATROL 0x80            /* out from the start of the mission, replaced without an alert */
#define AIRCRAFTF_ESCORT 0x100           /* keeps formation with escortAircraftSlot */
#define AIRCRAFTF_APPROACH 0x200         /* reached the approach point, now flying to the runway */
#define AIRCRAFTF_TAKEOFF 0x400          /* taking off and climbing out */
#define AIRCRAFTF_UNUSED_COUNTED 0x800   /* a kill counts down enemyAirTotal */
#define AIRCRAFTF_LANDED 0x1000          /* on the runway, slowing down */
#define AIRCRAFTF_PULL_UP 0x2000         /* touching a 3D object, so it climbs */
#define AIRCRAFTF_DETECTED_PLAYER 0x4000 /* its radar has locked on to the player at least once */
/* what is left when an aircraft lands or crashes and its slot is freed for the next one */
#define AIRCRAFTF_PERSISTENT (AIRCRAFTF_IN_USE | AIRCRAFTF_AWACS | AIRCRAFTF_PATROL | AIRCRAFTF_ESCORT)

/* Aircraft: an aircraft of the mission. start reads them from the .wld file and places the ones that are out from the
 * start, and egame and end get them with the rest of the world. */
#pragma pack(1)
struct Aircraft {
    int16 destIdx;      /* +0x00 where it is flying to, or its base: index into targetObjectTable */
    uint16 mapX;        /* +0x02 map X coord (worldX = mapX << 5) */
    uint16 mapY;        /* +0x04 map Y coord (worldY = mapY << 5) */
    int16 alt;          /* +0x06 altitude */
    int32 worldX;       /* +0x08 world X position, moved every frame */
    int32 worldY;       /* +0x0C world Y position */
    int16 heading;      /* +0x10 yaw */
    int16 pitch;        /* +0x12 */
    int16 bank;         /* +0x14 roll */
    int16 spec;         /* +0x16 index into aircraftTypes */
    uint16 flags;       /* +0x18 AIRCRAFTF_* */
    int16 speed;        /* +0x1A */
    int16 fuel;         /* +0x1C frames until it has to return to a base */
    int16 weaponType;   /* +0x1E index into weaponSpecs[] of its missile, from the .wld file */
    int16 terrainColor; /* +0x20 color of the map below it */
    int16 lockLevel;    /* +0x22 how far its radar has locked on to the player (0..ALERT_MAX), fires above ALERT_FIRE */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct Aircraft) == 36);

/* The last aircraft in mapPlaneList belong to the base the player can land at: two parked and two flying */
#define LANDING_BASE_AIRCRAFT 4

/* In maneuverTable, instead of how far to bank */
#define MANEUVER_LOOP_UP 0x100   /* pull up past the vertical */
#define MANEUVER_LOOP_DOWN 0x200 /* dive past the vertical */

/* Bits in MapTarget.flags. The .wld files hold all but TRACKING and DESTROYED, which egame sets in flight.
 * Nothing reads the first two UNUSED ones, which egame sets as well, and nothing sets the third. */
#define TARGETF_AIRFIELD 0x01  /* has a runway: airbase or airstrip */
#define TARGETF_BOAT 0x08      /* patrol or missile boat; anti-ship missiles need it */
#define TARGETF_NEUTRAL 0x100  /* neutral country: can land here, its radar raises no alert */
#define TARGETF_CARRIER 0x200  /* aircraft carrier */
#define TARGETF_FRIENDLY 0x400 /* friendly country: can land here */
#define TARGETF_AIRSTRIP 0x800 /* bare airstrip: not used as a base, no rearming */
#define TARGETF_TRACKING 0x10  /* the site's radar has the player in range */
#define TARGETF_DESTROYED 0x80
#define TARGETF_UNUSED_SWEEP 0x02     /* the site has swept its radar */
#define TARGETF_UNUSED_REACHED 0x04   /* a sweep has reached the player */
#define TARGETF_UNUSED_COUNTED 0x1000 /* its destruction counts down enemyGroundTargetTotals */

/* MapTarget: a ground site, base or ship. start reads them from the .wld file, and egame and end get them with the
 * rest of the world. */
#pragma pack(1)
struct MapTarget {
    int16 placeIdx;   /* +0x00 placeNames index of the place it is at ("SA-5 at <place>") */
    uint16 mapX;      /* +0x02 map X coord (worldX = mapX << 5) */
    uint16 mapY;      /* +0x04 map Y coord (worldY = mapY << 5) */
    int16 threatType; /* +0x06 index into threatTypes and weaponSpecs[] of its radar and missile; 0 = none */
    int16 flags;      /* +0x08 TARGETF_* */
    /* 0 in the .wld files. No hostile airfield in them has a radar, so the two uses don't get in each other's way */
    union {
        struct {
            int16 aircraftType;  /* aircraftTypes index of what takes off from here */
            int16 aircraftCount; /* set by start, which only uses it to see if the airfield is taken */
        } airfield;
        struct {
            int16 alertLevel; /* how alert the radar site is (0..ALERT_MAX), fires above ALERT_FIRE */
            int16 timer;      /* countdown to its next radar sweep */
        } radar;
    } use;           /* +0x0A */
    int16 objectIdx; /* +0x0E & OBJECT_ID_MASK: index into placeNames, objTargetKind and unitSideTable; the whole is its 3D shape */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct MapTarget) == 16);

/* The first target that comes from the .wld file. Start puts the primary and secondary target in 1 and 2 when they are
 * at a place that isn't in the list yet. */
#define FIRST_REAL_ITEM 3

#define CARRIER_DECK_ALTITUDE 128

#define OBJECT_KIND_COUNT 100
/* The index into placeNames, objTargetKind, unitSideTable and regionShapeOffsets, without the flags that
 * MapTarget.objectIdx and TileSceneObject.shape have in the other bits */
#define OBJECT_ID_MASK 0x7f
/* In the shape ids that egame draws, such as MapTarget.objectIdx: a model of the region, regionShapeOffsets[].
 * Without it the id is the number of a model in 15FLT.3D3. */
#define SHAPEF_REGION 0x100

/* Parts of unitSideTable[]. 0x20 is set for airbases, bridges, camps and most ships, but nothing reads it. */
#define UNITSIDE_KIND_MASK 0x0f /* TARGETKIND_*, the column of targetCompatTable */
#define UNITSIDE_PAVED 0x10     /* stands on gray ground in the target view */
#define UNITSIDE_FRIENDLY 0x40
#define UNITSIDE_RESTRICTED 0x80 /* airbases, industry, bridges, villages: no target if difficultyTier < 2, which it never is */

/* Kinds of targets, the values under UNITSIDE_KIND_MASK. Named after what the .wld files use them for. The code only
 * checks for the three that are on water. */
#define TARGETKIND_HANGAR 0
#define TARGETKIND_RUNWAY 1   /* airbases and airstrips, also a few bridges */
#define TARGETKIND_AIRPLANE 2 /* parked */
#define TARGETKIND_BUILDING 3
#define TARGETKIND_BRIDGE 4
#define TARGETKIND_HARDENED 5 /* headquarters, tanks, nuclear plants */
#define TARGETKIND_DEPOT 6
#define TARGETKIND_MISSILE 7 /* SAM and Scud launchers */
#define TARGETKIND_RADAR 8
#define TARGETKIND_OIL_RIG 9
#define TARGETKIND_INDUSTRY 10 /* tank farms, refineries, weapons plants */
#define TARGETKIND_SUB_PEN 11
#define TARGETKIND_SHIP 12
#define TARGETKIND_COUNT 13

/* The map is a square of MAP_SIZE, with Y going down. In the world, which is WORLD_COORD_SHIFT bits finer, Y goes up. */
#define MAP_SIZE 0x8000
#define WORLD_SIZE 0x100000 /* MAP_SIZE << WORLD_COORD_SHIFT */

#define MAP_GRID_SIZE 16
#define MAP_CELL_COUNT (MAP_GRID_SIZE * MAP_GRID_SIZE)
#define MAP_CELL_SHIFT 11 /* from a map coordinate to a cell of mapCellSides */

/* Parts of mapCellSides[][]. The side is 0 for the enemy's land, 1 for a neutral country, 2 for the sea and 3 for a
 * friendly country. Nothing reads 0x04 and 0x08. */
#define MAPCELL_SIDE_MASK 0x03
#define MAPCELL_NO_TARGETS 0x01 /* the bit that a neutral and a friendly country have in common */
#define MAPCELL_UNUSED 0x10     /* start clears it at random, less often the higher the difficulty; nothing else reads it */

/* Values of Target.missionType, all but MISSION_NONE from missionTable.
 * start and end take MISSION_PHOTOGRAPH as a day mission and MISSION_LANDING as a night mission, egame picks day or
 * night at random.
 * 5 to 8 are missions at an airbase. 6 and 8 also set the type of the first aircraft: a Tu-95 for 6, and a
 * Tu-95, IL-76 or MiG-29 for 8. When the primary target has one of these four types, egame removes the first
 * aircraft for good once it has landed.
 * Nothing in the three programs tells 5 to 8 apart, and no text describes them, so what each one stood for is
 * not known. */
#define MISSION_NONE 0 /* no mission found for the target yet */
#define MISSION_PHOTOGRAPH 1
#define MISSION_DESTROY 2
#define MISSION_SUPPLY_DROP 3
#define MISSION_LANDING 4
#define MISSION_AIRBASE_5 5
#define MISSION_AIRBASE_6 6
#define MISSION_AIRBASE_7 7
#define MISSION_AIRBASE_8 8

/* Target: a target of the mission, targetData[0] is the primary and targetData[1] the secondary.
 * generateMission() in start fills them in, and egame and end get them with the rest of the world. */
#pragma pack(1)
struct Target {
    int16 missionType; /* MISSION_* */
    int16 targetIdx;   /* target index into targetObjectTable[] */
    int16 baseIdx;     /* takeoff base (primary) or landing base (secondary) index */
    int16 missionCode; /* 0x10: the primary waypoint is only roughly at the target; high byte: model in photo.3d3, 0 = none */
    int16 missionNum;  /* index into missionTable; egame and end only use the sum of both, for the time of day */
    char coord[6];     /* grid reference string (e.g. "A3B2") */
    int16 distance;    /* distance metric */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct Target) == 18);

/* A mission that a kind of target can have, see missionTable in start.exe. */
#pragma pack(1)
struct MissionTableEntry {
    int16 theaterMask; /* nothing reads it, probably the theaters it is for */
    int16 tensionMask; /* nothing reads it, probably the levels of tension it is for */
    int16 missionType; /* MISSION_* */
    int16 objectKind;  /* must match objTargetKind[target.objectIdx] */
    int16 missionCode; /* the low byte of Target.missionCode */
    int16 special;     /* > 0: high byte of the target's missionCode, < 0: type of the first aircraft of mapPlaneList */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct MissionTableEntry) == 12);

#pragma pack(1)
struct UnitTypeRemap {
    int16 upgrade;
    int16 downgrade;
};
#pragma pack()
STATIC_ASSERT(sizeof(struct UnitTypeRemap) == 4);

#define PILOT_NAME_SIZE 22

#pragma pack(1)
struct Pilot {
    char name[PILOT_NAME_SIZE]; /* +0x00 */
    int32 totalScore;           /* +0x16 */
    uint16 bestScore;           /* +0x1A */
    uint8 rank;                 /* +0x1C bits 0-3: rank, bits 6-7: number of ejections */
    uint8 medals;               /* +0x1D bits 0-4: earned medals, bits 5-6: PILOT_* */
    uint8 theater;              /* +0x1E */
    uint8 difficulty;           /* +0x1F */
};
#pragma pack()
/* How the career ended, in Pilot.medals. They are shown like medals. */
#define PILOT_DEAD 0x20
#define PILOT_DESK_JOB 0x40
#define PILOT_CAREER_OVER (PILOT_DEAD | PILOT_DESK_JOB)
/* also the size of a record in the hall of fame file */
STATIC_ASSERT(sizeof(struct Pilot) == 32);

/* Slots of projectiles[]: the enemy's missiles come first, the rest are the player's */
#define PROJECTILE_ENEMY_COUNT 8
#define PROJECTILE_COUNT 12

/* Projectile: a guided weapon in flight, see projectiles[]. fireWeapon() claims a slot whose
 * ttl == 0 and seeds the position and attitude, which are then updated every frame; ttl
 * counts down the flight time. */
struct Projectile {
    uint16 mapX;      /* +0x00 map X coord */
    uint16 mapY;      /* +0x02 map Y coord */
    int16 alt;        /* +0x04 altitude (render target) */
    int16 speed;      /* +0x06 speed/range term */
    int16 heading;    /* +0x08 yaw */
    int16 pitch;      /* +0x0A */
    int16 bank;       /* +0x0C roll */
    int16 ttl;        /* +0x0E flight-time countdown (0 = free slot) */
    int16 specIdx;    /* +0x10 weapon/threat spec index into weaponSpecs[] */
    int16 weaponIdx;  /* +0x12 index into playerWeapons[] (player-fired) */
    int16 targetLock; /* +0x14 tracked target id (-1 = none) */
    int16 targetRef;  /* +0x16 ground threat: >0 targetObjectTable index / <0 -mapPlaneList index; player missile: loft angle */
};
STATIC_ASSERT(sizeof(struct Projectile) == 24);

/* BulletTrack: a 3D moving point (player gun rounds + threat shots) tracked for HUD
 * projection. 20-entry table, stride 12. Each frame the position is advanced by the
 * velocity (updateBulletsAndFire) and projected to the HUD (projectWorldToHud). */
#pragma pack(1)
struct BulletTrack {
    int16 mapX; /* +0x00 map X coord */
    int16 mapY; /* +0x02 map Y coord */
    int16 alt;  /* +0x04 altitude */
    int16 velX; /* +0x06 velocity X */
    int16 velY; /* +0x08 velocity Y */
    int16 velZ; /* +0x0A velocity Z */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct BulletTrack) == 12);

/* Parts of ReplayEvent.type */
#define STATUS_TYPE_MASK 0x3F     /* lower 6 bits: EVENT_* */
#define STATUS_PRIMARY_HIT 0x80   /* primary target was hit */
#define STATUS_SECONDARY_HIT 0x40 /* secondary target was hit */

/* Event types, and what ReplayEvent.arg is for them */
#define EVENT_TARGET_DESTROYED 1          /* targetObjectTable index */
#define EVENT_OBJECT_DESTROYED 2          /* placeNames index */
#define EVENT_AIRCRAFT_SHOT_DOWN 3        /* aircraftTypes index, and EVENT_ARG_DETECTED_PLAYER */
#define EVENT_HIT_BY_MISSILE 5            /* weaponSpecs index */
#define EVENT_MISSION_START_END 8         /* the first one is the start, the other the end */
#define EVENT_TIMESTAMP 9                 /* logged at regular intervals, for the flight path */
#define EVENT_RESUPPLIED 10               /* targetObjectTable index of the base */
#define EVENT_DELIVERY_DONE 11            /* target of a supply drop or landing mission done; end ignores it */
#define EVENT_UNARMED_TARGET_DESTROYED 12 /* targetObjectTable index; the target had no radar or missiles */

/* Set in the arg of EVENT_AIRCRAFT_SHOT_DOWN if the aircraft had AIRCRAFTF_DETECTED_PLAYER. end masks it off. */
#define EVENT_ARG_DETECTED_PLAYER 0x80

/* ReplayEvent: one entry in the flight log. egame.exe writes it (logMissionEvent)
 * and end.exe shows it. The bytes are signed, although the map cells go up to 255. */
#pragma pack(1)
struct ReplayEvent {
    int16 tick;    /* +0x00 when it happened (missionFrameTick) */
    int8 mapCellX; /* +0x02 the player's map X >> 7 */
    int8 mapCellY; /* +0x03 the player's map Y >> 7 */
    int8 type;     /* +0x04 EVENT_* (0 = end of the log) and STATUS_*_HIT */
    int8 arg;      /* +0x05 type-specific argument */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct ReplayEvent) == 6);

/* Particle: one short-lived world effect marker (smoke-trail puff, weapon-hit
 * spark, or flight marker) in the particles[8] ring. mapX/mapY are map
 * coordinates; alt rises (+0x0A/frame) while mapY drifts by alt>>9, and spin
 * is an orientation angle whose high byte advances each frame (passed where
 * drawWorldObject() takes its pitch argument). 8-byte record, stride 8. */
struct Particle {
    uint16 mapX;
    uint16 mapY;
    int16 alt;
    int16 spin;
};

struct TileSceneObject; /* defined below; TileObject holds a pointer to one */

/* TileObject: nearest-tile-object record returned by findNearestTileObject().
 * The same record is the scratch block replaceTileObject() walks: it reads the
 * entry pointer at +0x0C, copies the 8-byte tile-entry tail (+0x0E..+0x15)
 * into addedTileList, and writes shapeOff/flag at +0x12/+0x14. */
#pragma pack(1)
struct TileObject {
    int16 id;                      /* +0x00 object/shape id */
    int16 dist;                    /* +0x02 distance metric */
    int32 x;                       /* +0x04 world X */
    int32 y;                       /* +0x08 world Y */
    struct TileSceneObject *entry; /* +0x0C nearest matrix entry */
    uint8 lod;                     /* +0x0E LOD level */
    uint8 subIndex;                /* +0x0F sub-object index */
    uint8 tileX;                   /* +0x10 tile column */
    uint8 tileY;                   /* +0x11 tile row */
    int16 shapeOff;                /* +0x12 shape-data offset (replaceTileObject arg) */
    uint8 flag;                    /* +0x14 entry flag (replaceTileObject arg) */
    uint8 pad15;                   /* +0x15 trailing scratch byte (part of the 8-byte tail) */
};
#pragma pack()
/* 20 fixed bytes + a near pointer (2 in DOS, wider in the 64-bit lint). */
STATIC_ASSERT(sizeof(struct TileObject) == 20 + sizeof(void *));

/* Neighbour-sampling tables used by findNearestTileObject()/projectModelEdges()
 * to scan the 3x3 grid of tiles around a position. The three arrays are laid
 * out contiguously so the sub-tile offset LUT can be indexed about its centre:
 * lut[-1]/lut[-2] read gridY[10]/gridY[9] (= -4096/-8192), the negative half of
 * the symmetric offset table {-0x2000,-0x1000,0,+0x1000,+0x2000}. */
#pragma pack(1)
struct NeighborSampling {
    int16 gridX[9];  /* per-cell tile-X delta (-1/0/+1) */
    int16 gridY[11]; /* [0..8] per-cell tile-Y delta; [9]/[10] also serve as
                        lut[-2]/lut[-1] */
    int16 lut[3];    /* sub-tile pixel offset per grid delta about the centre:
                        {0,+0x1000,+0x2000}; lut[-1]=gridY[10], lut[-2]=gridY[9] */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct NeighborSampling) == 46);

/* Entries of waypoints[] */
#define WAYPT_START 0     /* halfway from the base to the primary target */
#define WAYPT_PRIMARY 1   /* the primary target */
#define WAYPT_SECONDARY 2 /* the secondary target */
#define WAYPT_BASE 3      /* where to land */

struct Waypoint {
    uint16 mapX; /* +0x00 map X coord (worldX = mapX << 5) */
    uint16 mapY; /* +0x02 map Y coord */
};
STATIC_ASSERT(sizeof(struct Waypoint) == 4);

/* PlayerWeapon: a weapon or other store that the player can carry. */
struct PlayerWeapon {
    char shortName[10]; /* +0x00 designation, e.g. "AIM-9M" (egame never reads this field;
                         * the short name in "X hit by Y" reports comes from weaponSpecs[].name) */
    char longName[12];  /* +0x0A display name, e.g. "Sidewinder" (shown in all playerWeapons[] weapon messages) */
    int16 specIndex;    /* +0x16 weaponSpecs[] index; -1 = camera, -2 = fuel */
    int16 quantity;     /* +0x18 how many are carried; start.exe puts it in weaponCount, egame never reads it */
};
STATIC_ASSERT(sizeof(struct PlayerWeapon) == 26);

/* playerWeapons[] entries that start loads. */
#define PLAYERWEAPON_SIDEWINDER 0
#define PLAYERWEAPON_AMRAAM 1
#define PLAYERWEAPON_HARM 2
#define PLAYERWEAPON_SPARROW 3 /* the table of end has the Penguin here */
#define PLAYERWEAPON_MAVERICK 5
#define PLAYERWEAPON_PAVEWAY 6
#define PLAYERWEAPON_ROCKEYE_II 11

/* Values of WeaponSpec.weaponClass: how a missile or bomb finds its target. The code also uses the
 * order: <= 0 is heat-seeking (fooled by flares), 1 to 3 is radar-guided (fooled by chaff). */
#define WCLASS_HEAT (-1)
#define WCLASS_HEAT_REAR 0 /* only locks on from behind */
#define WCLASS_RADAR_1 1   /* 1 and 2 are treated the same */
#define WCLASS_RADAR_2 2
#define WCLASS_RADAR_3 3        /* can turn back at a target it has passed, chaff works less often */
#define WCLASS_ANTI_RADAR 4     /* HARM: active land targets */
#define WCLASS_ANTI_SHIP 5      /* boats only */
#define WCLASS_AIR_TO_GROUND 6  /* Maverick: land targets and boats */
#define WCLASS_AIR_TO_AIR 7     /* the player's Sidewinder and AMRAAM */
#define WCLASS_GUIDED_BOMB 28   /* the bomb classes have the same */
#define WCLASS_RETARDED_BOMB 29 /* numbers as their weaponSpecs[] entries */
#define WCLASS_FREE_FALL_BOMB 30

/* weaponSpecs[] entries that the code checks for by index. */
#define WEAPONSPEC_LGBOMB 28
#define WEAPONSPEC_RTBOMB 29
#define WEAPONSPEC_FFBOMB 30

/* WeaponSpec: how a missile or bomb behaves, for the weapons of both sides. */
struct WeaponSpec {
    char name[8];      /* +0x00 weapon/SAM name string */
    int16 lockRange;   /* +0x08 engagement range */
    int16 maxSpeed;    /* +0x0A projectile speed = maxSpeed >> 6 */
    int16 weaponClass; /* +0x0C WCLASS_* */
    int16 turnRate;    /* +0x0E maneuver clamp = +/- turnRate*0x80 */
    int16 modelId;     /* +0x10 3D model id */
};
STATIC_ASSERT(sizeof(struct WeaponSpec) == 18);

/* The threatTypes[] entry that the code checks for by index: the over-the-horizon radar. It raises
 * the alert, but has no missiles; the weaponSpecs[] entry with this index is the AA-10. */
#define THREATTYPE_OTH 21

/* ThreatType: an entry of threatTypes[], indexed by MapTarget.threatType */
#pragma pack(1)
struct ThreatType {
    char name[8];     /* null-terminated, zero-padded to 8 */
    int16 lethality;  /* +0x08 dominant threat-score term (0..500) */
    int16 dangerTier; /* +0x0A small 0..8 threat-score multiplier */
    int16 flags;      /* +0x0C bit0 = radar-guided */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct ThreatType) == 14);

/* WeaponSlot: what one of the weaponSlots[] holds. */
struct WeaponSlot {
    int16 weaponIdx; /* index into playerWeapons[] */
    int16 ammo;      /* remaining count */
};
STATIC_ASSERT(sizeof(struct WeaponSlot) == 4);

/* SpriteParams: 30-byte sprite blit descriptor passed by pointer to gfx overlay.
 * Fields at +0x10..0x17 are constant config bytes set at init time.
 * The graphics overlay reads all fields by offset from the struct base address. */
#pragma pack(1)
struct SpriteParams {
    int16 bufPtr;      /* +0x00 sprite buffer pointer */
    int16 srcX;        /* +0x02 source X in sprite sheet */
    int16 srcY;        /* +0x04 source Y in sprite sheet */
    int16 page;        /* +0x06 target page */
    int16 dstX;        /* +0x08 destination X */
    int16 dstY;        /* +0x0A destination Y */
    int16 width;       /* +0x0C blit width */
    int16 height;      /* +0x0E blit height */
    uint8 pad10[2];    /* +0x10 */
    uint8 byte12;      /* +0x12 always 0x6D */
    uint8 pad13[3];    /* +0x13 */
    uint8 byte16;      /* +0x16 always 0x3F */
    uint8 byte17;      /* +0x17 always 0x01 */
    uint8 flags;       /* +0x18 blit flags */
    uint8 transparent; /* +0x19 color 0 is not drawn */
    uint8 pad1A[4];    /* +0x1A */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct SpriteParams) == 30);

/* PageDesc: what to draw on and how, also for the graphics overlay. The text slots
 * draw at x, y, and leave x and color as they are after the string. The clip
 * bounds are inclusive, but the slots that clip text leave out clipRight. */
#pragma pack(1)
struct PageDesc {
    int16 page;       /* +0x00 page number */
    int16 textMode;   /* +0x02 TEXTMODE_* */
    int16 color;      /* +0x04 of text, lines and filled shapes */
    int16 bgColor;    /* +0x06 what clearRect() fills with, and for TEXTMODE_OPAQUE */
    int16 x, y;       /* +0x08 position of the text */
    int16 font;       /* +0x0C FONT_* */
    int16 clipTop;    /* +0x0E */
    int16 clipBottom; /* +0x10 */
    int16 clipLeft;   /* +0x12 */
    int16 clipRight;  /* +0x14 */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct PageDesc) == 22);

#define TILESHAPE_REPLACED 0x80 /* in TileSceneObject.shape: addedTileList may have another shape for it */

#pragma pack(1)
struct TileSceneObject {
    int16 x;     /* +0x00 object position X */
    int16 y;     /* +0x02 object position Y */
    int16 z;     /* +0x04 object position Z */
    uint8 shape; /* +0x06 shape id (TILESHAPE_REPLACED, and OBJECT_ID_MASK for the index into
                    regionShapeOffsets, or objTargetKind in start) */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct TileSceneObject) == 7);

#pragma pack(1)
struct DynTileOverride {
    uint8 lod;      /* +0x00 LOD level (matched against lookup arg 1) */
    uint8 subIndex; /* +0x01 sub-object index (matched against lookup arg 2) */
    uint8 tileX;    /* +0x02 tile column (matched against lookup arg 3) */
    uint8 tileY;    /* +0x03 tile row (matched against lookup arg 4) */
    int16 value;    /* +0x04 returned when the four key bytes match */
    uint8 shape;    /* +0x06 shape id override */
    uint8 pad7;
};
#pragma pack()
STATIC_ASSERT(sizeof(struct DynTileOverride) == 8);

/* aircraftTypes[] entries that the code uses by index. */
#define AIRCRAFTTYPE_MIG23 0
#define AIRCRAFTTYPE_F18 8
#define AIRCRAFTTYPE_AN72 9
#define AIRCRAFTTYPE_MIG23_UNARMED 11
#define AIRCRAFTTYPE_F4E_FRIENDLY 13 /* the other F-4E is an enemy */
#define AIRCRAFTTYPE_767 18

/* Enemy aircraft type table (head = aMig23). 32-byte records, one per type. */
#pragma pack(1)
struct AircraftType {
    char name[7];          /* +0x00 primary name, e.g. "MIG-23" */
    char altName[11];      /* +0x07 " "+NATO name appended after the primary, e.g. " Flogger" */
    int16 maxSpeed;        /* +0x12 speed cap / turn-timer divisor */
    int16 range;           /* +0x14 spawn/engage range */
    int16 maneuverability; /* +0x16 turn-command clamp = +/- field*0x1000 */
    int16 radarType;       /* +0x18 index into threatTypes of its radar; -1 = friendly type */
    int16 viewModelId[2];  /* +0x1A the model when near and when far */
    int16 killCount;       /* +0x1E kills tally (+=1 on a kill) */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct AircraftType) == 32);

/* Decoy: a flare or chaff that the player released, see releaseDecoy(). 12-byte records. */
#pragma pack(1)
struct Decoy {
    int16 mapX;    /* +0x00 */
    int16 mapY;    /* +0x02 */
    int16 unused4; /* +0x04 never written/read */
    int16 type;    /* +0x06 DECOY_*, 0 once expired */
    int16 ttl;     /* +0x08 countdown; 0 = slot free */
    int16 unusedA; /* +0x0A never written/read */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct Decoy) == 12);

#endif /* STRUCT_H */
