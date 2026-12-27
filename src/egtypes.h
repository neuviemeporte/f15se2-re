#ifndef F15_SE2_EGTYPES
#define F15_SE2_EGTYPES
/* egame.exe compat macros + hardware/comm/overlay constants. */
#include "inttype.h"
#include "sassert.h"

#define AIRCRAFT_MODELS_OFFSET 0xADD4
#define DOS_SET_VECTOR 0x25
#define PORT_PIT_TIME0 0x40
#define PORT_PIT_CNTRL 0x43
#define OFF_IACA_START 0x4f0
#define INT_CTRL_BREAK 0x1b
#define INT_VIDEO 0x10
#define OVL_HDR_CODESEG 0x18
#define OVL_HDR_FIRSTIDX 0x1c
#define OVL_HDR_SLOTCOUNT 0x22
#define OVL_HDR_FIRSTPTR 0x24

/* Models in 15FLT.3D3 that the code draws by number. The other ones are in aircraftTypes[] and weaponSpecs[]. */
#define MODEL_SMOKE_NEW 3 /* white and gray */
#define MODEL_AIRCRAFT_SHADOW 5
#define MODEL_F15 6
#define MODEL_F15_GEAR_DOWN 7 /* must be MODEL_F15 + 1, see updateTargetsAndDrawObjects() */
#define MODEL_PARACHUTE 14    /* also what "Equip." in weaponSpecs[] looks like */
#define MODEL_SMOKE_OLD 17    /* only gray */
#define MODEL_F15_SHADOW 21

/* Bits in ownAircraftFlags. 0x10 and 0x200 have no name because nothing sets them:
 * 0x10 halves how fast enemy aircraft radar locks on, 0x200 draws a small white cross
 * in the HUD and is cleared every frame. */
#define PLAYERF_GEAR_UP 0x01
#define PLAYERF_BRAKES 0x08
#define PLAYERF_TRAINING 0x1000       /* no damage, debug keys work */
#define PLAYERF_SECONDARY_DONE 0x2000 /* must be PLAYERF_PRIMARY_DONE >> 1, see markObjectiveDone() */
#define PLAYERF_PRIMARY_DONE 0x4000

/* Bits in the ViewMode values. */
#define VIEWF_EXTERNAL 0x80   /* camera is outside the plane */
#define VIEWF_NO_COCKPIT 0xc0 /* either bit set: full screen, no instrument panel */

typedef enum {
    VIEW_COCKPIT = 0,
    VIEW_REAR = 0x41,
    VIEW_LEFT = 0x42,
    VIEW_RIGHT = 0x43,
    VIEW_FORWARD = 0x44, /* fullscreen forward, no cockpit */
    VIEW_EXT_DYNAMIC = 0x84,
    VIEW_EXT_SIDE = 0x85,
    VIEW_EXT_UNUSED = 0x86, /* external, similar to 0x88 */
    VIEW_EXT_FOLLOW = 0x87,
    VIEW_EXT_TARGET = 0x88, /* player aircraft towards target? */
    VIEW_MISSILE = 0x89,
    VIEW_TARGET = 0x8b,
    VIEW_EJECT = 0x8c
} ViewMode;

/* viewTargetObj and directorViewObject() say which object the camera follows. A plain
 * number is a projectiles[] slot; one of these bits makes it an index into mapPlaneList[]
 * or targetObjectTable. */
#define VIEWOBJ_AIRCRAFT 0x20
#define VIEWOBJ_TARGET 0x40
#define VIEWOBJ_AIRCRAFT_MASK 0x1f
#define VIEWOBJ_TARGET_MASK 0x3f

/* Values of graphicsDetails. */
#define DETAIL_LOW 0
#define DETAIL_MEDIUM 1
#define DETAIL_HIGH 2
#define DETAIL_VGA 3 /* DETAIL_HIGH plus a shaded sky; Alt-D only offers it in VGA mode */

/* Values of leftScreenDisplayState: what the left cockpit display shows. */
#define MAPMODE_MAP 0
#define MAPMODE_RADAR 1 /* never set; zooming changes the radar range instead */

/* Values of curCombatMode: what the selected weapon is aimed at. */
#define WEAPONTYPE_UNUSED 0 /* never set, though a few places check for it */
#define WEAPONTYPE_AIR_TO_AIR 1
#define WEAPONTYPE_AIR_TO_GROUND 2

/* Values of rightPanelState: what the right cockpit display shows. */
#define PANEL_TRACKCAM 0x13 /* the only one ever set */
#define PANEL_WEAPONS 0x15  /* never set; would be redrawn when a weapon is fired */
#define PANEL_DAMAGE 0x16   /* never set; would be redrawn when the plane is damaged */

/* What releaseDecoy() releases. Also the index into decoyCount[]. */
#define DECOY_FLARE 1 /* draws off heat-seeking missiles */
#define DECOY_CHAFF 2 /* draws off radar-guided missiles */

/* Sounds for makeSound(). The values are byte offsets into the sound driver's table of
 * 18 words, so they are always even. Named after where the game plays them. */
#define SOUND_BIG_EXPLOSION 0 /* player hit or crashed, mission target destroyed */
#define SOUND_EXPLOSION 2
#define SOUND_GUN 4
#define SOUND_ENEMY_LAUNCH 6
#define SOUND_MISSILE_CLOSE 10 /* enemy missile about to hit */
#define SOUND_TOUCHDOWN 12
#define SOUND_ENGINE_START 14
#define SOUND_ENGINE_STOP 16
#define SOUND_MISSILE_FIRED 18
#define SOUND_STALL 20
#define SOUND_DECOY 22 /* flare or chaff released; also catching the carrier's wire */
#define SOUND_BOMB_RELEASED 24
#define SOUND_CATAPULT 28
#define SOUND_GEAR 32
#define SOUND_EJECT 34

// A lamp on the panel: the rectangle it covers and the color it has now
struct PanelIndicator {
    int16 x1, y1, x2, y2;
    int16 color;
};
STATIC_ASSERT(sizeof(struct PanelIndicator) == 10);

// used in egame.exe renderView, 16 bytes
struct ViewSnapshot {
    int32 worldX;  // +0x00  camera world X
    int32 worldY;  // +0x04  camera world Y
    int16 alt;     // +0x08  camera altitude
    int16 heading; // +0x0A  yaw
    int16 pitch;   // +0x0C
    int16 roll;    // +0x0E
};
STATIC_ASSERT(sizeof(struct ViewSnapshot) == 16);

/* projectedViewpoint: the world-space origin (x,y,z) drawTerrainObjects() projects the 3D scene
 * relative to. Three int32 written from the routine's long parameters. */
struct Proj3d {
    int32 x; // +0x00
    int32 y; // +0x04
    int32 z; // +0x08
};
STATIC_ASSERT(sizeof(struct Proj3d) == 12);

/* Vertex-projection cluster (block 0x34684..0x35AF7). One contiguous block
 * consumed by the egmodel.asm 3D pipeline plus the C HUD/targeting code. The
 * genuine member overlaps (the HUD X is the low word of x.v[0]; the depth-sort
 * scratch starts at y.v[120]) are intrinsic to the original data, hence the
 * unions. */
#pragma pack(1)
/* The region's shared vertex pool, transformed once per frame. Every scene object
 * then only adds its own origin to the pool entries it refers to. */
struct SharedVertices {
    int32 x[150], y[150], depth[150]; /* camera space, relative to the object origin */
    /* view matrix times each value of the three model coordinate tables */
    struct {
        int32 x[32], y[32], depth[32];
    } alongX;
    struct {
        int32 x[8], y[8], depth[8];
    } alongZ;
    struct {
        int32 x[32], y[32], depth[32];
    } alongY;
};

struct VertexProj {
    struct {
        int16 num;
        int16 div;
    } in[121]; /* input pairs (stride 4) */
    union {
        int32 v[121];
        int16 lo;
    } x; /* projected screen X; .lo = HUD X */
    union {
        int32 v[121];
        int16 lo;
    } y; /* projected screen Y; .lo = HUD Y */
    union {
        uint8 raw[3784];
        struct SharedVertices shared;
    } scratch; /* transform scratch */
};
#pragma pack()
STATIC_ASSERT(sizeof(struct VertexProj) == 0x1474);

/* The memory for the vertices of the 3D view. The picture decoder uses it for its dictionary, as nothing is drawn in
 * 3D while a picture loads. egmodel.asm has names for all of it. */
#pragma pack(1)
struct VtxScratch {
    union {
        uint8 dict[0x438]; /* start of the dictionary */
        struct {
            uint8 other[0x70];    /* egmodel.asm's variables about the view and the object */
            int32 x[121], y[121]; /* camera-space vertex X and Y; the depth is vproj.in */
        } cam;
    } head;
    struct VertexProj vproj;
};
#pragma pack()
STATIC_ASSERT(sizeof(struct VtxScratch) == 0x18ac);

#endif /* F15_SE2_EGTYPES */
