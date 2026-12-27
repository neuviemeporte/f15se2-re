// seg000 debug code (/Zi)
#include "egcode.h"
#include "egcombat.h"
#include "egdata.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egtacmap.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <conio.h>
#include <bios.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Private helpers for this translation unit. */
void selectMissile();
void disableTextBlink(void);

/* g_frameSyncWait/597: standalone int16 scalars.
 * g_kbdSensitivity: detail-level counter (0..2), also a joystick-scaling factor. */
int16 g_frameSyncWait = 1;
int16 g_kbdSensitivity = 2;
int16 g_fireCooldown = 0;

/* Per-axis joystick read accumulator, indexed by axis in readAxisInput.
 * The key handler reuses slots [0]/[1]/[2] as scratch state (egkeys.c). */
int16 g_axisInputAccum[4] = {0, 0, 0, 0};

// ==== seg000:0xd260 ====
void keyDispatch(uint16 scanCode) {
    char memStr[14]; /* local buffer at BP-0e, used by itoa for memory display */

    g_axisInputAccum[0] = g_axisInputAccum[1] = 0;

    if (scanCode != 0) {
        switch (scanCode) {
        case SCAN_ALT_Y:
            disableTextBlink();
            break;
        case SCAN_R:
            g_radarScopeRange++;
            if (g_radarScopeRange > 2)
                g_radarScopeRange = 0;
            switch (g_radarScopeRange) {
            case 0:
                strcpy(stringBuffer, "Long");
                break;
            case 1:
                strcpy(stringBuffer, "Medium");
                break;
            case 2:
                strcpy(stringBuffer, "Short");
                break;
            }
            strcat(stringBuffer, " range radar");
            hudMessage(stringBuffer);
            break;
        case SCAN_Z:
            zoomIn();
            break;
        case SCAN_X:
            zoomOut();
            break;
        case SCAN_F:
            countermeasures(DECOY_FLARE);
            break;
        case SCAN_C:
            countermeasures(DECOY_CHAFF);
            break;
        case SCAN_L:
            if ((int16)g_playerViewAlt != surfaceGroundHeight) {
                ownAircraftFlags ^= PLAYERF_GEAR_UP;
                g_gearDownArmed = 0;
                makeSound(SOUND_GEAR, 2);
            }
            if (!(ownAircraftFlags & PLAYERF_GEAR_UP)) {
                exitTimeAccel();
            }
            break;
        case SCAN_ALT_D:
            g_currentDetailValue--;
            if (g_currentDetailValue < DETAIL_LOW) {
                g_currentDetailValue = gfx_getModecode() == GFX_MODE_VGA ? DETAIL_VGA : DETAIL_HIGH;
            }
            strcpy(stringBuffer, "Detail Level ");
            strcat(stringBuffer, itoa(g_currentDetailValue, g_numericTextScratch, 10));
            hudMessage(stringBuffer);
            setupLodDistances();
            break;
        case SCAN_ALT_K:
            g_kbdSensitivity++;
            if (g_kbdSensitivity > 2)
                g_kbdSensitivity = 0;
            strcpy(stringBuffer, "Kybd Sensitivity");
            strcat(stringBuffer, itoa(g_kbdSensitivity + 1, g_numericTextScratch, 10));
            hudMessage(stringBuffer);
            break;
        case SCAN_ALT_M:
            strcpy(stringBuffer, "Memory Available:");
            strcat(stringBuffer, itoa(allocSize, memStr, 10));
            hudMessage(stringBuffer);
            break;
        case SCAN_ALT_F:
            strcpy(stringBuffer, "Jiffies/Frame ");
            strcat(stringBuffer, itoa(g_ticksPerFrame, g_numericTextScratch, 10));
            hudMessage(stringBuffer);
            break;
        case SCAN_ALT_A:
            if (g_timeAccelMode == 1) {
                g_timeAccelMode = 2;
                g_frameRateScaling = g_frameRateScaling / 2;
                recalcTimeScale();
            } else {
                exitTimeAccel();
            }
            break;
        case SCAN_ALT_V:
            /* Most likely `x = ++x & 3` in the original, which gives the same code but is undefined in
               standard C. */
            g_axisInputAccum[2] = (++g_axisInputAccum[2], g_axisInputAccum[2] & 3);
            strcpy(stringBuffer, "Sounds ");
            strcat(stringBuffer, itoa(3 - g_axisInputAccum[2], g_numericTextScratch, 10));
            hudMessage(stringBuffer);
            updateEngineSound();
            break;
        case SCAN_ALT_N:
            g_nightMode ^= 1;
            if (g_dacSupported != 0)
                setupDac();
            break;
        case SCAN_ALT_T:
            ownAircraftFlags ^= PLAYERF_TRAINING;
            if (ownAircraftFlags & PLAYERF_TRAINING) {
                commonInfo->trainingFlag |= 1;
            }
            break;
        case SCAN_S:
            missileSpecIndex = 0;
            if (g_activeWeaponId != WEAPONTYPE_AIR_TO_AIR)
                g_lockedTargetWasKilled = 0;
            g_activeWeaponId = WEAPONTYPE_AIR_TO_AIR;
            selectMissile();
            break;
        case SCAN_M:
            missileSpecIndex = 1;
            // BUGFIX: the type is set before it is checked, so g_lockedTargetWasKilled is never reset here.
            // The check should come first, as in SCAN_S and SCAN_G.
            g_activeWeaponId = WEAPONTYPE_AIR_TO_AIR;
            if (g_activeWeaponId != WEAPONTYPE_AIR_TO_AIR)
                g_lockedTargetWasKilled = 0;
            selectMissile();
            break;
        case SCAN_G:
            missileSpecIndex = 2;
            if (g_activeWeaponId != WEAPONTYPE_AIR_TO_GROUND)
                g_lockedTargetWasKilled = 0;
            g_activeWeaponId = WEAPONTYPE_AIR_TO_GROUND;
            selectMissile();
            break;
        case SCAN_D:
            g_directorMode++;
            if (g_directorMode > 2)
                g_directorMode = 0;
            strcpy(stringBuffer, "Director ");
            if (g_directorMode != 0) {
                strcat(stringBuffer, itoa(g_directorMode, g_numericTextScratch, 10));
            } else {
                strcat(stringBuffer, "off");
            }
            hudMessage(stringBuffer);
            break;
        case SCAN_W:
            waypointIndex++;
            if (waypointIndex > 3)
                waypointIndex = 1;
            switch (waypointIndex) {
            case 1:
                hudMessage("Waypoint: Primary Target");
                break;
            case 2:
                hudMessage("Waypoint: Secondary Target");
                break;
            case 3:
                hudMessage("Waypoint: Friendly Airbase");
                targetData[1].viewIndex = landingBaseIndex;
                break;
            }
            break;
        case SCAN_P:
            if (g_autopilotAltitude != 0) {
                g_autopilotAltitude = 0;
                hudMessage("Autopilot off");
            } else {
                g_autopilotAltitude = (int16)g_playerViewAlt < 1000 ? 1000 : (int16)g_playerViewAlt;
                hudMessage("Autopilot on");
            }
            break;
        case SCAN_T:
            g_groundTargetLock |= 0x80;
            break;
        case SCAN_BACKSPACE:
            g_axisInputAccum[0] = 1;
            break;
        case SCAN_ENTER:
            g_axisInputAccum[1] = 1;
            break;
        case SCAN_SPACEBAR:
            g_cameraViewKind = VIEW_COCKPIT;
            break;
        case SCAN_F1:
            g_cameraViewKind = VIEW_FORWARD;
            break;
        case SCAN_F2:
            g_cameraViewKind = VIEW_LEFT;
            break;
        case SCAN_F3:
            g_cameraViewKind = VIEW_RIGHT;
            break;
        case SCAN_F4:
            g_cameraViewKind = VIEW_REAR;
            break;
        case SCAN_F5:
            g_cameraViewKind = VIEW_EXT_FOLLOW;
            break;
        case SCAN_F6:
            g_cameraViewKind = VIEW_EXT_DYNAMIC;
            break;
        case SCAN_F7:
            g_cameraViewKind = VIEW_EXT_SIDE;
            break;
        case SCAN_F8:
            g_cameraViewKind = VIEW_MISSILE;
            break;
        case SCAN_F9:
            g_cameraViewKind = VIEW_EXT_TARGET;
            break;
        case SCAN_F10:
            g_cameraViewKind = VIEW_TARGET;
            break;
        case SCAN_ESCAPE:
            if (g_ejectSequence == 0) {
                makeSound(SOUND_EXPLOSION, 2);
                makeSound(SOUND_EJECT, 2);
                if ((abs(g_ourRoll) >> 5) + (abs(g_ourPitch) >> 5) + g_flightKnots > randomRange(500) + 500) {
                    finalizeMission(6);
                } else {
                    commonInfo->landingType = 2;
                }
                g_ejectSequence = 1;
                crashViewpointMapX = playerPlaneTacmapX;
                g_crashCameraPosY = playerMapYNow;
                g_crashCameraPosZ = g_playerViewAlt + 8;
            }
            break;
        }

        if (ownAircraftFlags & PLAYERF_TRAINING) {
            switch (scanCode) {
            case SCAN_ALT_R:
                initWeaponLoadout();
                break;
            case SCAN_ALT_S:
                g_playerPlaneWorldNorth += 0x20000L >> g_mapZoomLevel;
                break;
            case SCAN_ALT_X:
                g_playerPlaneWorldNorth -= 0x20000L >> g_mapZoomLevel;
                break;
            case SCAN_ALT_Z:
                g_playerWorldX -= 0x20000L >> g_mapZoomLevel;
                break;
            case SCAN_ALT_C:
                g_playerWorldX += 0x20000L >> g_mapZoomLevel;
                break;
            }
        }

        if (g_ejectSequence != 0) {
            g_cameraViewKind = VIEW_EJECT;
        }
    }

    if (g_fireCooldown > 0)
        g_fireCooldown--;

    if (readAxisInput(1) != 0 && g_fireCooldown == 0) {
        fireMissile();
        g_fireCooldown = 4;
    }

    switchIndicatorColor(3, (ownAircraftFlags & PLAYERF_GEAR_UP)       ? 4
                            : (g_flightKnots < 250 || (frameTick & 1)) ? 2
                                                                       : 10);

    switchIndicatorColor(2, (ownAircraftFlags & PLAYERF_BRAKES) ? 14
                            : (uint8)gfxModeUnset != 0          ? 3
                                                                : 2);
}

/* voiceCueThresholds[0..2]: per-weapon digital-voice-cue thresholds (vs f15DgtlResult). */
// BUGFIX: playVoiceCue(4) reads past the end of this array.
extern const uint16 voiceCueThresholds[3] = {0x31F3, 0x4796, 0x5C92};

// ==== seg000:0xd9db ====

void selectMissile() {
    strcpy(stringBuffer, missiles[missleSpec[missileSpecIndex].weaponIdx].longName);
    strcat(stringBuffer, missleSpec[missileSpecIndex].ammo == 0 ? " not available" : " armed");
    drawWeaponSelectMarker(missileSpecIndex);
    hudMessage(stringBuffer);
}

// ==== seg000:0xda35 ====
void makeSound(int16 soundId, int16 priority) {
    if (priority >= g_axisInputAccum[2]) {
        if (g_ejectSequence == 0 || priority > 1) {
            audio_playSound(soundId);
        }
    }
    updateEngineSound();
}

// ==== seg000:0xda5f ====
void playVoiceCue(int16 weaponIdx) {
    if (g_axisInputAccum[2] < 2 && g_ejectSequence == 0 &&
        voiceCueThresholds[weaponIdx] < f15DgtlResult) {
        audio_playSample(weaponIdx);
    }
}

// ==== seg000:0xda8d ====
void updateEngineSound(void) {
    if (g_axisInputAccum[2] != 0 || g_ejectSequence != 0) {
        audio_engineDroneOff();
    } else {
        audio_engineDroneOn();
    }
}

// ==== seg000:0xdaae ====
void recalcTimeScale(void) {
    if (g_frameRateScaling > 15) {
        g_frameSyncWait = clampRange((9 - 120 / g_frameRateScaling) >> 1, 1, 4);
    } else {
        g_frameSyncWait = 0;
    }
    g_frameRateScaling = clampRange(g_frameRateScaling, 4 - g_timeAccelMode, 15);
    bulletEntryCount = clampRange(g_frameRateScaling << 1, 3, 16);
    g_dangerWarningFrames = 250 * g_frameRateScaling;
    g_samShowTtl = 200 * g_frameRateScaling;
}

// ==== seg000:0xdb2b ====
void setupLodDistances(void) {
    int16 lod;
    for (lod = 0; lod < 6; lod++) {
        g_lodDistances[lod] = 0x20 << (lod + (g_currentDetailValue > DETAIL_HIGH ? DETAIL_HIGH : g_currentDetailValue));
    }
    g_lodDistances[6] = g_lodDistances[5] + g_lodDistances[4];
    g_lodDistances[7] = clampRange(g_lodDistances[5] << 1, 0x1000, 9999);
    g_cullDistances[0] = (g_currentDetailValue > DETAIL_HIGH ? DETAIL_HIGH : g_currentDetailValue) * 0xD05 + 0xD05;
}

// ==== seg000:0xdb9c ====
void exitTimeAccel() {
    if (g_timeAccelMode == 2) {
        g_timeAccelMode = 1;
        g_frameRateScaling <<= 1;
        recalcTimeScale();
    }
}

#ifndef NO_ASM
/* Nothing calls this */
// ==== seg000:0xdbb7 ====
void setWaypointToTarget(int16 waypoint, int16 target) {
    waypoints[waypoint].mapX = targetObjectTable[target].mapX;
    waypoints[waypoint].mapY = targetObjectTable[target].mapY;
}
#endif

// ==== seg000:0xdbe0 ====
void disableTextBlink(void) {
    callRegsSet.h.ah = 0;
    callRegsSet.h.al = 0x8D;
    int86(0x10, &callRegsSet, &callRegsSet);
}
