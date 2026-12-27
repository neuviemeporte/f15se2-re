// seg000 debug code (/Zi)
#include "egcode.h"
#include "egcombat.h"
#include "egdata.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egtypes.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <bios.h>
#include <stdlib.h>
#include <string.h>

/* Private helpers for this translation unit. */
void showSelectedWeapon();
void resetVideoMode(void);

/* frameSyncWait/597: standalone int16 scalars.
 * kbdSensitivity: detail-level counter (0..2), also a joystick-scaling factor. */
int16 frameSyncWait = 1;
int16 kbdSensitivity = 2;
int16 fireCooldown = 0;

/* A key pressed in place of joystick button 0 or 1, see readButton() */
int16 buttonKeys[2] = {0, 0};
/* How far the sound is turned down, 0 to 3 */
int16 soundReduction = 0;
int16 unusedSoundWord = 0;

// ==== seg000:0xd260 ====
void handleControls(uint16 scanCode) {
    char memStr[14]; /* local buffer at BP-0e, used by itoa for memory display */

    buttonKeys[0] = buttonKeys[1] = 0;

    if (scanCode != 0) {
        switch (scanCode) {
        case SCAN_ALT_Y:
            resetVideoMode();
            break;
        case SCAN_R:
            radarScopeRange++;
            if (radarScopeRange > 2)
                radarScopeRange = 0;
            switch (radarScopeRange) {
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
            showTopMessage(stringBuffer);
            break;
        case SCAN_Z:
            zoomIn();
            break;
        case SCAN_X:
            zoomOut();
            break;
        case SCAN_F:
            releaseDecoy(DECOY_FLARE);
            break;
        case SCAN_C:
            releaseDecoy(DECOY_CHAFF);
            break;
        case SCAN_L:
            if ((int16)scaledAltitude != surfaceGroundHeight) {
                ownAircraftFlags ^= PLAYERF_GEAR_UP;
                gearAutoRaiseArmed = 0;
                makeSound(SOUND_GEAR, 2);
            }
            if (!(ownAircraftFlags & PLAYERF_GEAR_UP)) {
                exitTimeAccel();
            }
            break;
        case SCAN_ALT_D:
            graphicsDetails--;
            if (graphicsDetails < DETAIL_LOW) {
                graphicsDetails = gfx_getModecode() == GFX_MODE_VGA ? DETAIL_VGA : DETAIL_HIGH;
            }
            strcpy(stringBuffer, "Detail Level ");
            strcat(stringBuffer, itoa(graphicsDetails, intStringTmp, 10));
            showTopMessage(stringBuffer);
            setupLodDistances();
            break;
        case SCAN_ALT_K:
            kbdSensitivity++;
            if (kbdSensitivity > 2)
                kbdSensitivity = 0;
            strcpy(stringBuffer, "Kybd Sensitivity");
            strcat(stringBuffer, itoa(kbdSensitivity + 1, intStringTmp, 10));
            showTopMessage(stringBuffer);
            break;
        case SCAN_ALT_M:
            strcpy(stringBuffer, "Memory Available:");
            strcat(stringBuffer, itoa(allocSize, memStr, 10));
            showTopMessage(stringBuffer);
            break;
        case SCAN_ALT_F:
            strcpy(stringBuffer, "Jiffies/Frame ");
            strcat(stringBuffer, itoa(ticksOfFrame, intStringTmp, 10));
            showTopMessage(stringBuffer);
            break;
        case SCAN_ALT_A:
            if (timeAccelMode == 1) {
                timeAccelMode = 2;
                framesPerSecond = framesPerSecond / 2;
                recalcTimeScale();
            } else {
                exitTimeAccel();
            }
            break;
        case SCAN_ALT_V:
            /* Most likely `x = ++x & 3` in the original, which gives the same code but is undefined in
               standard C. */
            soundReduction = (++soundReduction, soundReduction & 3);
            strcpy(stringBuffer, "Sounds ");
            strcat(stringBuffer, itoa(3 - soundReduction, intStringTmp, 10));
            showTopMessage(stringBuffer);
            updateEngineSound();
            break;
        case SCAN_ALT_N:
            nightMode ^= 1;
            if (dacSupported != 0)
                setupDac();
            break;
        case SCAN_ALT_T:
            ownAircraftFlags ^= PLAYERF_TRAINING;
            if (ownAircraftFlags & PLAYERF_TRAINING) {
                commonInfo->trainingFlag |= 1;
            }
            break;
        case SCAN_S:
            weaponSlotIndex = 0;
            if (curCombatMode != WEAPONTYPE_AIR_TO_AIR)
                trackedTargetIsKilled = 0;
            curCombatMode = WEAPONTYPE_AIR_TO_AIR;
            showSelectedWeapon();
            break;
        case SCAN_M:
            weaponSlotIndex = 1;
            // BUGFIX: the type is set before it is checked, so trackedTargetIsKilled is never reset here.
            // The check should come first, as in SCAN_S and SCAN_G.
            curCombatMode = WEAPONTYPE_AIR_TO_AIR;
            if (curCombatMode != WEAPONTYPE_AIR_TO_AIR)
                trackedTargetIsKilled = 0;
            showSelectedWeapon();
            break;
        case SCAN_G:
            weaponSlotIndex = 2;
            if (curCombatMode != WEAPONTYPE_AIR_TO_GROUND)
                trackedTargetIsKilled = 0;
            curCombatMode = WEAPONTYPE_AIR_TO_GROUND;
            showSelectedWeapon();
            break;
        case SCAN_D:
            directorMode++;
            if (directorMode > 2)
                directorMode = 0;
            strcpy(stringBuffer, "Director ");
            if (directorMode != 0) {
                strcat(stringBuffer, itoa(directorMode, intStringTmp, 10));
            } else {
                strcat(stringBuffer, "off");
            }
            showTopMessage(stringBuffer);
            break;
        case SCAN_W:
            waypointIndex++;
            if (waypointIndex > WAYPT_BASE)
                waypointIndex = WAYPT_PRIMARY;
            switch (waypointIndex) {
            case WAYPT_PRIMARY:
                showTopMessage("Waypoint: Primary Target");
                break;
            case WAYPT_SECONDARY:
                showTopMessage("Waypoint: Secondary Target");
                break;
            case WAYPT_BASE:
                showTopMessage("Waypoint: Friendly Airbase");
                targetData[1].baseIdx = landingBaseIndex;
                break;
            }
            break;
        case SCAN_P:
            if (autopilotAltitude != 0) {
                autopilotAltitude = 0;
                showTopMessage("Autopilot off");
            } else {
                autopilotAltitude = (int16)scaledAltitude < 1000 ? 1000 : (int16)scaledAltitude;
                showTopMessage("Autopilot on");
            }
            break;
        case SCAN_T:
            groundTargetLock |= TARGETLOCK_NEXT;
            break;
        case SCAN_BACKSPACE:
            buttonKeys[0] = 1;
            break;
        case SCAN_ENTER:
            buttonKeys[1] = 1;
            break;
        case SCAN_SPACEBAR:
            curViewNo = VIEW_COCKPIT;
            break;
        case SCAN_F1:
            curViewNo = VIEW_FORWARD;
            break;
        case SCAN_F2:
            curViewNo = VIEW_LEFT;
            break;
        case SCAN_F3:
            curViewNo = VIEW_RIGHT;
            break;
        case SCAN_F4:
            curViewNo = VIEW_REAR;
            break;
        case SCAN_F5:
            curViewNo = VIEW_EXT_FOLLOW;
            break;
        case SCAN_F6:
            curViewNo = VIEW_EXT_DYNAMIC;
            break;
        case SCAN_F7:
            curViewNo = VIEW_EXT_SIDE;
            break;
        case SCAN_F8:
            curViewNo = VIEW_MISSILE;
            break;
        case SCAN_F9:
            curViewNo = VIEW_EXT_TARGET;
            break;
        case SCAN_F10:
            curViewNo = VIEW_TARGET;
            break;
        case SCAN_ESCAPE:
            if (ejected == 0) {
                makeSound(SOUND_EXPLOSION, 2);
                makeSound(SOUND_EJECT, 2);
                if ((abs(ourRoll) >> 5) + (abs(ourPitch) >> 5) + currentSpeedKnots > randomRange(500) + 500) {
                    // BUGFIX: landingType stays LANDING_CRASHED, so the debriefing says "Crashed" and can never show its
                    // "Bailed & Died". It should be set to LANDING_EJECTED here too.
                    finalizeMission(OUTCOME_EJECTION_FATAL);
                } else {
                    commonInfo->landingType = LANDING_EJECTED;
                }
                ejected = 1;
                pilotViewXMap = jetCoarsePosX;
                pilotViewYCoord = jetCoarsePosY;
                pilotViewZMap = scaledAltitude + 8;
            }
            break;
        }

        if (ownAircraftFlags & PLAYERF_TRAINING) {
            switch (scanCode) {
            case SCAN_ALT_R:
                resupplyAircraft();
                break;
            case SCAN_ALT_S:
                playerJetFinePosY += 0x20000L >> mapZoomLevel;
                break;
            case SCAN_ALT_X:
                playerJetFinePosY -= 0x20000L >> mapZoomLevel;
                break;
            case SCAN_ALT_Z:
                playerJetFinePosX -= 0x20000L >> mapZoomLevel;
                break;
            case SCAN_ALT_C:
                playerJetFinePosX += 0x20000L >> mapZoomLevel;
                break;
            }
        }

        if (ejected != 0) {
            curViewNo = VIEW_EJECT;
        }
    }

    if (fireCooldown > 0)
        fireCooldown--;

    if (readButton(1) != 0 && fireCooldown == 0) {
        fireWeapon();
        fireCooldown = 4;
    }

    switchIndicatorColor(LAMP_GEAR, (ownAircraftFlags & PLAYERF_GEAR_UP)           ? COLOR_RED
                                    : (currentSpeedKnots < 250 || (frameTick & 1)) ? COLOR_GREEN
                                                                                   : COLOR_LIGHTGREEN);

    switchIndicatorColor(LAMP_BRAKES, (ownAircraftFlags & PLAYERF_BRAKES) ? COLOR_YELLOW
                                      : (uint8)gfxModeUnset != 0          ? COLOR_CYAN
                                                                          : COLOR_GREEN);
}

/* voiceCueThresholds[0..2]: per-weapon digital-voice-cue thresholds (vs voiceDataSize). */
// BUGFIX: playVoiceCue(VOICECUE_SAFE_LANDING) reads past the end of this array.
const uint16 voiceCueThresholds[3] = {0x31F3, 0x4796, 0x5C92};

// ==== seg000:0xd9db ====

void showSelectedWeapon() {
    strcpy(stringBuffer, playerWeapons[weaponSlots[weaponSlotIndex].weaponIdx].longName);
    strcat(stringBuffer, weaponSlots[weaponSlotIndex].ammo == 0 ? " not available" : " armed");
    drawWeaponSelectMarker(weaponSlotIndex);
    showTopMessage(stringBuffer);
}

// ==== seg000:0xda35 ====
void makeSound(int16 soundId, int16 priority) {
    if (priority >= soundReduction) {
        if (ejected == 0 || priority > 1) {
            audio_playSound(soundId);
        }
    }
    updateEngineSound();
}

// ==== seg000:0xda5f ====
void playVoiceCue(int16 cue) {
    if (soundReduction < 2 && ejected == 0 &&
        voiceCueThresholds[cue] < voiceDataSize) {
        audio_playSample(cue);
    }
}

// ==== seg000:0xda8d ====
void updateEngineSound(void) {
    if (soundReduction != 0 || ejected != 0) {
        audio_engineDroneOff();
    } else {
        audio_engineDroneOn();
    }
}

// ==== seg000:0xdaae ====
void recalcTimeScale(void) {
    if (framesPerSecond > 15) {
        frameSyncWait = clampRange((9 - 120 / framesPerSecond) >> 1, 1, 4);
    } else {
        frameSyncWait = 0;
    }
    framesPerSecond = clampRange(framesPerSecond, 4 - timeAccelMode, 15);
    bulletEntryCount = clampRange(framesPerSecond << 1, 3, 16);
    alertStateFrames = 250 * framesPerSecond;
    escortsAlertTimerFloor = 200 * framesPerSecond;
}

// ==== seg000:0xdb2b ====
void setupLodDistances(void) {
    int16 lod;
    for (lod = 0; lod < 6; lod++) {
        lodDistances[lod] = 0x20 << (lod + (graphicsDetails > DETAIL_HIGH ? DETAIL_HIGH : graphicsDetails));
    }
    lodDistances[6] = lodDistances[5] + lodDistances[4];
    lodDistances[7] = clampRange(lodDistances[5] << 1, 0x1000, 9999);
    cullDistances[0] = (graphicsDetails > DETAIL_HIGH ? DETAIL_HIGH : graphicsDetails) * 3333 + 3333;
}

// ==== seg000:0xdb9c ====
void exitTimeAccel() {
    if (timeAccelMode == 2) {
        timeAccelMode = 1;
        framesPerSecond <<= 1;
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
void resetVideoMode(void) {
    callRegsSet.h.ah = 0;
    callRegsSet.h.al = 0x8D;
    int86(INT_VIDEO, &callRegsSet, &callRegsSet);
}
