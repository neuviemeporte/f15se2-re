#ifndef F15_SE2_EGTYPES
#define F15_SE2_EGTYPES
/* egame.exe compat macros + hardware/comm/overlay constants. */

#define AIRCRAFT_MODELS_OFFSET 0xADD4
#define DOS_SET_VECTOR 0x25
#define PORT_PIT_TIME0 0x40
#define PORT_PIT_CNTRL 0x43
#define COMM_GFXOVL_SEG 0x1a
#define COMM_SNDOVL_SEG 0x1c
#define COMM_MISCOVL_SEG 0x1e
#define COMM_GFXBUF_PTR 0x20
#define COMM_HERC_FLAG 0x24
#define COMM_SETUP_DONE_OFFSET 0x26
#define COMM_SETUP_GFXMODE_OFFSET 0x30
#define COMM_JOYDATA_OFF 0x48
#define COMM_USEJOY_OFF 0x72
#define COMM_GFXMODE_OFFSET 0x78
#define COMM_WORLDBUF 0x7a
#define OFF_IACA_START 0x4f0
#define COMM_GAMEDATA_OFFSET 0x120e
#define INT_CTRL_BREAK 0x1b
#define GAMEDATA_THEATER 0x38
#define GAMEDATA_DIFFICULTY 0x3e
#define GAMEDATA_FLIGHT_REALISM 0x40
#define WAYPT_PRIMARY 1
#define WAYPT_SECONDARY 2
#define WAYPT_BASE 3
#define INT_VIDEO 0x10
#define OVL_HDR_CODESEG 0x18
#define OVL_HDR_FIRSTIDX 0x1c
#define OVL_HDR_SLOTCOUNT 0x22
#define OVL_HDR_FIRSTPTR 0x24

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

#endif /* F15_SE2_EGTYPES */
