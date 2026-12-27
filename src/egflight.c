#include "eg3dview.h"
#include "egcode.h"
#include "egdata.h"
#include "egflight.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egtacmap.h"
#include "egthreat.h"
#include "egtypes.h"
#include "egui.h"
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
void applyRotationDelta(const int16 *matA, const int16 *matB);
void computeAttitudeAngles(void);
void rebuildOrientation();
uint16 signedRatio16(int16, int16);
int16 valueToAngle(int16 value);
int16 complementAngle(int16 value);
void drawVectorShape(const int16 *shapeData);
void waitForKeyPress(void);

/* g_rollGeeTable: g-load lookup indexed by (abs(roll) >> 8) & 0x7f. Lowest near
   wings-level, peaking past 90 degrees of bank where lift bleeds off. */
extern const uint8 g_rollGeeTable[128] = {
    16, 16, 16, 16, 16, 16, 17, 17, 17, 17, 17, 17, 17, 17, 18, 18,
    18, 18, 18, 18, 18, 19, 19, 20, 20, 21, 22, 22, 23, 24, 25, 25,
    26, 27, 27, 28, 29, 29, 30, 31, 31, 32, 34, 36, 37, 39, 41, 43,
    44, 46, 48, 52, 56, 60, 64, 72, 80, 96, 112, 128, 144, 160, 176, 192,
    208, 192, 176, 160, 144, 128, 112, 96, 80, 72, 64, 60, 56, 52, 48, 46,
    44, 43, 41, 39, 37, 36, 34, 32, 31, 31, 30, 29, 29, 28, 27, 27,
    26, 25, 25, 24, 23, 22, 22, 21, 20, 20, 19, 19, 18, 18, 18, 18,
    18, 18, 18, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16};
int16 unusedFlightWord = 8;

/* g_orientMatrix: current 3x3 orientation matrix (Q15 identity init). */
int16 g_orientMatrix[9] = {0x7FFF, 0, 0, 0, 0x7FFF, 0, 0, 0, 0x7FFF};

/* Per-axis delta rotation matrices rebuilt each frame from sin/cos of the
   heading/pitch/roll change and composited into g_orientMatrix by applyRotationDelta.
   g_yawMatrix = yaw (Y axis), g_pitchMatrix = pitch (X axis), g_rollMatrix = roll
   (Z axis); the fixed 0x7FFF entry is the unchanged on-axis component. */
int16 g_yawMatrix[9] = {0, 0, 0, 0, 0x7FFF, 0, 0, 0, 0};
int16 g_pitchMatrix[9] = {0x7FFF, 0, 0, 0, 0, 0, 0, 0, 0};
int16 g_rollMatrix[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0x7FFF};

/* 3x3 rotation matrix scratch buffers (9 words): written by
 * multiplyMatrix3x3Far/buildRotationMatrixFar, read as [axis]/[3+axis]/[6+axis]. */
int16 g_matrixScratch[9] = {0};

/* player orientation/altitude view state, shared with the HUD. */
int16 g_ourHead = 0;
int16 g_ourPitch = 0;

/* 16-bit word-degree angles: arithmetic must wrap at 16 bits (e.g. 0x10000 - roll,
   -head). Keep these int16 so assignments wrap on store as the DOS build did. */
int16 g_ourRoll = 0;
/* g_playerViewAlt: g_altitude compressed: 1:1 up to 0x2000, half scale up
   to 0x4000, quarter scale above. */
int16 g_playerViewAlt = 0;

/* g_altitude: the player's true altitude, clamped to surfaceGroundHeight..60000. */
uint16 g_altitude = 0;
int16 unusedFlightState[3] = {12, 0, 0};
int16 g_rotationCounter = 0;
char g_rollWasNonzero = 0;
char unusedAttitudeFlag1 = 0;
char unusedAttitudeFlag2 = 1;
/* g_orientationDirty: orientation-dirty flag. Set when heading/pitch/roll change so the
   next frame rebuilds the rotation matrix; cleared by rebuildOrientation(). */
char g_orientationDirty = 0;
int16 unusedAttitudeWord = 0;

/* g_setThrust: player thrust setting. g_joyCalibTimer: a frame timer. */
int16 g_setThrust = 0;
int16 g_joyCalibTimer = 0;

void stepFlightModel(void) {
    int16 turnAngle, climbDiff, unusedL0, yaw, baseIdx, wayDir, pitchDelta, rollDelta, unusedO;
    char unusedN[4];
    int16 gust, thrustForce;
    char unusedE[4];
    int16 unusedF, headingErr, unusedI, landingSign, knotsLimit, oldAlt;
    char unusedL[10];
    int16 goalVelocity, horizVel, wayX, wayY, ringNo;

    (void)unusedL;
    (void)unusedL0;
    (void)unusedN;
    (void)unusedO;
    (void)unusedE;
    (void)unusedF;
    (void)unusedI;

    /* Put the aircraft on the ground, engine off, facing down the runway. */
    if (g_startState == 0) {
        // (MSC stores chained assignments right-to-left:
        // ref store order is thrust, setThrust, velocity, altitude, playerViewAlt, roll, pitch)
        g_ourPitch =
            g_ourRoll =
                g_playerViewAlt =
                    g_altitude =
                        airspeed =
                            g_setThrust =
                                g_curThrustVal = 0;

        if (gameVars->difficulty == DIFFICULTY_ROOKIE) {

            g_ourHead = ((playerMapYNow - (waypoints[1].mapY)) < 0x8000) ? 0 : 0x8000;
        } else {
            g_ourHead = (gameVars->theater == THEATER_DESERT_STORM)
                            ? 0                                       // If true, the result is 0
                            : ((gameVars->theater & 1) ? 0 : 0x8000); // Else, evaluate the second condition
        }

        if (targetObjectTable[targetData[0].viewIndex].flags & TARGETF_CARRIER) {
            *((uint8 *)&g_ourHead + 1) += 4;
        }

        rebuildOrientation();
        UpdateThrottleState();
        g_startState = 1;
    }

    /* Read one key per step and act on it. */
    lastKeyPress = 0;
    if (kbhit()) {
        lastKeyPress = _bios_keybrd(0);
        if (g_autopilotEngaged == 1) {
            g_cameraViewKind = (ViewMode)(g_autopilotEngaged = g_directorMode = 0);
        }
    }

    while (kbhit()) {
        _bios_keybrd(0); // Flush keyboard buffer
    }

    // Main key dispatch logic
    switch ((uint16)lastKeyPress) {
    case SCAN_MINUS:
        g_setThrust = clampRange(g_setThrust - 10, 0, 100);
        UpdateThrottleState();
        goto switch_break;
    case SCAN_EQUAL:
        g_setThrust = clampRange(g_setThrust + ((g_setThrust < 10) ? 5 : 10), 0, 100);
        UpdateThrottleState();
        *((uint8 *)&ownAircraftFlags) &= ~PLAYERF_BRAKES;
        goto switch_break;
    case SCAN_A:
        g_setThrust = 0x90;
        UpdateThrottleState();
        *((uint8 *)&ownAircraftFlags) &= ~PLAYERF_BRAKES;
        goto switch_break;
    case SCAN_SHIFT_EQUAL:
        g_setThrust = 100;
        UpdateThrottleState();
        *((uint8 *)&ownAircraftFlags) &= ~PLAYERF_BRAKES;
        goto post_key_B_check;
    case SCAN_SHIFT_MINUS:
        g_setThrust = 0;
        makeSound(SOUND_ENGINE_STOP, 0);
        UpdateThrottleState();
        goto switch_break;
    case SCAN_B:
        *((uint8 *)&ownAircraftFlags) ^= PLAYERF_BRAKES;
    post_key_B_check:
        if (!(*((uint8 *)&ownAircraftFlags) & PLAYERF_BRAKES) && surfaceGroundHeight != 0 && g_setThrust == 100) {
            airspeed = 1350;
            makeSound(SOUND_CATAPULT, 2);
        }
        goto switch_break;
    case SCAN_ALT_J:
        if (g_joyCalibTimer == 0) {
            centerJoystick();
            g_joyCalibTimer = 40;
        }
        goto switch_break;
    case SCAN_ALT_Q:
        finalizeMission(1);
        exitCode = 0;
        goto switch_break;
    case SCAN_ALT_B:
        if (g_hudVisible != 0) {
            gfx_copyRect(*g_pageFront, 0, 97, *g_pageOffscreen, 0, 97, 320, 103);
        }
        setDrawColor(COLOR_BLACK);
        fillRectBoth(0, 0, 319, 199);
        blitSprite(0, 0, 113, 55, 12, 7, 0);
        waitForKeyPress();
        if (g_hudVisible != 0) {
            gfx_copyRect(*g_pageOffscreen, 0, 97, *g_pageFront, 0, 97, 320, 103);
            gfx_copyRect(*g_pageOffscreen, 0, 97, *g_pageBack, 0, 97, 320, 103);
            UpdateThrottleState();
        }
        goto switch_break;
    case SCAN_ALT_P:
        waitForKeyPress();
        goto switch_break;
    }

switch_break:
    if (g_joyCalibTimer != 0) {
        g_joyCalibTimer--;
    }

    if (g_setThrust != 0 && g_curThrustVal == 0) {
        makeSound(SOUND_ENGINE_START, 2);
    }

    /* Turn the stick position into roll and pitch input. */
    if (g_inputDisabled != 0) {
        joyAxes[0] = 0;
        joyAxes[1] = 0;
    } else {
        if (commonInfo->setupUseJoy != 0) {
            pollJoystick();
        } else {

            // temp_si = g_kbdSensitivity + 1;
            joyAxes[0] = (uint8)(((int16)((uint8)g_joyRawX - 0x80) * (g_kbdSensitivity + 1)) / 3) - 0x80;

            joyAxes[1] = (uint8)(((int16)((uint8)g_joyRawY - 0x80) * (g_kbdSensitivity + 1)) / 3) - 0x80;
        }
    }

    stickRollDemand = ((uint16)joyAxes[0] >> 4) - 8;
    if (stickRollDemand < 0) stickRollDemand++;

    g_stickPitchUp = ((uint16)joyAxes[1] >> 4) - 8;
    if (g_stickPitchUp < 0) g_stickPitchUp++;

    stickRollDemand = -((abs(stickRollDemand) + 2) * stickRollDemand) * 2;
    g_stickPitchUp *= 6;
    if (g_stickPitchUp < 0) {
        g_stickPitchUp /= 2;
    }

    if (surfaceGroundHeight == g_playerViewAlt && g_stickPitchUp < 0 && g_ourPitch <= 0) {
        g_stickPitchUp = 0;
    }

    /* Raise a forgotten gear at speed, and brake when parked with the engine off. */
    if (g_flightKnots > 350 && !(*((uint8 *)&ownAircraftFlags) & PLAYERF_GEAR_UP) && g_gearDownArmed != 0) {
        g_gearDownArmed = 0;
        *((uint8 *)&ownAircraftFlags) |= PLAYERF_GEAR_UP;
        hudMessage("Landing gear raised");
        makeSound(SOUND_GEAR, 2);
    }

    if (surfaceGroundHeight == g_playerViewAlt && g_setThrust == 0 && !(*((uint8 *)&ownAircraftFlags) & PLAYERF_BRAKES)) {
        *((uint8 *)&ownAircraftFlags) |= PLAYERF_BRAKES;
        hudMessage("Brakes on");
    }

    if (stickRollDemand != 0 || g_stickPitchUp != 0) {
        g_autopilotAltitude = 0;
    }

    /* Autopilot: steer to the waypoint and hold g_autopilotAltitude. */
    if (g_autopilotAltitude != 0) {
        headingErr = (g_autopilotEngaged != 0) ? ((missionFrameTick & 0xF) << 8) - 0x800
                                               : 0;

        headingErr = clampValue((int16)(headingErr - g_ourHead + g_waypointAngle), -5120, 0x1400) * 2;

        stickRollDemand = -clampRange((int16)(headingErr - g_ourRoll) >> 6, -24, 24);

        climbDiff = clampValue(((g_autopilotAltitude - g_playerViewAlt) << 4) - rollPitchTrim, -5120, 0xC00);

        g_stickPitchUp = clampRange((climbDiff - g_ourPitch) >> 7, -8, 8);

        /* Landing base: line up with the runway, then control descent, throttle, brakes and gear. */
        if (waypointIndex == 3) {
            landingSign = g_takeoffNorthDir;
            baseIdx = targetData[1].viewIndex;

            wayX = targetObjectTable[baseIdx].mapX - playerPlaneTacmapX;
            wayY = targetObjectTable[baseIdx].mapY - playerMapYNow;

            if (!(targetObjectTable[baseIdx].flags & TARGETF_CARRIER)) {
                landingSign = -signOf(wayY);
            }

            wayY += ((targetObjectTable[baseIdx].flags & TARGETF_CARRIER) ? 30 : 0x40) * landingSign;

            headingErr = abs((int16)g_ourHead);
            if (landingSign == -1) {
                wayX = -wayX;
                wayY = -wayY;
                headingErr = abs((int16)(g_ourHead - 0x8000));
            }

            climbDiff = clampRange((abs(wayX) + abs(wayY)) * 2 + headingErr / 32, 50, 0x1000);
            if (climbDiff < 0x1000) {
                exitTimeAccel();
            }

            if (targetObjectTable[baseIdx].flags & TARGETF_CARRIER) {
                climbDiff += 100;
            }

            if (g_inLandingCorridor != 0 && abs(headingErr) < 0x200) {
                climbDiff = -20;
            }

            wayY = targetObjectTable[baseIdx].mapY + (((targetObjectTable[baseIdx].flags & TARGETF_CARRIER) ? 28 : 56) * landingSign);

            wayY += clampRange((abs(wayX) * 4) + (headingErr / 16), 0, 0xC00) * landingSign;

            *((uint8 *)&ownAircraftFlags) &= ~PLAYERF_BRAKES;

            if (headingErr > 0x4000) {
                wayX = targetObjectTable[baseIdx].mapX;
                climbDiff = 0x1000;
            } else {
                wayX = targetObjectTable[baseIdx].mapX + (landingSign * wayX * 2);
                if (g_setThrust * 80 < g_flightKnots) {
                    *((uint8 *)&ownAircraftFlags) |= PLAYERF_BRAKES;
                }
            }

            wayDir = computeBearing(wayX - playerPlaneTacmapX, playerMapYNow - wayY);
            knotsLimit = g_flightKnots / 16;

            headingErr = clampValue((int16)(wayDir - g_ourHead), (-knotsLimit) << 8, knotsLimit << 8) * 2;

            if (g_inLandingCorridor != 0) {
                headingErr = 0;
            }

            stickRollDemand = -clampRange((int16)(headingErr - g_ourRoll) >> 6, -32, 32);

            g_setThrust = clampRange((abs(headingErr) / 256) + (climbDiff / 64), 35, 80);
            UpdateThrottleState();

            climbDiff = clampValue(((climbDiff - g_playerViewAlt) >> 3) + (rollPitchTrim >> 7), -24, 24);

            g_stickPitchUp = clampRange(climbDiff - (g_ourPitch >> 7), -16, 16);

            if (g_flightKnots < 350) {
                *((uint8 *)&ownAircraftFlags) &= ~PLAYERF_GEAR_UP;
            }

            if (surfaceGroundHeight == g_playerViewAlt) {
                g_setThrust = 0;
                stickRollDemand = 0;
                ownAircraftFlags |= PLAYERF_BRAKES;
                g_stickPitchUp = 0;
            }
        }
    }
    /* Shake the controls at speed near the ground, or with the gear down. */
    if (gameVars->flightRealism != 0) {
        gust = ((int32)g_flightKnots * (1000 - g_playerViewAlt)) >> 15;
    } else {
        gust = 0;
    }

    if (!(ownAircraftFlags & PLAYERF_GEAR_UP)) {
        gust += clampRange((g_flightKnots - 200) >> 5, 0, 32);
    }

    if (gust > 0 && ((uint16)surfaceGroundHeight) < ((uint16)g_playerViewAlt)) {
        stickRollDemand += randomRange(gust) - (gust >> 1);
        g_stickPitchUp += (randomRange(gust) - (gust >> 1)) >> 1;
    }

    /* Below the hardest flight realism, pull the nose up when too low. */
    if ((ownAircraftFlags & PLAYERF_GEAR_UP) && g_stickPitchUp <= 0 && ((uint16)stallSpeedScaled) < ((uint16)airspeed) && gameVars->flightRealism < 2 && abs((int16)g_ourRoll) < 0x3000 && shotFiredFlag == 0) {
        climbDiff = ((((rollPitchTrim) - (g_ourPitch)) >> 2) - g_playerViewAlt + 300) >> 2;
        if (climbDiff > 0) {
            g_stickPitchUp = clampRange(climbDiff, 0, 32);
        }
    }

    /* After ejecting, tumble the empty aircraft and move the pilot's seat. */
    if (g_ejectSequence != 0) {
        stickRollDemand = 0x40;

        g_stickPitchUp = (abs((int16)g_ourRoll) > 0x4000) ? 0x10 : -8; // pitch_input_modifier

        // g_ejectSequence++;
        g_crashCameraPosZ += clampRange(
            -(++g_ejectSequence - 0x20),
            (int16)0xFF00 / g_frameRateScaling,
            (int16)0x80 / g_frameRateScaling);
        // g_crashCameraPosZ += stall_decay_effect;

        if (g_crashCameraPosZ < 0) {
            g_crashCameraPosZ = 0;
            if ((missionFrameTick & 7) == 0) {
                finalizeMission(0);
            }
        }

        if (g_playerViewAlt == 0 && g_smokeSourceIdx == -1) {
            g_smokeSourceIdx = 0;
            targetObjectTable[0].mapX = playerPlaneTacmapX;
            targetObjectTable[0].mapY = playerMapYNow;
            ourHitGridX = playerPlaneTacmapX;
            g_lastHitSitePosY = playerMapYNow;
            g_hitSiteAlt = 0;
            explosionShakeTimer = -8;
            makeSound(SOUND_EXPLOSION, 2);
            airspeed =
                g_setThrust = 0;
        }

        if ((g_ejectSequence & 0xFFFC) == 0x10 && (frameTick & 3) == 1) {
            g_smokeSourceIdx = -1;

            ringNo = ((uint16)frameTick / 2) & 7;

            g_particles[ringNo].posX = playerPlaneTacmapX;
            g_particles[ringNo].posY = playerMapYNow;
            g_particles[ringNo].alt = g_playerViewAlt;

            g_particles[ringNo].spin = randomRange(0x20) << 11;

            g_smokeParticleSlot = ringNo;
            ourHitGridX = playerPlaneTacmapX;
            g_lastHitSitePosY = playerMapYNow;
            g_hitSiteAlt = g_playerViewAlt;
            explosionShakeTimer = -8;
            makeSound(SOUND_BIG_EXPLOSION, 2);

            g_ourPitch = -0x4000;
            g_orientationDirty = 1;
        }
    }

    /* Battle damage limits the thrust. */
    if (gunDamageTally != 0) {
        if (g_setThrust > -((gunDamageTally * 4) - 0x90)) {
            g_setThrust = -((gunDamageTally * 4) - 0x90);
            if (g_setThrust < 0)
                g_setThrust = 0;
            UpdateThrottleState();
        }
    }

    /* Spool the engine towards the throttle setting and burn fuel. */
    g_curThrustVal += ((g_setThrust - g_curThrustVal) / 4) / g_frameRateScaling;
    if (g_setThrust > g_curThrustVal) g_curThrustVal++;
    if (g_setThrust < g_curThrustVal) g_curThrustVal = g_setThrust;

    if ((((uint16)frameTick) % ((uint16)(g_frameRateScaling << 1))) == 0 && g_setThrust != 0 && g_autopilotEngaged == 0) {
        g_fuelRemaining -= ((g_setThrust * g_setThrust) / 750) + 2;
        drawFuelGauge();
    }

    if (g_fuelRemaining <= 0) {
        g_curThrustVal = 0;
        g_fuelRemaining = 0;
    }

    /* G load from bank and pull, limited to 8 G, and its HUD readout. */
    g_currentGeeLoad = g_rollGeeTable[(abs((int16)g_ourRoll) >> 8) & 0x7f];
    if (((uint16)surfaceGroundHeight) < ((uint16)g_playerViewAlt)) {
        g_currentGeeLoad += g_stickPitchUp / 2;
    }

    if (g_currentGeeLoad > 0x80) {
        g_currentGeeLoad = 0x80;
        g_stickPitchUp = clampRange(0x80 - g_rollGeeTable[(abs((int16)g_ourRoll) >> 8) & 0x7f], 0, g_stickPitchUp);
    }

    strcpy(g_geesLabelBuf, itoa(g_currentGeeLoad / 16, stringBuffer, 10));
    strcat(g_geesLabelBuf, ".");

    strcat(g_geesLabelBuf, itoa((abs(g_currentGeeLoad) & 0xF) >> 1, stringBuffer, 10));
    strcat(g_geesLabelBuf, "G");

    /* Speed from thrust, climb, altitude, fuel weight and drag, with the stall speed and the
       nose-up trim that follow from it. */
    thrustForce = ((int32)(g_curThrustVal - sinMul(g_ourPitch, 80)) * 800L) / 100L;

    g_minimumSafeSpeed = 100;
    thrustForce = ((((uint16)g_playerViewAlt >> 7) + 0x0400) * (int32)(thrustForce & thrustForce)) >> 10; // speedCalc & speedCalc folds to a plain load but ranks the operand "heavy", so the shift-expr is evaluated/pushed first like the ref

    g_minimumSafeSpeed = ((int32)100 * (uint32)((g_altitude >> 6) + 0x0400)) >> 10;

    thrustForce = ((int32)thrustForce) * ((int32)(-((g_fuelRemaining >> 9) - 100))) / (int32)90;

    thrustForce = (((int32)thrustForce) * ((int32)(128 - g_currentGeeLoad))) >> 7;

    g_minimumSafeSpeed = ((int32)isqrt(g_currentGeeLoad * 4) * (int32)g_minimumSafeSpeed) >> 3;
    g_minimumSafeSpeed = abs(g_minimumSafeSpeed);

    if (!(*((uint8 *)&ownAircraftFlags) & PLAYERF_GEAR_UP)) {
        thrustForce -= thrustForce >> 3;
    }

    stallSpeedScaled = g_minimumSafeSpeed * 27;
    goalVelocity = clampRange(thrustForce, 0, 899) * 27;

    airspeed += ((((int32)goalVelocity - airspeed) / 16) / (int32)g_frameRateScaling);

    g_ourLiftForce = ((int32)stallSpeedScaled * 3072) / (abs(airspeed) + 1);
    if ((uint16)g_ourLiftForce > 0x2000) g_ourLiftForce = 0x2000;

    rollPitchTrim = cosMul(g_ourRoll, g_ourLiftForce - 0x300);

    if (*((uint8 *)&ownAircraftFlags) & PLAYERF_BRAKES) {
        if (surfaceGroundHeight == g_playerViewAlt) {
            airspeed -= (-((gameVars->flightRealism * 8) - 32) * 27) / g_frameRateScaling;
            if (surfaceGroundHeight != 0 && (uint16)airspeed < 0x1B0) {
                airspeed = 0;
            }
        } else {
            airspeed -= ((uint16)airspeed >> 4) / g_frameRateScaling;
        }
    }

    if ((uint16)airspeed > 0xAFC8) airspeed = 0;

    horizVel = cosMul(g_ourPitch, airspeed);
    g_flightKnots = (uint16)airspeed / 27;

    audio_setEnginePitch(g_flightKnots, g_curThrustVal);

    yaw = (((int32)sinMul(g_ourRoll, g_currentGeeLoad << 4)) << 7) / ((int32)((int16)((uint16)airspeed >> 9) + 0x20));

    yaw = cosMul(g_ourPitch, yaw);

    if (surfaceGroundHeight == g_playerViewAlt) {
        yaw = (stickRollDemand * -1) << 6;
        stickRollDemand = 0;
        if (g_flightKnots < g_minimumSafeSpeed) {
            g_stickPitchUp = 0;
        }
    }

    if (abandonedPlaneNoseDown != 0) {
        g_stickPitchUp = -0x400 - g_ourPitch;
        // (ref stores velocity then setThrust; chains store right-to-left)
        g_setThrust =
            airspeed = 0;
    }

    /* Rotate by the roll and pitch input, and by the turn that comes from banking. */
    rollDelta = (((int32)stickRollDemand) << 7) / ((int32)g_frameRateScaling);
    if (rollDelta != 0) {
        g_rollMatrix[0] = g_rollMatrix[4] = cosine(rollDelta);
        g_rollMatrix[1] = sine(rollDelta);
        g_rollMatrix[3] = -g_rollMatrix[1];
        applyRotationDelta(g_orientMatrix, g_rollMatrix);
    }

    pitchDelta = (int16)((int32)g_stickPitchUp << 7) / g_frameRateScaling;
    if (pitchDelta != 0) {
        g_pitchMatrix[4] = g_pitchMatrix[8] = cosine(pitchDelta);
        g_pitchMatrix[7] = sine(pitchDelta);
        g_pitchMatrix[5] = -g_pitchMatrix[7];
        applyRotationDelta(g_orientMatrix, g_pitchMatrix);
    }

    turnAngle = yaw / g_frameRateScaling;
    if (turnAngle != 0) {
        g_yawMatrix[0] = g_yawMatrix[8] = cosine(turnAngle);
        g_yawMatrix[2] = sine(turnAngle);
        g_yawMatrix[6] = -g_yawMatrix[2];
        applyRotationDelta(g_yawMatrix, g_orientMatrix);
    }

    computeAttitudeAngles();

    /* Drop the nose below stall speed. */
    if ((uint16)stallSpeedScaled > (uint16)airspeed && (uint16)surfaceGroundHeight < (uint16)g_playerViewAlt) {
        g_ourPitch -= ((uint16)stallSpeedScaled - (uint16)airspeed) >> ((gameVars->flightRealism == 2 || gunDamageTally > 8) ? 1 : 2);
        g_orientationDirty = 1;
        if (g_ourPitch < 0 || (uint16)g_playerViewAlt < 200) {
            makeSound(SOUND_STALL, 1);
        }
    }

    /* On the ground, keep the wings level and the nose from dropping. */
    if (surfaceGroundHeight == g_playerViewAlt) {
        if (g_ourRoll != 0) {
            g_ourRoll = 0;
            g_orientationDirty = 1;
        }
        if (g_ourPitch < 0 || (g_ourPitch > 0 && g_flightKnots < g_minimumSafeSpeed)) {
            if (abandonedPlaneNoseDown == 0) {
                g_ourPitch = 0;
            }
            g_orientationDirty = 1;
        }
    }

    abandonedPlaneNoseDown = 0;

    ladderGeeFlag[0] = ((abs(g_ourPitch)) - (abs((int16)g_ourRoll) / 2) > 0x1000) ? 1 : 0;

    if (g_orientationDirty) {
        rebuildOrientation();
    }

    /* Move the aircraft. */
    oldAlt = g_altitude;
    g_climbDescentRate = fixedMulQ14((((uint16)airspeed) / 10), sine(g_ourPitch - rollPitchTrim));

    if (g_autoLandingActive == 0) {
        g_altitude += (g_climbDescentRate / g_frameRateScaling);

        g_playerWorldX += fixedMulQ14(horizVel, sine(g_ourHead)) / 10 / g_frameRateScaling;

        g_playerPlaneWorldNorth += fixedMulQ14(horizVel, cosine(g_ourHead)) / 10 / g_frameRateScaling;
    }

    if ((uint16)g_altitude > 0xf230 || (uint16)g_altitude < (uint16)surfaceGroundHeight) {
        g_altitude = surfaceGroundHeight;
    }
    if (g_altitude > 0xEA60) g_altitude = 0xEA60;

    if (g_altitude < 0x2000) {
        g_playerViewAlt = g_altitude;
    } else if (g_altitude < 0x4000) {
        g_playerViewAlt = ((g_altitude - 0x2000) >> 1) + 0x2000;
    } else {
        g_playerViewAlt = ((g_altitude - 0x4000) >> 2) + 0x3000;
    }

    /* Touchdown: a hard, gear-up or banked landing is a crash. */
    if (surfaceGroundHeight == g_playerViewAlt) {
        if (oldAlt > surfaceGroundHeight && g_inLandingCorridor != 0) {
            makeSound(SOUND_TOUCHDOWN, 2);
            // temp_bx = landingBaseIndex << 4;

            if (((((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) ? 0x100 : 0x80) < ((int16)(-g_climbDescentRate * g_difficulty) / 2))) ||
                ((gameVars->flightRealism != 0 &&
                  (((ownAircraftFlags & PLAYERF_GEAR_UP) != 0) ||
                   (((int16)abs(g_ourRoll)) > (int16)((0x30 / (g_difficulty + 1)) << 8)))))) {
                makeSound(SOUND_BIG_EXPLOSION, 2);
                waitFrameSync(60);
                finalizeMission(5);
            }
        }
        g_climbDescentRate = 0;
    }

    /* Keep the last 16 steps for the delayed cameras and the seeker circle. */
    ringNo = frameTick & 0xF;
    g_camSnapshots[ringNo].heading = g_ourHead;
    g_camSnapshots[ringNo].pitch = g_ourPitch;
    g_camSnapshots[ringNo].roll = g_ourRoll;
    *(int32 *)&g_camSnapshots[ringNo].worldX = g_playerWorldX;
    *(int32 *)&g_camSnapshots[ringNo].worldY = g_playerPlaneWorldNorth;
    g_camSnapshots[ringNo].alt = g_playerViewAlt;

    /* Offset the seeker circle by how far the aircraft turned during the missile's flight time. */
    if (g_activeWeaponId == WEAPONTYPE_AIR_TO_AIR) {
        if (g_airTargetLock >= 0) {
            ringNo = clampRange((rangeApprox(playerPlaneTacmapX - mapPlaneList[g_airTargetLock].posX, playerMapYNow - mapPlaneList[g_airTargetLock].posY) * g_frameRateScaling) >> 8, 0, 12);

        } else {
            ringNo = g_frameRateScaling - 1;
        }

        ringNo = (frameTick - ringNo) & 0xF;

        headingErr = g_ourHead - g_camSnapshots[ringNo].heading;
        climbDiff = g_ourPitch - g_camSnapshots[ringNo].pitch;

        g_seekerCirclePosX = cosMul(g_ourRoll, ((-headingErr) >> 2)) + sinMul(g_ourRoll, (climbDiff >> 2));

        airMissileSeekerY = sinMul(g_ourRoll, (headingErr >> 2)) + cosMul(g_ourRoll, (climbDiff >> 1));
    }
}

void applyRotationDelta(const int16 *matA, const int16 *matB) {
    int16 p, a;

    g_rotationCounter++;
    if (!(*(char *)&g_rotationCounter & 7)) {
        g_orientationDirty = 1;
    }
    multiplyMatrix3x3Far(matA, matB, g_matrixScratch);
    memcpy(g_orientMatrix, g_matrixScratch, 18);
}

// BUGFIX: two cases give the wrong heading or roll:
// - None of the sign checks below handle a cosine term of exactly 0 with a negative sine term, so due west
//   reads as east, and a roll of -90 degrees as +90. They should test for < 0 and >= 0.
// - signedRatio16() gives 0x8000 when both values are equal, which abs() leaves negative. valueToAngle()
//   then returns -90 degrees, so due east can read as west with the nose up or down. The ratio should be
//   limited to 0x7fff.
void computeAttitudeAngles(void) {
    int16 cosPitch;

    g_ourPitch = valueToAngle(-g_orientMatrix[5]);
    cosPitch = cosine(g_ourPitch);
    if (cosPitch != 0) {
        if (abs(g_orientMatrix[2]) < 0x5a81) {
            g_ourHead = valueToAngle(abs((int16)signedRatio16(g_orientMatrix[2], cosPitch)));
        } else {
            g_ourHead = complementAngle(abs((int16)signedRatio16(g_orientMatrix[8], cosPitch)));
        }
        if (g_orientMatrix[2] <= 0 && g_orientMatrix[8] < 0) {
            (*((char *)&g_ourHead + 1)) += 0x80;
        }
        if (g_orientMatrix[2] > 0 && g_orientMatrix[8] < 0) {
            g_ourHead = 0x8000 - g_ourHead;
        }
        if (g_orientMatrix[2] < 0 && g_orientMatrix[8] > 0) {
            g_ourHead = -g_ourHead;
        }
        if (abs(g_orientMatrix[3]) < 0x5a81) {
            g_ourRoll = valueToAngle(abs((int16)signedRatio16(g_orientMatrix[3], cosPitch)));
        } else {
            g_ourRoll = complementAngle(abs((int16)signedRatio16(g_orientMatrix[4], cosPitch)));
        }
        if (g_orientMatrix[3] <= 0 && g_orientMatrix[4] < 0) {
            *((char *)&g_ourRoll + 1) += 0x80;
        }
        if (g_orientMatrix[3] > 0 && g_orientMatrix[4] < 0) {
            g_ourRoll = 0x8000 - g_ourRoll;
        }
        if (g_orientMatrix[3] < 0 && g_orientMatrix[4] > 0) {
            /* Force MSC to emit sub ax, ax; sub ax, g_ourRoll. */
            g_ourRoll = 0x10000 - g_ourRoll;
        }
    } else {
        g_ourRoll = 0;
        g_ourHead = valueToAngle(g_orientMatrix[1]);
        if (g_orientMatrix[3] <= 0 && g_orientMatrix[4] < 0) {
            (*((char *)&g_ourHead + 1)) += 0x80;
        }
        if (g_orientMatrix[3] > 0 && g_orientMatrix[4] < 0) {
            g_ourHead = 0x8000 - g_ourHead;
        }
        if (g_orientMatrix[3] < 0 && g_orientMatrix[4] > 0) {
            g_ourHead = -g_ourHead;
        }
    }
    if (g_ourPitch > 0x38e3 && g_ourPitch < 0x4001) {
        g_orientationDirty = 1;
    }
    if (g_ourPitch < (int16)0xc71d && g_ourPitch > (int16)0xbfff) {
        g_orientationDirty = 1;
    }
    if (g_rollWasNonzero != 0 && g_ourRoll == 0) {
        g_orientationDirty = 1;
    }
}

void rebuildOrientation() {
    buildRotationMatrixFar(g_orientMatrix, g_ourHead, g_ourPitch, g_ourRoll);
    g_orientationDirty = 0;
    g_rotationCounter = 0;
}

uint16 signedRatio16(int16 numerator, int16 denominator) { /* Original: IntDiv(A,B). Divide two signed 15-bit fractions. */
    char denominatorSign, numSign;
    int32 absNumerator;
    int32 absDenominator;

    numSign = 1;
    denominatorSign = 1;

    /* Divide two signed 15-bit fractions, then restore the combined sign. */
    if (numerator < 0) numSign = -1;
    if (denominator < 0) denominatorSign = -1;
    absNumerator = (int32)(numerator < 0 ? -numerator : numerator);
    absDenominator = (int32)(denominator < 0 ? -denominator : denominator);
    return (uint16)((uint16)((((uint32)(uint16)absNumerator) << 16) / absDenominator >> 1)) * (uint16)(int16)numSign * (uint16)(int16)denominatorSign;
done:;
}

#define ASIN_TABLE_SHIFT 9
#define WORD_DEGREE_STEP 256

int16 valueToAngle(int16 value) { /* Original: Iasin(A). Return 16-bit word-degree arcsin by table interpolation. */
    int16 angle, absVal, tableSpan, tablePos;
    if (value == (int16)0x8000) return (int16)0xc000;
    absVal = abs(value);
    tablePos = (absVal >> ASIN_TABLE_SHIFT) + 1;
    for (; tablePos >= 0; tablePos--) {
        if (g_angleLut[tablePos] <= absVal) {
            tableSpan = g_angleLut[tablePos + 1] - g_angleLut[tablePos];
            angle = (int16)((int32)(absVal - g_angleLut[tablePos]) * WORD_DEGREE_STEP / (int32)tableSpan) + tablePos * WORD_DEGREE_STEP;
            break;
        }
    }
    if (value < 0) {
        angle = -angle;
    }
    return angle;
}

int16 complementAngle(int16 value) { /* Original: Iacos(A). Return 16-bit word-degree arccos as quarter-turn minus arcsin. */
    enum { WORD_DEGREES_QUARTER_TURN = 0x4000 };
    return WORD_DEGREES_QUARTER_TURN - valueToAngle(value);
}

int16 isqrt(int16 value) { /* Original: Sqrt(N). Return integer square root using Newton iteration. */
    int16 quotient, estimate;
    /* Integer square root using Newton iteration seeded from value >> 2. */
    value = abs(value);
    if (value < 4) {
        return 1;
    }
    estimate = value >> 2;
    do {
        quotient = value / estimate;
        estimate = (estimate + quotient) >> 1;
    } while (abs(estimate - quotient) > 1);
    return estimate;
}

int16 g_hudBottomY = 108;
/* g_rearViewShape: vector-shape display list for drawVectorShape (two outlined boxes,
   colors 7 and 8). Each sub-shape is a color word, then x,y point pairs, ended
   by -1; a trailing -1 terminates the list. */
extern const int16 g_rearViewShape[21] = {
    7, 0x53, 0x15, 0x49, 0x5E, 0x53, 0x5E, 0x53, 0x15, -1,
    8, 0xF1, 0x15, 0xFB, 0x5E, 0xF1, 0x5E, 0xF1, 0x15, -1, -1};
ViewMode g_lastViewKey = VIEW_COCKPIT;

/* Places the camera for the current view, switches the cockpit art when the view changes, and draws. */
void renderFrame() {
    int16 camDist, camOffset, viewRange, savedCamDist, dx, snapshotNo, dy;
    camEyeX = g_viewTargetX = g_playerWorldX;
    camWorldY = g_playerPlaneWorldNorth;
    g_viewTargetY = 0x100000 - g_playerPlaneWorldNorth;
    camWorldZ = g_playerViewAlt + 0x18;
    g_viewTargetZ = g_playerViewAlt;
    camDist = g_externalCamDist = clampRange(g_externalCamDist, 2, 8);
    switch (g_cameraViewKind) {
    case VIEW_COCKPIT:
    case VIEW_FORWARD:
        g_eyeHeadingAngle = g_ourHead;
        lookPitchAngle = g_ourPitch;
        currentViewBank = g_ourRoll;
        break;
    case VIEW_REAR:
        g_eyeHeadingAngle = g_ourHead + 0x8000;
        lookPitchAngle = -g_ourPitch;
        currentViewBank = -g_ourRoll;
        break;
    case VIEW_RIGHT:
        g_eyeHeadingAngle = g_ourHead + 0x4000;
        lookPitchAngle = -g_ourRoll;
        currentViewBank = g_ourPitch;
        break;
    case VIEW_LEFT:
        g_eyeHeadingAngle = g_ourHead - 0x4000;
        lookPitchAngle = g_ourRoll;
        currentViewBank = -g_ourPitch;
        break;
    case VIEW_EXT_DYNAMIC:
        snapshotNo = (frameTick - ((g_frameRateScaling + 1) / 2) - 1) & 0xf;
        g_eyeHeadingAngle = g_camSnapshots[snapshotNo].heading;
        lookPitchAngle = g_camSnapshots[snapshotNo].pitch;
        currentViewBank = g_camSnapshots[snapshotNo].roll;
        camEyeX = g_camSnapshots[snapshotNo].worldX;
        camWorldY = g_camSnapshots[snapshotNo].worldY;
        camWorldZ = g_camSnapshots[snapshotNo].alt;
        break;
    case VIEW_EXT_SIDE:
        g_eyeHeadingAngle = g_ourHead - 0x4000;
        lookPitchAngle = 0;
        currentViewBank = 0;
        camEyeX = sinMul(g_ourHead + 0x4000, 0x18 << camDist) + g_playerWorldX;
        camWorldY = cosMul(g_ourHead + 0x4000, 0x18 << camDist) + g_playerPlaneWorldNorth;
        break;
    case VIEW_EXT_UNUSED:
        g_eyeHeadingAngle = 0x8000;
        lookPitchAngle = 0;
        currentViewBank = 0;
        camWorldY = (0x18 << camDist) + g_playerPlaneWorldNorth;
        break;
    case VIEW_EXT_FOLLOW:
        g_eyeHeadingAngle = g_ourHead;
        lookPitchAngle = 0;
        currentViewBank = 0;
        camEyeX = sinMul(g_ourHead + 0x8000, 0x18 << camDist) + g_playerWorldX;
        camWorldY = cosMul(g_ourHead + 0x8000, 0x18 << camDist) + g_playerPlaneWorldNorth;
        camWorldZ = (4 << camDist) + g_playerViewAlt;
        break;
    case VIEW_EXT_TARGET:
    case VIEW_MISSILE:
    case VIEW_TARGET:
        if (g_cameraViewKind != VIEW_MISSILE) {
            if (g_activeWeaponId == WEAPONTYPE_AIR_TO_AIR) {
                // XXX: test byte ptr g_airTargetLock, 80h -> check which byte is tested, other byte ptr instructions in this routine
                if (!(g_airTargetLock & 0x80)) viewTargetObj = g_airTargetLock + VIEWOBJ_AIRCRAFT;
            } else {
                if (!(g_groundTargetLock & 0x80)) viewTargetObj = g_groundTargetLock + VIEWOBJ_TARGET;
            }
        } else {
            if (g_directorMode == 0) viewTargetObj = firedMissileSlot;
        }
        savedCamDist = camDist;
        if (!(viewTargetObj & VIEWOBJ_TARGET)) {
            if (!(viewTargetObj & VIEWOBJ_AIRCRAFT)) {
                if (g_projectiles[viewTargetObj].ttl != 0) {
                    g_viewTargetX = (uint32)(g_projectiles[viewTargetObj].mapX) << 5;
                    g_viewTargetY = (uint32)(g_projectiles[viewTargetObj].mapY) << 5;
                    g_viewTargetZ = g_projectiles[viewTargetObj].alt;
                } else {
                    g_projectiles[viewTargetObj].heading = g_ourHead;
                    g_projectiles[viewTargetObj].pitch = g_ourPitch;
                    if (g_directorMode != 0) g_cameraViewKind = VIEW_EXT_FOLLOW;
                }
                camDist = 5;
            } else {
                g_viewTargetX = mapPlaneList[viewTargetObj & VIEWOBJ_AIRCRAFT_MASK].worldX;
                g_viewTargetY = mapPlaneList[viewTargetObj & VIEWOBJ_AIRCRAFT_MASK].worldY;
                g_viewTargetZ = mapPlaneList[viewTargetObj & VIEWOBJ_AIRCRAFT_MASK].alt;
                camDist = 5;
            }
        } else {
            g_viewTargetX = (uint32)targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].mapX << 5;
            g_viewTargetY = (uint32)targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].mapY << 5;
            g_viewTargetZ = targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].flags & TARGETF_CARRIER ? 200 : 50;
            camDist = 7;
            if (g_autopilotEngaged != 0 && g_directorEventDeadline == -1) camDist = 6;
        }
        if (g_directorMode == 0) camDist = savedCamDist;
        dx = (g_viewTargetX >> 5) - playerPlaneTacmapX;
        dy = (g_viewTargetY >> 5) - playerMapYNow;
        viewRange = rangeApprox(dx, dy);
        g_eyeHeadingAngle = computeBearing(dx, -dy);
        lookPitchAngle = -computeBearing((g_viewTargetZ - g_playerViewAlt) >> 5, viewRange);
        currentViewBank = 0;
        camOffset = cosMul(lookPitchAngle, 0x18 << camDist);
        if (viewTargetObj & (VIEWOBJ_AIRCRAFT | VIEWOBJ_TARGET) || g_directorMode != 0) {
            if (g_cameraViewKind == VIEW_EXT_TARGET) {
                camEyeX = sinMul(g_eyeHeadingAngle + 0x8000, camOffset) + g_playerWorldX;
                camWorldY = cosMul(g_eyeHeadingAngle + 0x8000, camOffset) + g_playerPlaneWorldNorth;
                camWorldZ = sinMul(lookPitchAngle, 0x18 << camDist) + (4 << camDist) + g_playerViewAlt;
                lookPitchAngle = -lookPitchAngle;
            } else {
                camEyeX = sinMul(g_eyeHeadingAngle, camOffset) + g_viewTargetX;
                camWorldY = cosMul(g_eyeHeadingAngle, camOffset) - g_viewTargetY + 0x100000;
                camWorldZ = (4 << camDist) - sinMul(lookPitchAngle, 0x18 << camDist) + g_viewTargetZ;
                if (viewTargetObj & VIEWOBJ_TARGET && targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].flags & TARGETF_CARRIER && camWorldZ < 132) {
                    camWorldZ = 132;
                }
                g_eyeHeadingAngle += 0x8000;
            }
        } else {
            g_eyeHeadingAngle = g_projectiles[viewTargetObj].heading;
            lookPitchAngle = g_projectiles[viewTargetObj].pitch - 0x400;
            camOffset = cosMul(lookPitchAngle, 0x10 << camDist);
            camEyeX = g_viewTargetX - sinMul(g_eyeHeadingAngle, camOffset);
            camWorldY = 0x100000 - (cosMul(g_eyeHeadingAngle, camOffset) + g_viewTargetY);
            camWorldZ = g_viewTargetZ - sinMul(lookPitchAngle, 0x10 << camDist);
        }
        break;
    case VIEW_EJECT:
        lookPitchAngle = 0xf400;
        currentViewBank = 0;
        camEyeX = (int32)crashViewpointMapX << 5;
        camWorldY = (0x8000 - (int32)g_crashCameraPosY) << 5;
        camWorldZ = g_crashCameraPosZ;
        break;
    }
    if (abs(lookPitchAngle) > 0x4000 || lookPitchAngle == (int16)0x8000) {
        lookPitchAngle = 0x8000 - lookPitchAngle;
        g_eyeHeadingAngle += 0x8000;
        currentViewBank = 0x8000 - currentViewBank;
    }
    if (g_cameraViewKind == VIEW_COCKPIT) {
        memcpy(camOrientMatrix, g_orientMatrix, 18);
    } else {
        buildRotationMatrixFar(camOrientMatrix, g_eyeHeadingAngle, lookPitchAngle, currentViewBank);
    }
    camWorldZ = camWorldZ < 0x10 ? 0x10 : camWorldZ;
    snapshotNo = g_hudVisible;
    g_hudVisible = (g_cameraViewKind & VIEWF_NO_COCKPIT) == 0;
    if (snapshotNo != g_hudVisible) {
        gfx_waitRetrace();
        if (g_hudVisible != 0) {
            gfx_nop23();
            // the pointer arguments are probably rastports, RectCopy?
            gfx_copyRect(*g_pageOffscreen, 0, 97, *g_pageFront, 0, 97, 320, 103);
            gfx_copyRect(*g_pageOffscreen, 0, 97, *g_pageBack, 0, 97, 320, 103);
            UpdateThrottleState();
            drawWeaponAmmo();
            drawWeaponSelectMarker(missileSpecIndex);
            if (g_leftMfdDisplayPage == MAPMODE_MAP) {
                redrawTacMap(playerPlaneTacmapX, playerMapYNow);
            }
            g_groundTargetLock = g_airTargetLock = 0xffff;
            fillPanelBox(3, 3);
            g_lockedTargetWasKilled = 0;
        } else {
            gfx_copyRect(*g_pageFront, 0, 97, *g_pageOffscreen, 0, 97, 320, 103);
        }
    }
    if (g_cameraViewKind != g_lastViewKey) {
        if (g_cameraViewKind == VIEW_LEFT || g_cameraViewKind == VIEW_RIGHT || g_cameraViewKind == VIEW_REAR) {
            gfx_waitRetrace();
            if (gfx_getModecode() == GFX_MODE_VGA) {
                openShowPic(g_cameraViewKind == VIEW_LEFT ? "256Left.Pic" : g_cameraViewKind == VIEW_RIGHT ? "256Right.Pic"
                                                                                                           : "256Rear.Pic",
                            *g_pageFront);
            } else {
                openShowPic(g_cameraViewKind == VIEW_LEFT ? "Left.Pic" : g_cameraViewKind == VIEW_RIGHT ? "Right.Pic"
                                                                                                        : "Rear.Pic",
                            *g_pageFront);
            }
            gfx_copyRect(*g_pageFront, 0, 97, *g_pageBack, 0, 97, 320, 103);
            g_pageFront[8] = g_pageBack[8] = 96;
        } else {
            g_pageFront[8] = g_pageBack[8] = g_hudVisible != 0 ? 96 : 199;
        }
        g_lastViewKey = g_cameraViewKind;
    }
    g_horizonGroundColor = g_world3dData[47];
    *(uint8 *)(&skyFillNo) = 3;
    if (g_currentDetailValue == DETAIL_LOW && commonInfo->gfxModeNum != 0) {
        g_horizonGroundColor = 3;
        *(uint8 *)(&skyFillNo) = 0x0b;
    }
    loadColorPalette(g_nightMode);
    *(uint8 *)(&g_posVisibleFlag) = 0;
    render3DView(-g_eyeHeadingAngle, lookPitchAngle, currentViewBank, camEyeX, camWorldY, (int32)camWorldZ, 0, 0, 320, g_pageFront[8] + 1);
    g_extraScaleShift = 0;
    previousPositionShown = g_posVisibleFlag;
    if (g_cameraViewKind == VIEW_REAR) {
        drawVectorShape(g_rearViewShape);
        gfx_setColor(COLOR_WHITE);
        g_lineX1 = 241;
        g_lineY1 = 21;
        g_lineX2 = 251;
        g_lineY2 = 94;
        drawClipLineGlobal();
        g_lineX1 = 83;
        g_lineY1 = 21;
        g_lineX2 = 73;
        g_lineY2 = 94;
        drawClipLineGlobal();
        gfx_nop23();
        snapshotNo = g_currentDrawPage;
        g_currentDrawPage = gfx_getDisplayPage();
        blitSprite(107, 48, 209, 0, 111, 47, 0);
        blitSprite(65, 95, 125, 54, 195, 2, 0);
        g_currentDrawPage = snapshotNo;
    }
    gfx_flipPage();
    g_hudBottomY = (g_infoDisplayKind == PANEL_TRACKCAM || g_leftMfdDisplayPage == MAPMODE_RADAR || g_hudVisible == 0) ? 200 : 97;
}

void UpdateThrottleState(void) {
    if (g_hudVisible != 0) {
        setDrawColor(COLOR_BLACK);
#ifdef BUGFIX
        fillRectBoth(212, 127, 222, 175);
#else
        fillRectBoth(212, 127, 222, 175, 0xc4);
#endif
        setDrawColor(COLOR_LIGHTRED);
        fillRectBoth(212, -(g_setThrust / 3 - 175), 222, 175);
        if (100 < g_setThrust) {
            setDrawColor(COLOR_YELLOW);
            fillRectBoth(212, -(g_setThrust / 3 - 175), 222, 142);
        }
    }
}
void drawFuelGauge(void) {
    if (g_hudVisible == 0) {
        return;
    }
    setDrawColor(COLOR_BLACK);
    fillRectBoth(5, 109, 10, 152);
    setDrawColor(g_fuelRemaining > 2000 ? COLOR_GREEN : COLOR_YELLOW);
    fillRectBoth(5, -(g_fuelRemaining / 250 - 152), 10, 152);
}

void drawVectorShape(const int16 *shapeData) {
    while (*shapeData != -1) {
        gfx_setColor(colorLut[*shapeData++]);
        resetScanlineSpans();
        shapeData += 2;
        while (*shapeData != -1) {
            g_lineX1 = shapeData[-2];
            g_lineY1 = shapeData[-1];
            g_lineX2 = *shapeData++;
            g_lineY2 = *shapeData++;
            clipAndRasterizeEdge();
        }
        flushSpanDirtyRect();
        shapeData++;
    }
}

void waitForKeyPress(void) {
    int16 savedTiming;

    audio_engineDroneOff();
    savedTiming = g_frameTimingAccum;
loop:
    while (kbhit() == 0);
    if (_bios_keybrd(0) == SCAN_ALT_P)
        goto loop;
    updateEngineSound();
    g_frameTimingAccum = savedTiming;
}
