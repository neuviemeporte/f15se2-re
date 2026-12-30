/*
 * tables.h - the aircraft, missile and mission tables, and the settings between them
 *
 * start.exe, egame.exe and end.exe each have a copy of all of these, in this order, whether
 * they use them or not. The file that includes this defines TABLES_START, TABLES_EGAME or
 * TABLES_END. end.exe was built with an older revision, where some values are different.
 */
#ifndef F15_SE2_TABLES
#define F15_SE2_TABLES
#include "inttype.h"
#include "struct.h"

/* The NO_ASM build leaves out what start and end don't use */
#if defined(TABLES_EGAME) || !defined(NO_ASM)
#define TABLES_ALL
#endif

/* See WAYPT_*. start fills them in and passes them on to the other programs. */
struct Waypoint waypoints[4] = {0};
#ifdef TABLES_ALL
int16 waypointIndex = 0;
/* only ever zeroed, never read */
int16 unusedWaypointTail = 0;

/* How dangerous each type of radar site is, by MapTarget.threatType. */
const struct ThreatType threatTypes[23] = {
    {"None", 0, 0, 0},
    {"SA-2", 200, 3, 0},
    {"SA-5", 350, 2, 0},
    {"SA-8B", 125, 5, 0},
    {"SA-10", 320, 7, 1},
    {"SA-11", 200, 5, 0},
    {"SA-12", 290, 6, 1},
    {"SA-13", 125, 3, 0},
    {"SA-N-4", 200, 4, 1},
    {"SA-N-5", 150, 3, 0},
    {"SA-N-6", 320, 6, 1},
    {"SA-N-7", 200, 5, 0},
    {"Hawk", 175, 6, 1},
    {"Rapier", 75, 8, 0},
    {"Tiger", 65, 4, 0},
    {"Seacat", 200, 2, 0},
    {"IL76", 200, 8, 3},
    {"", 50, 5, 0},
    {"", 70, 6, 0},
    {"", 80, 7, 1},
    {"", 100, 8, 1},
    {"OTH", 500, 5, 1},
    {"", 40, 3, 0},
};
#endif

/* The enemy and allied aircraft, by Aircraft.spec. start only uses the speed and the range. */
struct AircraftType aircraftTypes[19] = {
    {"MIG-23", " Flogger", 740, 560, 3, 17, 10, 2, 0},
    {"MIG-25", " Foxbat", 570, 700, 2, 18, 0, 2, 0},
    {"MIG-29", " Fulcrum", 700, 400, 5, 19, 20, 2, 0},
    {"F-1", " Mirage", 790, 930, 3, 20, 0, 2, 0},
    {"Su-27", " Flanker", 725, 715, 4, 19, 20, 2, 0},
    {"IL-76", " Mainstay", 400, 4000, 1, 16, 12, 2, 0},
    {"F-4E", " Phantom", 800, 520, 4, 18, 11, 2, 0},
    {"F-14", " Tomcat", 800, 800, 4, 19, 8, 2, 0},
    {"F-18", " Hornet", 660, 461, 5, -1, 0, 2, 0},
    {"An-72", " Coaler", 350, 620, 2, 0, 9, 2, 0},
    {"F-18", " Hornet", 660, 461, 5, -1, 4, 2, 0},
    {"MIG-23", " Flogger", 740, 560, 3, 0, 4, 2, 0},
    {"F-14", " Tomcat", 800, 800, 4, -1, 8, 2, 0},
    {"F-4E", " Phantom", 800, 520, 4, -1, 11, 2, 0},
    {"MIG-17", " Fresco", 550, 300, 3, 17, 16, 2, 0},
    {"Tu-95", " Bear", 410, 5100, 1, 0, 18, 2, 0},
    {"Mi-24", " Hind", 200, 300, 1, 17, 19, 2, 0},
    {"F-5", " Tiger", 500, 250, 3, 22, 22, 2, 0},
    {"767", " Boeing", 400, 1000, 1, -1, 18, 2, 0},
};

#if defined(TABLES_ALL) || defined(TABLES_END)
/* Missiles and bombs of both sides. The first ones have the same index as threatTypes. */
struct WeaponSpec weaponSpecs[39] = {
    {"None", 0, 0, WCLASS_HEAT_REAR, 1, 19},
    {"SA-2", 125, 2000, WCLASS_RADAR_1, 4, 19},
    {"SA-5", 150, 1800, WCLASS_RADAR_1, 1, 19},
    {"SA-8B", 65, 1200, WCLASS_RADAR_2, 3, 19},
    {"SA-10", 125, 1800, WCLASS_RADAR_3, 2, 19},
    {"SA-11", 100, 1500, WCLASS_RADAR_2, 3, 19},
    {"SA-12", 150, 2000, WCLASS_RADAR_3, 2, 19},
    {"SA-13", 65, 900, WCLASS_HEAT_REAR, 4, 19},
    {"SA-N-4", 30, 1200, WCLASS_RADAR_2, 3, 19},
    {"SA-N-5", 30, 900, WCLASS_HEAT, 4, 19},
    {"SA-N-6", 125, 1800, WCLASS_RADAR_3, 2, 19},
    {"SA-N-7", 100, 1500, WCLASS_RADAR_2, 3, 19},
    {"Hawk", 125, 900, WCLASS_RADAR_2, 3, 19},
    {"Rapier", 65, 1200, WCLASS_RADAR_2, 4, 19},
    {"Tiger", 30, 900, WCLASS_RADAR_1, 3, 19},
    {"Seacat", 30, 900, WCLASS_RADAR_1, 3, 19},
    {"AA-2", 14, 1500, WCLASS_HEAT, 4, 19},
    {"AA-8", 12, 1800, WCLASS_HEAT_REAR, 5, 19},
    {"AA-6", 50, 2400, WCLASS_RADAR_2, 2, 19},
    {"AA-7", 34, 1800, WCLASS_RADAR_2, 2, 19},
    {"AA-9", 82, 2000, WCLASS_RADAR_2, 3, 19},
    {"AA-10", 64, 2000, WCLASS_RADAR_3, 4, 19},
    {"AIM120", 32, 2400, WCLASS_AIR_TO_AIR, 4, 1},
    {"AIM-9", 17, 2000, WCLASS_AIR_TO_AIR, 8, 1},
    {"HARM", 20, 1200, WCLASS_ANTI_RADAR, 2, 1},
    {"Penguin", 32, 500, WCLASS_ANTI_SHIP, 2, 19},
    {"Harpoon", 60, 500, WCLASS_ANTI_SHIP, 2, 19},
    {"AGM-65", 32, 800, WCLASS_AIR_TO_GROUND, 2, 13},
    {"LGBOMB", 10, 0, WCLASS_GUIDED_BOMB, 2, 15},
    {"RTBOMB", 0, 0, WCLASS_RETARDED_BOMB, 2, 15},
    {"FFBOMB", 0, 0, WCLASS_FREE_FALL_BOMB, 2, 15},
    {"AIM-7W", 44, 2400, WCLASS_RADAR_2, 4, 1},
    {"AIM-9W", 12, 2000, WCLASS_HEAT_REAR, 5, 1},
    {"SA-14", 16, 900, WCLASS_HEAT_REAR, 5, 1},
    {"AA-6", 50, 2400, WCLASS_HEAT, 2, 19},
    {"AA-7", 34, 1800, WCLASS_HEAT, 2, 19},
    {"AA-9", 82, 2000, WCLASS_HEAT, 3, 19},
    {"AA-10", 64, 2000, WCLASS_HEAT_REAR, 4, 19},
    {"Equip.", 0, 0, WCLASS_RETARDED_BOMB, 0, 14},
};
#endif

#if !defined(TABLES_EGAME) && (defined(TABLES_ALL) || defined(TABLES_START))
/* What the unit at a target is replaced with to make the mission harder or easier */
const struct UnitTypeRemap unitTypeRemapTable[16] = {
    {0, 0},
    {2, 0},
    {6, 1},
    {7, 3},
    {6, 2},
    {5, 7},
    {4, 2},
    {5, 3},
    {8, 0},
    {8, 0},
    {10, 11},
    {11, 9},
    {12, 13},
    {12, 14},
    {13, 14},
    {15, 0},
};
#endif

#ifdef TABLES_ALL
int16 playerDamageMask = 4;
int16 fuelRemaining = 5000;
/* Countermeasures left, by DECOY_*. The first one is unused. */
int16 decoyCount[4] = {0, 12, 18, 3};
/* What the player carries, by weaponSlotIndex. Filled in from commonInfo when the mission starts. */
#ifdef TABLES_END
struct WeaponSlot weaponSlots[4] = {{1, 3}, {16, 1}, {5, 3}, {9, 3}};
#else
struct WeaponSlot weaponSlots[4] = {{0, 4}, {1, 4}, {5, 6}, {0, 0}};
#endif
#endif

#ifdef TABLES_ALL
int16 weaponSlotIndex = 0;
int16 gunAmmo = 650;
int16 autopilotAltitude = 0;
#endif
#if defined(TABLES_ALL) || defined(TABLES_START)
int16 difficulty = 1;
#endif
#ifdef TABLES_ALL
int16 difficultyTier = 1;
#endif
#ifdef TABLES_END
int16 nightMode = 1;
#else
int16 nightMode = 0;
#endif
#ifdef TABLES_ALL
int16 inputDisabled = 0;
int16 unusedSetting = 1;
int16 cockpitVisible = 1;
int16 framesPerSecond = 4;
#endif

#if defined(TABLES_ALL) || defined(TABLES_START)
/* The weapons the player can carry. start only uses the quantity. */
struct PlayerWeapon playerWeapons[20] = {
    {"AIM-9M", "Sidewinder", 23, 4},
#ifdef TABLES_END
    {"AIM-120", "AMRAAM", 22, 3},
    {"AGM-88A", "HARM", 24, 1},
    {"P3 ASM", "Penguin", 25, 2},
#else
    {"AIM-120", "AMRAAM ", 22, 4},
    {"AGM-88A", "HARM", 24, 4},
    {"AIM-7M", "Sparrow", 22, 4},
#endif
    {"AGM-86A", "Harpoon", 26, 1},
#ifdef TABLES_END
    {"AGM-65D", "Maverick", 27, 2},
    {"GBU-12", "Paveway", 28, 2},
#else
    {"AGM-65D", "Maverick", 27, 6},
    {"GBU-12", "Paveway", 28, 8},
#endif
    {"Mk 20", "Rockeye", 29, 2},
    {"Dndl", "Durandal", 29, 2},
    {"Mk 82-0", "Slick", 30, 3},
    {"Mk 82-1", "Snakeye", 29, 3},
#ifdef TABLES_END
    {"Mk 20", "Rockeye II", 28, 2},
#else
    {"Mk 20", "Rockeye II", 28, 4},
#endif
    {"Mk 122", "Fireeye", 30, 2},
    {"CBU-72", "Fuel-Air", 28, 2},
    {"Mk 35", "IN Cluster", 29, 2},
    {"ISC B-1", "Minelets", 29, 1},
    {"135 mm", "Camera", -1, 1},
    {"1900lbs", "Extra Fuel", -2, 1},
    {"20 mm", "Guns", 0, 1},
    {"Special", "Equip", 38, 1},
};
#endif

#ifdef TABLES_ALL
/* The effect of each of the playerWeapons[] on each kind of target (TARGETKIND_*),
 * see weaponEffectOnTarget(). Air-to-air missiles don't use it. */
const int8 targetCompatTable[20][TARGETKIND_COUNT] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
#ifdef TABLES_END
    {0, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 5},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4},
#else
    {0, 0, 0, 0, 0, 0, 0, 2, 6, 2, 0, 2, 5},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
#endif
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6},
    {2, 1, 2, 2, 3, 4, 3, 3, 4, 4, 4, 1, 2},
#ifdef TABLES_END
    {4, 1, 2, 4, 5, 5, 4, 4, 5, 4, 4, 0, 3},
#else
    {4, 1, 2, 4, 5, 5, 4, 4, 5, 4, 4, 1, 3},
#endif
    {0, 0, 4, 4, 0, 0, 5, 5, 4, 4, 5, 0, 4},
    {0, 8, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 0},
    {3, 1, 3, 4, 1, 1, 4, 2, 3, 3, 4, 0, 3},
    {0, 1, 4, 4, 0, 0, 4, 0, 2, 0, 4, 0, 0},
#ifdef TABLES_END
    {0, 0, 4, 4, 0, 0, 4, 4, 4, 4, 4, 0, 3},
#else
    {1, 1, 4, 4, 1, 1, 4, 4, 4, 4, 4, 1, 3},
#endif
    {2, 0, 4, 4, 0, 2, 5, 3, 3, 2, 5, 1, 3},
    {4, 0, 0, 6, 0, 5, 0, 0, 0, 4, 0, 5, 2},
    {1, 0, 6, 4, 0, 0, 6, 6, 3, 6, 6, 0, 3},
    {0, 6, 0, 3, 0, 0, 2, 3, 0, 0, 3, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {3, 0, 4, 4, 0, 2, 4, 4, 3, 4, 5, 0, 3},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

/* Flares, chaff and decoys that are out. A slot is free when its ttl is 0. */
struct Decoy decoys[4] = {0};

/* Ring of short-lived markers in the world: smoke trails, sparks of hits, flight markers */
struct Particle particles[8] = {0};
int16 smokeParticleSlot = 0;

/* What an enemy aircraft does, by [skill tier][sector the player is in][where its nose points]. */
/* clang-format off */
const int16 maneuverTable[3][8][8] = {
    {
        { 3,  3,  2,  1,  0, -1, -2, -1},
        { 3,  2,  2,  2,  1,  1,  1,  2},
        { 3,  3,  3,  2,  2,  2,  3,  3},
        { 3,  3,  3,  3,  3, -3, -3, -3},
        { 3,  3,  3, -3, -3, -3, -3, -3},
        {-3, -3, -2, -2, -2, -3, -3, -3},
        {-2, -1, -1, -1, -2, -2, -2, -3},
        { 1,  2,  1,  0, -1, -2, -3, -3},
    },
    {
        { 2,  3,  2,  2,  1,  1,  1, -2},
        { 4,  4,  3,  2,  1,  4,  4,  4},
        { 4,  4,  4,  4, -2,  4,  4,  4},
        { 4,  4, -4, -4,  4,  4,  4,  4},
        {-4, -4, -4, -4,  4,  4, -4, -4},
        {-4, -4, -4,  2, -4, -4, -4, -4},
        {-4, -4, -4, -1, -3, -4, -4, -4},
        { 2, -1, -1, -1, -2, -2, -3, -1},
    },
    /* clang-format on */
    {
        {2, 3, 2, 2, 1, 1, -1, -2},
        {4, 4, 3, 2, 1, 4, -4, 4},
        {4, 4, 4, 4, MANEUVER_LOOP_UP, 4, MANEUVER_LOOP_UP, MANEUVER_LOOP_UP},
        {MANEUVER_LOOP_UP, 4, -4, -4, MANEUVER_LOOP_DOWN, 4, MANEUVER_LOOP_UP, MANEUVER_LOOP_UP},
        {MANEUVER_LOOP_UP, MANEUVER_LOOP_UP, -4, MANEUVER_LOOP_DOWN, 4, 4, -4, MANEUVER_LOOP_UP},
        {MANEUVER_LOOP_UP, MANEUVER_LOOP_UP, -4, 4, -4, -4, -4, -4},
        {-4, 4, MANEUVER_LOOP_UP, -1, -3, -4, -4, -4},
        {2, 1, -1, -1, -2, -2, -3, -1},
    },
};

/* Missiles in flight, see PROJECTILE_ENEMY_COUNT */
struct Projectile projectiles[PROJECTILE_COUNT] = {0};
#endif

#if defined(TABLES_START) || (defined(TABLES_END) && defined(TABLES_ALL))
/* The missions there are for each kind of target */
const struct MissionTableEntry missionTable[56] = {
    {0x0F, 7, MISSION_LANDING, 1, 0x2F, 0},
    {0x0F, 7, MISSION_LANDING, 1, 0x2F, 0},
    {0x0F, 1, MISSION_SUPPLY_DROP, 1, 0x3A, 0},
    {0x0F, 6, MISSION_SUPPLY_DROP, 1, 0x3A, 0},
    {0x0F, 3, MISSION_PHOTOGRAPH, 2, 0, 0},
    {0x0F, 6, MISSION_DESTROY, 2, 0, 0},
    {0x0F, 6, MISSION_DESTROY, 3, 0, 1},
    {0x0F, 7, MISSION_PHOTOGRAPH, 4, 0, 0},
    {0x0F, 6, MISSION_DESTROY, 4, 0, 0},
    {0x0F, 1, MISSION_PHOTOGRAPH, 5, 0, 0},
    {0x0F, 7, MISSION_DESTROY, 5, 0, 0},
    {0x0F, 7, MISSION_PHOTOGRAPH, 6, 0, 9},
    {0x0F, 4, MISSION_DESTROY, 6, 0, 9},
    {0x0F, 3, MISSION_PHOTOGRAPH, 7, 0, 4},
    {0x0F, 7, MISSION_DESTROY, 7, 0, 4},
    {0x0F, 7, MISSION_PHOTOGRAPH, 22, 0, 5},
    {0x0F, 7, MISSION_DESTROY, 22, 0, 5},
    {0x0F, 7, MISSION_PHOTOGRAPH, 22, 0, 6},
    {0x0F, 7, MISSION_DESTROY, 22, 0, 6},
    {0x0F, 3, MISSION_PHOTOGRAPH, 22, 0x22, 6},
    {0x0F, 7, MISSION_DESTROY, 22, 0x22, 6},
    {0x03, 3, MISSION_PHOTOGRAPH, 23, 0, 11},
    {0x03, 7, MISSION_DESTROY, 23, 0x02, 11},
    {0x0F, 1, MISSION_PHOTOGRAPH, 10, 0, 3},
    {0x0F, 6, MISSION_DESTROY, 10, 0, 3},
    {0x0F, 7, MISSION_PHOTOGRAPH, 12, 0, 7},
    {0x03, 7, MISSION_DESTROY, 12, 0x02, 7},
    {0x03, 7, MISSION_DESTROY, 12, 0, 7},
    {0x03, 7, MISSION_PHOTOGRAPH, 13, 0, 1},
    {0x03, 7, MISSION_DESTROY, 13, 0, 1},
    {0x02, 3, MISSION_PHOTOGRAPH, 14, 0, 8},
    {0x02, 7, MISSION_DESTROY, 14, 0, 8},
    {0x03, 3, MISSION_PHOTOGRAPH, 15, 0, 2},
    {0x03, 7, MISSION_DESTROY, 15, 0, 2},
    {0x0F, 3, MISSION_PHOTOGRAPH, 16, 0, 0},
    {0x0F, 6, MISSION_DESTROY, 16, 0, 0},
    {0x0F, 3, MISSION_PHOTOGRAPH, 17, 0x22, 0},
    {0x03, 7, MISSION_DESTROY, 17, 0x22, 0},
    {0x0F, 3, MISSION_PHOTOGRAPH, 18, 0, 0},
    {0x0F, 6, MISSION_DESTROY, 18, 0, 0},
    {0x0F, 1, MISSION_PHOTOGRAPH, 19, 0, 0},
    {0x0F, 7, MISSION_DESTROY, 19, 0, 0},
    {0x0B, 7, MISSION_PHOTOGRAPH, 9, 0, 0},
    {0x0B, 7, MISSION_DESTROY, 9, 0, 0},
    {0x0C, 6, MISSION_DESTROY, 9, 0x02, 0},
    {0x0F, 6, MISSION_PHOTOGRAPH, 20, 0, 0},
    {0x0F, 6, MISSION_DESTROY, 20, 0, 0},
    {0x0C, 6, MISSION_AIRBASE_5, 21, 0, 0},
    {0x03, 7, MISSION_AIRBASE_5, 21, 0, 0},
    {0x0C, 6, MISSION_AIRBASE_7, 21, 0, 0},
    {0x03, 3, MISSION_AIRBASE_7, 21, 0, 0},
    {0x0B, 1, MISSION_AIRBASE_7, 21, 0, 0},
    {0x0F, 3, MISSION_AIRBASE_6, 21, 0, -15},
    {0x0C, 6, MISSION_AIRBASE_8, 21, 0, -15},
    {0x0D, 6, MISSION_AIRBASE_8, 21, 0, -5},
    {0x0F, 7, MISSION_AIRBASE_8, 21, 0, -2},
};
#endif

#endif /* F15_SE2_TABLES */
