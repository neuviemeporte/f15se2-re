#include "eg3dview.h"
#include "egcode.h"
#include "egdata.h"
#include "egflight.h"
#include "egframe.h"
#include "egkeys.h"
#include "egmath.h"
#include "egdraw.h"
#include "egtacmap.h"
#include "egtypes.h"
#include "egscope.h"
#include "slot.h"
#include "const.h"
#include "comm.h"

#include <dos.h>
#include <conio.h>
#include <bios.h>
#include <stdlib.h>
#include <string.h>

/* The thrust the engines give, follows throttle with a delay */
int16 jetThrottleSpeed;
/* The G load, in 1/16 G */
int16 totalAccelX16;
uint16 stallSpeedScaled;
/* Where the camera was in the last frames, for the delayed view */
struct ViewSnapshot oldSnapshotsRing[16];
uint16 trimAngleOfAttack;
int16 lookPitchAngle;
int16 stickRollDemand;
int32 lookTargetWorldX;
int32 lookTargetWorldY;
int16 lookTargetWorldZ;
int16 lookHeadingAngle;

/* Private helpers for this translation unit. */
void applyRotationDelta(const int16 *matA, const int16 *matB);
void computeAttitudeAngles(void);
void rebuildOrientation();
int16 divideQ15(int16, int16);
int16 arcsine(int16 value);
int16 arccosine(int16 value);
void drawVectorShape(const int16 *shapeData);
void pauseUntilKey(void);

/* rollGeeTable: g-load lookup indexed by (abs(roll) >> 8) & 0x7f. Lowest near
   wings-level, peaking past 90 degrees of bank where lift bleeds off. */
const uint8 rollGeeTable[128] = {
    16, 16, 16, 16, 16, 16, 17, 17, 17, 17, 17, 17, 17, 17, 18, 18,
    18, 18, 18, 18, 18, 19, 19, 20, 20, 21, 22, 22, 23, 24, 25, 25,
    26, 27, 27, 28, 29, 29, 30, 31, 31, 32, 34, 36, 37, 39, 41, 43,
    44, 46, 48, 52, 56, 60, 64, 72, 80, 96, 112, 128, 144, 160, 176, 192,
    208, 192, 176, 160, 144, 128, 112, 96, 80, 72, 64, 60, 56, 52, 48, 46,
    44, 43, 41, 39, 37, 36, 34, 32, 31, 31, 30, 29, 29, 28, 27, 27,
    26, 25, 25, 24, 23, 22, 22, 21, 20, 20, 19, 19, 18, 18, 18, 18,
    18, 18, 18, 17, 17, 17, 17, 17, 17, 17, 17, 16, 16, 16, 16, 16};
int16 unusedFlightWord = 8;

/* orientMatrix: current 3x3 orientation matrix (Q15 identity init). */
int16 orientMatrix[9] = {0x7FFF, 0, 0, 0, 0x7FFF, 0, 0, 0, 0x7FFF};

/* Per-axis delta rotation matrices rebuilt each frame from sin/cos of the
   heading/pitch/roll change and composited into orientMatrix by applyRotationDelta.
   yawMatrix = yaw (Y axis), pitchMatrix = pitch (X axis), rollMatrix = roll
   (Z axis); the fixed 0x7FFF entry is the unchanged on-axis component. */
int16 yawMatrix[9] = {0, 0, 0, 0, 0x7FFF, 0, 0, 0, 0};
int16 pitchMatrix[9] = {0x7FFF, 0, 0, 0, 0, 0, 0, 0, 0};
int16 rollMatrix[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0x7FFF};

/* 3x3 rotation matrix scratch buffers (9 words): written by
 * multiplyMatrix3x3Far/buildRotationMatrixFar, read as [axis]/[3+axis]/[6+axis]. */
int16 matrixScratch[9] = {0};

/* player orientation/altitude view state, shared with the HUD. */
int16 ourHeading = 0;
int16 ourPitch = 0;

/* 16-bit word-degree angles: arithmetic must wrap at 16 bits (e.g. 0x10000 - roll,
   -head). Keep these int16 so assignments wrap on store as the DOS build did. */
int16 ourRoll = 0;
/* scaledAltitude: altitude compressed: 1:1 up to 0x2000, half scale up
   to 0x4000, quarter scale above. */
uint16 scaledAltitude = 0;

/* altitude: the player's true altitude, clamped to surfaceGroundHeight..60000. */
uint16 altitude = 0;
int16 unusedFlightState[3] = {12, 0, 0};
int16 rotationCounter = 0;
char rollWasNonzero = 0;
char unusedAttitudeFlag1 = 0;
char unusedAttitudeFlag2 = 1;
/* orientationDirty: orientation-dirty flag. Set when heading/pitch/roll change so the
   next frame rebuilds the rotation matrix; cleared by rebuildOrientation(). */
char orientationDirty = 0;
int16 unusedAttitudeWord = 0;
int16 joyElevatorDemand;

/* throttle: throttle setting, which jetThrottleSpeed follows. joyCalibTimer: a frame timer. */
int16 throttle = 0;
int16 joyCalibTimer = 0;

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
    if (gameStartup == 0) {
        // (MSC stores chained assignments right-to-left:
        // ref store order is thrust, throttle, velocity, altitude, scaledAltitude, roll, pitch)
        ourPitch =
            ourRoll =
                scaledAltitude =
                    altitude =
                        airspeed =
                            throttle =
                                jetThrottleSpeed = 0;

        if (gameVars->difficulty == DIFFICULTY_ROOKIE) {

            ourHeading = ((jetCoarsePosY - (waypoints[WAYPT_PRIMARY].mapY)) < 0x8000) ? BEARING_NORTH : BEARING_SOUTH;
        } else {
            ourHeading = (gameVars->theater == THEATER_DESERT_STORM)
                            ? BEARING_NORTH
                            : ((gameVars->theater & 1) ? BEARING_NORTH : BEARING_SOUTH);
        }

        if (targetObjectTable[targetData[0].baseIdx].flags & TARGETF_CARRIER) {
            ourHeading += 0x400;
        }

        rebuildOrientation();
        drawThrottleGauge();
        gameStartup = 1;
    }

    /* Read one key per step and act on it. */
    lastKeyPress = 0;
    if (kbhit()) {
        lastKeyPress = _bios_keybrd(_KEYBRD_READ);
        if (demoMode == 1) {
            demoMode = directorMode = 0;
            curViewNo = VIEW_COCKPIT;
        }
    }

    while (kbhit()) {
        _bios_keybrd(_KEYBRD_READ); // Flush keyboard buffer
    }

    // Main key dispatch logic
    switch (lastKeyPress) {
    case SCAN_MINUS:
        throttle = clampRange(throttle - 10, 0, 100);
        drawThrottleGauge();
        break;
    case SCAN_EQUAL:
        throttle = clampRange(throttle + ((throttle < 10) ? 5 : 10), 0, 100);
        drawThrottleGauge();
        ownAircraftFlags &= ~PLAYERF_BRAKES;
        break;
    case SCAN_A:
        throttle = THROTTLE_AFTERBURNER;
        drawThrottleGauge();
        ownAircraftFlags &= ~PLAYERF_BRAKES;
        break;
    case SCAN_SHIFT_EQUAL:
        throttle = 100;
        drawThrottleGauge();
        ownAircraftFlags &= ~PLAYERF_BRAKES;
        goto post_key_B_check;
    case SCAN_SHIFT_MINUS:
        throttle = 0;
        makeSound(SOUND_ENGINE_STOP, 0);
        drawThrottleGauge();
        break;
    case SCAN_B:
        ownAircraftFlags ^= PLAYERF_BRAKES;
    post_key_B_check:
        if (!(ownAircraftFlags & PLAYERF_BRAKES) && surfaceGroundHeight != 0 && throttle == 100) {
            airspeed = 50 * AIRSPEED_PER_KNOT;
            makeSound(SOUND_CATAPULT, 2);
        }
        break;
    case SCAN_ALT_J:
        if (joyCalibTimer == 0) {
            centerJoystick();
            joyCalibTimer = 40;
        }
        break;
    case SCAN_ALT_Q:
        finalizeMission(OUTCOME_CRASHED);
        exitCode = 0;
        break;
    case SCAN_ALT_B:
        if (cockpitVisible != 0) {
            gfx_copyRect(pageFront->page, 0, COCKPIT_TOP, pageOffscreen->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
        }
        setDrawColor(COLOR_BLACK);
        fillRectBoth(0, 0, SCREEN_MAXX, SCREEN_MAXY);
        blitSprite(0, 0, 113, 55, 12, 7, 0);
        pauseUntilKey();
        if (cockpitVisible != 0) {
            gfx_copyRect(pageOffscreen->page, 0, COCKPIT_TOP, pageFront->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
            gfx_copyRect(pageOffscreen->page, 0, COCKPIT_TOP, pageBack->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
            drawThrottleGauge();
        }
        break;
    case SCAN_ALT_P:
        pauseUntilKey();
        break;
    }

    if (joyCalibTimer != 0) {
        joyCalibTimer--;
    }

    if (throttle != 0 && jetThrottleSpeed == 0) {
        makeSound(SOUND_ENGINE_START, 2);
    }

    /* Turn the stick position into roll and pitch input. */
    if (inputDisabled != 0) {
        joyAxes[0] = 0;
        joyAxes[1] = 0;
    } else {
        if (commonInfo->setupUseJoy != 0) {
            pollJoystick();
        } else {

            // temp_si = kbdSensitivity + 1;
            joyAxes[0] = (uint8)(((int16)(joyRawX - 0x80) * (kbdSensitivity + 1)) / 3) - 0x80;

            joyAxes[1] = (uint8)(((int16)(joyRawY - 0x80) * (kbdSensitivity + 1)) / 3) - 0x80;
        }
    }

    stickRollDemand = (joyAxes[0] >> 4) - 8;
    if (stickRollDemand < 0) stickRollDemand++;

    joyElevatorDemand = (joyAxes[1] >> 4) - 8;
    if (joyElevatorDemand < 0) joyElevatorDemand++;

    stickRollDemand = -((abs(stickRollDemand) + 2) * stickRollDemand) * 2;
    joyElevatorDemand *= 6;
    if (joyElevatorDemand < 0) {
        joyElevatorDemand /= 2;
    }

    if (surfaceGroundHeight == scaledAltitude && joyElevatorDemand < 0 && ourPitch <= 0) {
        joyElevatorDemand = 0;
    }

    /* Raise a forgotten gear at speed, and brake when parked with the engine off. */
    if (currentSpeedKnots > 350 && !(ownAircraftFlags & PLAYERF_GEAR_UP) && gearAutoRaiseArmed != 0) {
        gearAutoRaiseArmed = 0;
        ownAircraftFlags |= PLAYERF_GEAR_UP;
        showTopMessage("Landing gear raised");
        makeSound(SOUND_GEAR, 2);
    }

    if (surfaceGroundHeight == scaledAltitude && throttle == 0 && !(ownAircraftFlags & PLAYERF_BRAKES)) {
        ownAircraftFlags |= PLAYERF_BRAKES;
        showTopMessage("Brakes on");
    }

    if (stickRollDemand != 0 || joyElevatorDemand != 0) {
        autopilotAltitude = 0;
    }

    /* Autopilot: steer to the waypoint and hold autopilotAltitude. */
    if (autopilotAltitude != 0) {
        headingErr = (demoMode != 0) ? ((missionFrameTick & 0xF) << 8) - 0x800
                                               : 0;

        headingErr = clampValue((int16)(headingErr - ourHeading + navBearingAngle), -5120, 0x1400) * 2;

        stickRollDemand = -clampRange((int16)(headingErr - ourRoll) >> 6, -24, 24);

        climbDiff = clampValue(((autopilotAltitude - scaledAltitude) << 4) - flightPathPitchOffset, -5120, 0xC00);

        joyElevatorDemand = clampRange((climbDiff - ourPitch) >> 7, -8, 8);

        /* Landing base: line up with the runway, then control descent, throttle, brakes and gear. */
        if (waypointIndex == WAYPT_BASE) {
            landingSign = startYDirection;
            baseIdx = targetData[1].baseIdx;

            wayX = targetObjectTable[baseIdx].mapX - jetCoarsePosX;
            wayY = targetObjectTable[baseIdx].mapY - jetCoarsePosY;

            if (!(targetObjectTable[baseIdx].flags & TARGETF_CARRIER)) {
                landingSign = -signOf(wayY);
            }

            wayY += ((targetObjectTable[baseIdx].flags & TARGETF_CARRIER) ? 30 : 0x40) * landingSign;

            headingErr = abs(ourHeading);
            if (landingSign == -1) {
                wayX = -wayX;
                wayY = -wayY;
                headingErr = abs((int16)(ourHeading - BEARING_SOUTH));
            }

            climbDiff = clampRange((abs(wayX) + abs(wayY)) * 2 + headingErr / 32, 50, 0x1000);
            if (climbDiff < 0x1000) {
                exitTimeAccel();
            }

            if (targetObjectTable[baseIdx].flags & TARGETF_CARRIER) {
                climbDiff += 100;
            }

            if (inLandingCorridor != 0 && abs(headingErr) < 0x200) {
                climbDiff = -20;
            }

            wayY = targetObjectTable[baseIdx].mapY + (((targetObjectTable[baseIdx].flags & TARGETF_CARRIER) ? 28 : 56) * landingSign);

            wayY += clampRange((abs(wayX) * 4) + (headingErr / 16), 0, 0xC00) * landingSign;

            ownAircraftFlags &= ~PLAYERF_BRAKES;

            if (headingErr > 0x4000) {
                wayX = targetObjectTable[baseIdx].mapX;
                climbDiff = 0x1000;
            } else {
                wayX = targetObjectTable[baseIdx].mapX + (landingSign * wayX * 2);
                if (throttle * 80 < currentSpeedKnots) {
                    ownAircraftFlags |= PLAYERF_BRAKES;
                }
            }

            wayDir = computeBearing(wayX - jetCoarsePosX, jetCoarsePosY - wayY);
            knotsLimit = currentSpeedKnots / 16;

            headingErr = clampValue((int16)(wayDir - ourHeading), (-knotsLimit) << 8, knotsLimit << 8) * 2;

            if (inLandingCorridor != 0) {
                headingErr = 0;
            }

            stickRollDemand = -clampRange((int16)(headingErr - ourRoll) >> 6, -32, 32);

            throttle = clampRange((abs(headingErr) / 256) + (climbDiff / 64), 35, 80);
            drawThrottleGauge();

            climbDiff = clampValue(((int16)(climbDiff - scaledAltitude) >> 3) + (flightPathPitchOffset >> 7), -24, 24);

            joyElevatorDemand = clampRange(climbDiff - (ourPitch >> 7), -16, 16);

            if (currentSpeedKnots < 350) {
                ownAircraftFlags &= ~PLAYERF_GEAR_UP;
            }

            if (surfaceGroundHeight == scaledAltitude) {
                throttle = 0;
                stickRollDemand = 0;
                ownAircraftFlags |= PLAYERF_BRAKES;
                joyElevatorDemand = 0;
            }
        }
    }
    /* Shake the controls at speed near the ground, or with the gear down. */
    if (gameVars->flightRealism != 0) {
        gust = ((int32)currentSpeedKnots * (int16)(1000 - scaledAltitude)) >> 15;
    } else {
        gust = 0;
    }

    if (!(ownAircraftFlags & PLAYERF_GEAR_UP)) {
        gust += clampRange((currentSpeedKnots - 200) >> 5, 0, 32);
    }

    if (gust > 0 && surfaceGroundHeight < scaledAltitude) {
        stickRollDemand += randomRange(gust) - (gust >> 1);
        joyElevatorDemand += (randomRange(gust) - (gust >> 1)) >> 1;
    }

    /* Below the hardest flight realism, pull the nose up when too low. */
    if ((ownAircraftFlags & PLAYERF_GEAR_UP) && joyElevatorDemand <= 0 && stallSpeedScaled < airspeed && gameVars->flightRealism < 2 && abs(ourRoll) < 0x3000 && shotFiredFlag == 0) {
        climbDiff = (int16)(((flightPathPitchOffset - ourPitch) >> 2) - scaledAltitude + 300) >> 2;
        if (climbDiff > 0) {
            joyElevatorDemand = clampRange(climbDiff, 0, 32);
        }
    }

    /* After ejecting, tumble the empty aircraft and move the pilot's seat. */
    if (ejected != 0) {
        stickRollDemand = 0x40;

        joyElevatorDemand = (abs(ourRoll) > 0x4000) ? 0x10 : -8; // pitch_input_modifier

        // ejected++;
        pilotViewZMap += clampRange(
            0x20 - ++ejected,
            (int16)0xFF00 / framesPerSecond,
            (int16)0x80 / framesPerSecond);
        // pilotViewZMap += stall_decay_effect;

        if (pilotViewZMap < 0) {
            pilotViewZMap = 0;
            if ((missionFrameTick & 7) == 0) {
                finalizeMission(OUTCOME_SURVIVED);
            }
        }

        if (scaledAltitude == 0 && smokeSourceIdx == -1) {
            smokeSourceIdx = 0;
            targetObjectTable[0].mapX = jetCoarsePosX;
            targetObjectTable[0].mapY = jetCoarsePosY;
            recentBlastSiteXPos = jetCoarsePosX;
            recentBlastSiteYPos = jetCoarsePosY;
            recentBlastSiteZPos = 0;
            detonationAnimTimer = -8;
            makeSound(SOUND_EXPLOSION, 2);
            airspeed =
                throttle = 0;
        }

        if ((ejected & 0xFFFC) == 0x10 && (frameTick & 3) == 1) {
            smokeSourceIdx = -1;

            ringNo = ((uint16)frameTick / 2) & 7;

            particles[ringNo].mapX = jetCoarsePosX;
            particles[ringNo].mapY = jetCoarsePosY;
            particles[ringNo].alt = scaledAltitude;

            particles[ringNo].spin = randomRange(0x20) << 11;

            smokeParticleSlot = ringNo;
            recentBlastSiteXPos = jetCoarsePosX;
            recentBlastSiteYPos = jetCoarsePosY;
            recentBlastSiteZPos = scaledAltitude;
            detonationAnimTimer = -8;
            makeSound(SOUND_BIG_EXPLOSION, 2);

            ourPitch = -0x4000;
            orientationDirty = 1;
        }
    }

    /* Battle damage limits the thrust. */
    if (gunDamageTally != 0) {
        if (throttle > THROTTLE_AFTERBURNER - gunDamageTally * 4) {
            throttle = THROTTLE_AFTERBURNER - gunDamageTally * 4;
            if (throttle < 0)
                throttle = 0;
            drawThrottleGauge();
        }
    }

    /* Spool the engine towards the throttle setting and burn fuel. */
    jetThrottleSpeed += ((throttle - jetThrottleSpeed) / 4) / framesPerSecond;
    if (throttle > jetThrottleSpeed) jetThrottleSpeed++;
    if (throttle < jetThrottleSpeed) jetThrottleSpeed = throttle;

    if ((((uint16)frameTick) % ((uint16)(framesPerSecond << 1))) == 0 && throttle != 0 && demoMode == 0) {
        fuelRemaining -= ((throttle * throttle) / 750) + 2;
        drawFuelGauge();
    }

    if (fuelRemaining <= 0) {
        jetThrottleSpeed = 0;
        fuelRemaining = 0;
    }

    /* G load from bank and pull, limited to 8 G, and its HUD readout. */
    totalAccelX16 = rollGeeTable[(abs(ourRoll) >> 8) & 0x7f];
    if (surfaceGroundHeight < scaledAltitude) {
        totalAccelX16 += joyElevatorDemand / 2;
    }

    if (totalAccelX16 > 0x80) {
        totalAccelX16 = 0x80;
        joyElevatorDemand = clampRange(0x80 - rollGeeTable[(abs(ourRoll) >> 8) & 0x7f], 0, joyElevatorDemand);
    }

    strcpy(geeLoadMsg, itoa(totalAccelX16 / 16, stringBuffer, 10));
    strcat(geeLoadMsg, ".");

    strcat(geeLoadMsg, itoa((abs(totalAccelX16) & 0xF) >> 1, stringBuffer, 10));
    strcat(geeLoadMsg, "G");

    /* Speed from thrust, climb, altitude, fuel weight and drag, with the stall speed and the
       nose-up trim that follow from it. */
    thrustForce = ((int32)(jetThrottleSpeed - sinMul(ourPitch, 80)) * 800L) / 100L;

    slowestLevelAirspeed = 100;
    thrustForce = ((int32)thrustForce * ((scaledAltitude >> 7) + 0x0400)) >> 10;

    slowestLevelAirspeed = ((int32)slowestLevelAirspeed * ((altitude >> 6) + 0x0400)) >> 10;

    thrustForce = ((int32)thrustForce) * ((int32)(100 - (fuelRemaining >> 9))) / (int32)90;

    thrustForce = (((int32)thrustForce) * ((int32)(128 - totalAccelX16))) >> 7;

    slowestLevelAirspeed = ((int32)isqrt(totalAccelX16 * 4) * (int32)slowestLevelAirspeed) >> 3;
    slowestLevelAirspeed = abs(slowestLevelAirspeed);

    if (!(ownAircraftFlags & PLAYERF_GEAR_UP)) {
        thrustForce -= thrustForce >> 3;
    }

    stallSpeedScaled = slowestLevelAirspeed * AIRSPEED_PER_KNOT;
    goalVelocity = clampRange(thrustForce, 0, 899) * AIRSPEED_PER_KNOT;

    airspeed += ((((int32)goalVelocity - (int16)airspeed) / 16) / (int32)framesPerSecond);

    trimAngleOfAttack = ((int32)(int16)stallSpeedScaled * 3072) / (abs((int16)airspeed) + 1);
    if (trimAngleOfAttack > 0x2000) trimAngleOfAttack = 0x2000;

    flightPathPitchOffset = cosMul(ourRoll, trimAngleOfAttack - 0x300);

    if (ownAircraftFlags & PLAYERF_BRAKES) {
        if (surfaceGroundHeight == scaledAltitude) {
            airspeed -= ((32 - gameVars->flightRealism * 8) * AIRSPEED_PER_KNOT) / framesPerSecond;
            if (surfaceGroundHeight != 0 && airspeed < 16 * AIRSPEED_PER_KNOT) {
                airspeed = 0;
            }
        } else {
            airspeed -= (airspeed >> 4) / framesPerSecond;
        }
    }

    if (airspeed > 45000U) airspeed = 0;

    horizVel = cosMul(ourPitch, airspeed);
    currentSpeedKnots = airspeed / AIRSPEED_PER_KNOT;

    audio_setEnginePitch(currentSpeedKnots, jetThrottleSpeed);

    yaw = (((int32)sinMul(ourRoll, totalAccelX16 << 4)) << 7) / ((int32)((int16)(airspeed >> 9) + 0x20));

    yaw = cosMul(ourPitch, yaw);

    if (surfaceGroundHeight == scaledAltitude) {
        yaw = (stickRollDemand * -1) << 6;
        stickRollDemand = 0;
        if (currentSpeedKnots < slowestLevelAirspeed) {
            joyElevatorDemand = 0;
        }
    }

    if (arrestingWireSnagged != 0) {
        joyElevatorDemand = -0x400 - ourPitch;
        // (ref stores velocity then throttle; chains store right-to-left)
        throttle =
            airspeed = 0;
    }

    /* Rotate by the roll and pitch input, and by the turn that comes from banking. */
    rollDelta = (((int32)stickRollDemand) << 7) / ((int32)framesPerSecond);
    if (rollDelta != 0) {
        rollMatrix[0] = rollMatrix[4] = cosine(rollDelta);
        rollMatrix[1] = sine(rollDelta);
        rollMatrix[3] = -rollMatrix[1];
        applyRotationDelta(orientMatrix, rollMatrix);
    }

    pitchDelta = (int16)((int32)joyElevatorDemand << 7) / framesPerSecond;
    if (pitchDelta != 0) {
        pitchMatrix[4] = pitchMatrix[8] = cosine(pitchDelta);
        pitchMatrix[7] = sine(pitchDelta);
        pitchMatrix[5] = -pitchMatrix[7];
        applyRotationDelta(orientMatrix, pitchMatrix);
    }

    turnAngle = yaw / framesPerSecond;
    if (turnAngle != 0) {
        yawMatrix[0] = yawMatrix[8] = cosine(turnAngle);
        yawMatrix[2] = sine(turnAngle);
        yawMatrix[6] = -yawMatrix[2];
        applyRotationDelta(yawMatrix, orientMatrix);
    }

    computeAttitudeAngles();

    /* Drop the nose below stall speed. */
    if (stallSpeedScaled > airspeed && surfaceGroundHeight < scaledAltitude) {
        ourPitch -= (stallSpeedScaled - airspeed) >> ((gameVars->flightRealism == 2 || gunDamageTally > 8) ? 1 : 2);
        orientationDirty = 1;
        if (ourPitch < 0 || scaledAltitude < 200) {
            makeSound(SOUND_STALL, 1);
        }
    }

    /* On the ground, keep the wings level and the nose from dropping. */
    if (surfaceGroundHeight == scaledAltitude) {
        if (ourRoll != 0) {
            ourRoll = 0;
            orientationDirty = 1;
        }
        if (ourPitch < 0 || (ourPitch > 0 && currentSpeedKnots < slowestLevelAirspeed)) {
            if (arrestingWireSnagged == 0) {
                ourPitch = 0;
            }
            orientationDirty = 1;
        }
    }

    arrestingWireSnagged = 0;

    pitchLadderVisible[0] = ((abs(ourPitch)) - (abs(ourRoll) / 2) > 0x1000) ? 1 : 0;

    if (orientationDirty) {
        rebuildOrientation();
    }

    /* Move the aircraft. */
    oldAlt = altitude;
    climbRateY = fixedMulQ15Round(airspeed / 10, sine(ourPitch - flightPathPitchOffset));

    if (autoLandingActive == 0) {
        altitude += (climbRateY / framesPerSecond);

        playerJetFinePosX += fixedMulQ15Round(horizVel, sine(ourHeading)) / 10 / framesPerSecond;

        playerJetFinePosY += fixedMulQ15Round(horizVel, cosine(ourHeading)) / 10 / framesPerSecond;
    }

    if (altitude > 62000U || altitude < surfaceGroundHeight) {
        altitude = surfaceGroundHeight;
    }
    if (altitude > 60000U) altitude = 60000U;

    if (altitude < 0x2000) {
        scaledAltitude = altitude;
    } else if (altitude < 0x4000) {
        scaledAltitude = ((altitude - 0x2000) >> 1) + 0x2000;
    } else {
        scaledAltitude = ((altitude - 0x4000) >> 2) + 0x3000;
    }

    /* Touchdown: a hard, gear-up or banked landing is a crash. */
    if (surfaceGroundHeight == scaledAltitude) {
        if (oldAlt > surfaceGroundHeight && inLandingCorridor != 0) {
            makeSound(SOUND_TOUCHDOWN, 2);
            // temp_bx = landingBaseIndex << 4;

            if (((((targetObjectTable[landingBaseIndex].flags & TARGETF_CARRIER) ? MAX_SINK_RATE_CARRIER : MAX_SINK_RATE_RUNWAY) < ((int16)(-climbRateY * difficulty) / 2))) ||
                ((gameVars->flightRealism != 0 &&
                  (((ownAircraftFlags & PLAYERF_GEAR_UP) != 0) ||
                   (((int16)abs(ourRoll)) > (int16)((0x30 / (difficulty + 1)) << 8)))))) {
                makeSound(SOUND_BIG_EXPLOSION, 2);
                waitTimerTicks(60);
                finalizeMission(OUTCOME_CRASH_LANDING);
            }
        }
        climbRateY = 0;
    }

    /* Keep the last 16 steps for the delayed cameras and the seeker circle. */
    ringNo = frameTick & 0xF;
    oldSnapshotsRing[ringNo].heading = ourHeading;
    oldSnapshotsRing[ringNo].pitch = ourPitch;
    oldSnapshotsRing[ringNo].roll = ourRoll;
    oldSnapshotsRing[ringNo].worldX = playerJetFinePosX;
    oldSnapshotsRing[ringNo].worldY = playerJetFinePosY;
    oldSnapshotsRing[ringNo].alt = scaledAltitude;

    /* Offset the seeker circle by how far the aircraft turned during the missile's flight time. */
    if (curCombatMode == WEAPONTYPE_AIR_TO_AIR) {
        if (airTargetLock >= 0) {
            ringNo = clampRange((rangeApprox(jetCoarsePosX - mapPlaneList[airTargetLock].mapX, jetCoarsePosY - mapPlaneList[airTargetLock].mapY) * framesPerSecond) >> 8, 0, 12);

        } else {
            ringNo = framesPerSecond - 1;
        }

        ringNo = (frameTick - ringNo) & 0xF;

        headingErr = ourHeading - oldSnapshotsRing[ringNo].heading;
        climbDiff = ourPitch - oldSnapshotsRing[ringNo].pitch;

        missileSeekerCirclePosX = cosMul(ourRoll, ((-headingErr) >> 2)) + sinMul(ourRoll, (climbDiff >> 2));

        missileSeekerCirclePosY = sinMul(ourRoll, (headingErr >> 2)) + cosMul(ourRoll, (climbDiff >> 1));
    }
}

void applyRotationDelta(const int16 *matA, const int16 *matB) {
    int16 unused[2];

    (void)unused;

    rotationCounter++;
    if (!(rotationCounter & 7)) {
        orientationDirty = 1;
    }
    multiplyMatrix3x3Far(matA, matB, matrixScratch);
    memcpy(orientMatrix, matrixScratch, sizeof(matrixScratch));
}

// BUGFIX: two cases give the wrong heading or roll:
// - None of the sign checks below handle a cosine term of exactly 0 with a negative sine term, so due west
//   reads as east, and a roll of -90 degrees as +90. They should test for < 0 and >= 0.
// - divideQ15() gives 0x8000 when both values are equal, which abs() leaves negative. arcsine()
//   then returns -90 degrees, so due east can read as west with the nose up or down. The ratio should be
//   limited to 0x7fff.
void computeAttitudeAngles(void) {
    int16 cosPitch;

    ourPitch = arcsine(-orientMatrix[5]);
    cosPitch = cosine(ourPitch);
    if (cosPitch != 0) {
        if (abs(orientMatrix[2]) < 0x5a81) {
            ourHeading = arcsine(abs(divideQ15(orientMatrix[2], cosPitch)));
        } else {
            ourHeading = arccosine(abs(divideQ15(orientMatrix[8], cosPitch)));
        }
        if (orientMatrix[2] <= 0 && orientMatrix[8] < 0) {
            ourHeading += BEARING_SOUTH;
        }
        if (orientMatrix[2] > 0 && orientMatrix[8] < 0) {
            ourHeading = BEARING_SOUTH - ourHeading;
        }
        if (orientMatrix[2] < 0 && orientMatrix[8] > 0) {
            ourHeading = -ourHeading;
        }
        if (abs(orientMatrix[3]) < 0x5a81) {
            ourRoll = arcsine(abs(divideQ15(orientMatrix[3], cosPitch)));
        } else {
            ourRoll = arccosine(abs(divideQ15(orientMatrix[4], cosPitch)));
        }
        if (orientMatrix[3] <= 0 && orientMatrix[4] < 0) {
            ourRoll += 0x8000;
        }
        if (orientMatrix[3] > 0 && orientMatrix[4] < 0) {
            ourRoll = 0x8000 - ourRoll;
        }
        if (orientMatrix[3] < 0 && orientMatrix[4] > 0) {
            ourRoll = 0x10000 - ourRoll;
        }
    } else {
        ourRoll = 0;
        ourHeading = arcsine(orientMatrix[1]);
        if (orientMatrix[3] <= 0 && orientMatrix[4] < 0) {
            ourHeading += BEARING_SOUTH;
        }
        if (orientMatrix[3] > 0 && orientMatrix[4] < 0) {
            ourHeading = BEARING_SOUTH - ourHeading;
        }
        if (orientMatrix[3] < 0 && orientMatrix[4] > 0) {
            ourHeading = -ourHeading;
        }
    }
    if (ourPitch > 0x38e3 && ourPitch < 0x4001) {
        orientationDirty = 1;
    }
    if (ourPitch < (int16)0xc71d && ourPitch > (int16)0xbfff) {
        orientationDirty = 1;
    }
    if (rollWasNonzero != 0 && ourRoll == 0) {
        orientationDirty = 1;
    }
}

void rebuildOrientation() {
    buildRotationMatrixFar(orientMatrix, ourHeading, ourPitch, ourRoll);
    orientationDirty = 0;
    rotationCounter = 0;
}

int16 divideQ15(int16 numerator, int16 denominator) { /* Original: IntDiv(A,B). Divide two signed 15-bit fractions. */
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
    return (uint16)((((uint32)(uint16)absNumerator) << 16) / absDenominator >> 1) * numSign * denominatorSign;
}

#define ASIN_TABLE_SHIFT 9
#define WORD_DEGREE_STEP 256

int16 arcsine(int16 value) { /* Original: Iasin(A). Return 16-bit word-degree arcsin by table interpolation. */
    int16 angle, absVal, tableSpan, tablePos;
    if (value == (int16)0x8000) return (int16)0xc000;
    absVal = abs(value);
    tablePos = (absVal >> ASIN_TABLE_SHIFT) + 1;
    for (; tablePos >= 0; tablePos--) {
        if (sineTable[tablePos] <= absVal) {
            tableSpan = sineTable[tablePos + 1] - sineTable[tablePos];
            angle = (int16)((int32)(absVal - sineTable[tablePos]) * WORD_DEGREE_STEP / (int32)tableSpan) + tablePos * WORD_DEGREE_STEP;
            break;
        }
    }
    if (value < 0) {
        angle = -angle;
    }
    return angle;
}

int16 arccosine(int16 value) { /* Original: Iacos(A). Return 16-bit word-degree arccos as quarter-turn minus arcsin. */
    enum { WORD_DEGREES_QUARTER_TURN = 0x4000 };
    return WORD_DEGREES_QUARTER_TURN - arcsine(value);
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

int16 hudBottomY = 108;
/* rearViewShape: vector-shape display list for drawVectorShape (two outlined boxes,
   colors 7 and 8). Each sub-shape is a color word, then x,y point pairs, ended
   by -1; a trailing -1 terminates the list. */
const int16 rearViewShape[21] = {
    7, 0x53, 0x15, 0x49, 0x5E, 0x53, 0x5E, 0x53, 0x15, -1,
    8, 0xF1, 0x15, 0xFB, 0x5E, 0xF1, 0x5E, 0xF1, 0x15, -1, -1};
ViewMode prevCameraViewKind = VIEW_COCKPIT;

/* Places the camera for the current view, switches the cockpit art when the view changes, and draws. */
void renderView() {
    int16 camDist, camOffset, viewRange, savedCamDist, dx, snapshotNo, dy;
    camWorldX = lookTargetWorldX = playerJetFinePosX;
    camWorldY = playerJetFinePosY;
    lookTargetWorldY = WORLD_SIZE - playerJetFinePosY;
    camWorldZ = scaledAltitude + 0x18;
    lookTargetWorldZ = scaledAltitude;
    camDist = externalCamDist = clampRange(externalCamDist, 2, 8);
    switch (curViewNo) {
    case VIEW_COCKPIT:
    case VIEW_FORWARD:
        lookHeadingAngle = ourHeading;
        lookPitchAngle = ourPitch;
        currentViewBank = ourRoll;
        break;
    case VIEW_REAR:
        lookHeadingAngle = ourHeading + BEARING_SOUTH;
        lookPitchAngle = -ourPitch;
        currentViewBank = -ourRoll;
        break;
    case VIEW_RIGHT:
        lookHeadingAngle = ourHeading + BEARING_EAST;
        lookPitchAngle = -ourRoll;
        currentViewBank = ourPitch;
        break;
    case VIEW_LEFT:
        lookHeadingAngle = ourHeading - BEARING_EAST;
        lookPitchAngle = ourRoll;
        currentViewBank = -ourPitch;
        break;
    case VIEW_EXT_DYNAMIC:
        snapshotNo = (frameTick - ((framesPerSecond + 1) / 2) - 1) & 0xf;
        lookHeadingAngle = oldSnapshotsRing[snapshotNo].heading;
        lookPitchAngle = oldSnapshotsRing[snapshotNo].pitch;
        currentViewBank = oldSnapshotsRing[snapshotNo].roll;
        camWorldX = oldSnapshotsRing[snapshotNo].worldX;
        camWorldY = oldSnapshotsRing[snapshotNo].worldY;
        camWorldZ = oldSnapshotsRing[snapshotNo].alt;
        break;
    case VIEW_EXT_SIDE:
        lookHeadingAngle = ourHeading - BEARING_EAST;
        lookPitchAngle = 0;
        currentViewBank = 0;
        camWorldX = sinMul(ourHeading + BEARING_EAST, 0x18 << camDist) + playerJetFinePosX;
        camWorldY = cosMul(ourHeading + BEARING_EAST, 0x18 << camDist) + playerJetFinePosY;
        break;
    case VIEW_EXT_UNUSED:
        lookHeadingAngle = BEARING_SOUTH;
        lookPitchAngle = 0;
        currentViewBank = 0;
        camWorldY = (0x18 << camDist) + playerJetFinePosY;
        break;
    case VIEW_EXT_FOLLOW:
        lookHeadingAngle = ourHeading;
        lookPitchAngle = 0;
        currentViewBank = 0;
        camWorldX = sinMul(ourHeading + BEARING_SOUTH, 0x18 << camDist) + playerJetFinePosX;
        camWorldY = cosMul(ourHeading + BEARING_SOUTH, 0x18 << camDist) + playerJetFinePosY;
        camWorldZ = (4 << camDist) + scaledAltitude;
        break;
    case VIEW_EXT_TARGET:
    case VIEW_MISSILE:
    case VIEW_TARGET:
        if (curViewNo != VIEW_MISSILE) {
            if (curCombatMode == WEAPONTYPE_AIR_TO_AIR) {
                // XXX: test byte ptr airTargetLock, 80h -> check which byte is tested, other byte ptr instructions in this routine
                if (!(airTargetLock & TARGETLOCK_NEXT)) viewTargetObj = airTargetLock + VIEWOBJ_AIRCRAFT;
            } else {
                if (!(groundTargetLock & TARGETLOCK_NEXT)) viewTargetObj = groundTargetLock + VIEWOBJ_TARGET;
            }
        } else {
            if (directorMode == 0) viewTargetObj = firedMissileSlot;
        }
        savedCamDist = camDist;
        if (!(viewTargetObj & VIEWOBJ_TARGET)) {
            if (!(viewTargetObj & VIEWOBJ_AIRCRAFT)) {
                if (projectiles[viewTargetObj].ttl != 0) {
                    lookTargetWorldX = (uint32)(projectiles[viewTargetObj].mapX) << WORLD_COORD_SHIFT;
                    lookTargetWorldY = (uint32)(projectiles[viewTargetObj].mapY) << WORLD_COORD_SHIFT;
                    lookTargetWorldZ = projectiles[viewTargetObj].alt;
                } else {
                    projectiles[viewTargetObj].heading = ourHeading;
                    projectiles[viewTargetObj].pitch = ourPitch;
                    if (directorMode != 0) curViewNo = VIEW_EXT_FOLLOW;
                }
                camDist = 5;
            } else {
                lookTargetWorldX = mapPlaneList[viewTargetObj & VIEWOBJ_AIRCRAFT_MASK].worldX;
                lookTargetWorldY = mapPlaneList[viewTargetObj & VIEWOBJ_AIRCRAFT_MASK].worldY;
                lookTargetWorldZ = mapPlaneList[viewTargetObj & VIEWOBJ_AIRCRAFT_MASK].alt;
                camDist = 5;
            }
        } else {
            lookTargetWorldX = (uint32)targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].mapX << WORLD_COORD_SHIFT;
            lookTargetWorldY = (uint32)targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].mapY << WORLD_COORD_SHIFT;
            lookTargetWorldZ = targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].flags & TARGETF_CARRIER ? 200 : 50;
            camDist = 7;
            if (demoMode != 0 && directorEventDeadline == -1) camDist = 6;
        }
        if (directorMode == 0) camDist = savedCamDist;
        dx = (lookTargetWorldX >> WORLD_COORD_SHIFT) - jetCoarsePosX;
        dy = (lookTargetWorldY >> WORLD_COORD_SHIFT) - jetCoarsePosY;
        viewRange = rangeApprox(dx, dy);
        lookHeadingAngle = computeBearing(dx, -dy);
        lookPitchAngle = -computeBearing((int16)(lookTargetWorldZ - scaledAltitude) >> WORLD_COORD_SHIFT, viewRange);
        currentViewBank = 0;
        camOffset = cosMul(lookPitchAngle, 0x18 << camDist);
        if (viewTargetObj & (VIEWOBJ_AIRCRAFT | VIEWOBJ_TARGET) || directorMode != 0) {
            if (curViewNo == VIEW_EXT_TARGET) {
                camWorldX = sinMul(lookHeadingAngle + BEARING_SOUTH, camOffset) + playerJetFinePosX;
                camWorldY = cosMul(lookHeadingAngle + BEARING_SOUTH, camOffset) + playerJetFinePosY;
                camWorldZ = sinMul(lookPitchAngle, 0x18 << camDist) + (4 << camDist) + scaledAltitude;
                lookPitchAngle = -lookPitchAngle;
            } else {
                camWorldX = sinMul(lookHeadingAngle, camOffset) + lookTargetWorldX;
                camWorldY = cosMul(lookHeadingAngle, camOffset) - lookTargetWorldY + WORLD_SIZE;
                camWorldZ = (4 << camDist) - sinMul(lookPitchAngle, 0x18 << camDist) + lookTargetWorldZ;
                if (viewTargetObj & VIEWOBJ_TARGET && targetObjectTable[viewTargetObj & VIEWOBJ_TARGET_MASK].flags & TARGETF_CARRIER && camWorldZ < CARRIER_DECK_ALTITUDE + 4) {
                    camWorldZ = CARRIER_DECK_ALTITUDE + 4;
                }
                lookHeadingAngle += BEARING_SOUTH;
            }
        } else {
            lookHeadingAngle = projectiles[viewTargetObj].heading;
            lookPitchAngle = projectiles[viewTargetObj].pitch - 0x400;
            camOffset = cosMul(lookPitchAngle, 0x10 << camDist);
            camWorldX = lookTargetWorldX - sinMul(lookHeadingAngle, camOffset);
            camWorldY = WORLD_SIZE - (cosMul(lookHeadingAngle, camOffset) + lookTargetWorldY);
            camWorldZ = lookTargetWorldZ - sinMul(lookPitchAngle, 0x10 << camDist);
        }
        break;
    case VIEW_EJECT:
        lookPitchAngle = 0xf400;
        currentViewBank = 0;
        camWorldX = (int32)pilotViewXMap << WORLD_COORD_SHIFT;
        camWorldY = (MAP_SIZE - (int32)pilotViewYCoord) << WORLD_COORD_SHIFT;
        camWorldZ = pilotViewZMap;
        break;
    }
    if (abs(lookPitchAngle) > 0x4000 || lookPitchAngle == (int16)0x8000) {
        lookPitchAngle = 0x8000 - lookPitchAngle;
        lookHeadingAngle += BEARING_SOUTH;
        currentViewBank = 0x8000 - currentViewBank;
    }
    if (curViewNo == VIEW_COCKPIT) {
        memcpy(camOrientMatrix, orientMatrix, sizeof(orientMatrix));
    } else {
        buildRotationMatrixFar(camOrientMatrix, lookHeadingAngle, lookPitchAngle, currentViewBank);
    }
    camWorldZ = camWorldZ < 0x10 ? 0x10 : camWorldZ;
    snapshotNo = cockpitVisible;
    cockpitVisible = (curViewNo & VIEWF_NO_COCKPIT) == 0;
    if (snapshotNo != cockpitVisible) {
        gfx_waitRetrace();
        if (cockpitVisible != 0) {
            gfx_nop23();
            // the pointer arguments are probably rastports, RectCopy?
            gfx_copyRect(pageOffscreen->page, 0, COCKPIT_TOP, pageFront->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
            gfx_copyRect(pageOffscreen->page, 0, COCKPIT_TOP, pageBack->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
            drawThrottleGauge();
            drawWeaponAmmo();
            drawWeaponSelectMarker(weaponSlotIndex);
            if (leftScreenDisplayState == MAPMODE_MAP) {
                redrawTacMap(jetCoarsePosX, jetCoarsePosY);
            }
            groundTargetLock = airTargetLock = -1;
            fillPanelBox(TARGET_PANEL, COLOR_CYAN);
            trackedTargetIsKilled = 0;
        } else {
            gfx_copyRect(pageFront->page, 0, COCKPIT_TOP, pageOffscreen->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
        }
    }
    if (curViewNo != prevCameraViewKind) {
        if (curViewNo == VIEW_LEFT || curViewNo == VIEW_RIGHT || curViewNo == VIEW_REAR) {
            gfx_waitRetrace();
            if (gfx_getModecode() == GFX_MODE_VGA) {
                openShowPic(curViewNo == VIEW_LEFT ? "256Left.Pic" : curViewNo == VIEW_RIGHT ? "256Right.Pic"
                                                                                                           : "256Rear.Pic",
                            pageFront->page);
            } else {
                openShowPic(curViewNo == VIEW_LEFT ? "Left.Pic" : curViewNo == VIEW_RIGHT ? "Right.Pic"
                                                                                                        : "Rear.Pic",
                            pageFront->page);
            }
            gfx_copyRect(pageFront->page, 0, COCKPIT_TOP, pageBack->page, 0, COCKPIT_TOP, SCREEN_WIDTH, COCKPIT_HEIGHT);
            pageFront->clipBottom = pageBack->clipBottom = VIEW_BOTTOM;
        } else {
            pageFront->clipBottom = pageBack->clipBottom = cockpitVisible != 0 ? VIEW_BOTTOM : SCREEN_MAXY;
        }
        prevCameraViewKind = curViewNo;
    }
    horizonGroundColor = world3dData[GROUND_COLOR_OFFSET];
    skyFillNo = COLOR_CYAN;
    if (graphicsDetails == DETAIL_LOW && commonInfo->gfxModeNum != 0) {
        horizonGroundColor = COLOR_CYAN;
        skyFillNo = COLOR_LIGHTCYAN;
    }
    selectColorLut(nightMode);
    insideObjectCount &= 0xff00;
    render3DView(-lookHeadingAngle, lookPitchAngle, currentViewBank, camWorldX, camWorldY, (int32)camWorldZ, 0, 0, SCREEN_WIDTH, pageFront->clipBottom + 1);
    extraScaleShift = 0;
    viewInSolidFlag = insideObjectCount;
    if (curViewNo == VIEW_REAR) {
        drawVectorShape(rearViewShape);
        gfx_setColor(COLOR_WHITE);
        lineX1 = 241;
        lineY1 = 21;
        lineX2 = 251;
        lineY2 = 94;
        drawClipLineGlobal();
        lineX1 = 83;
        lineY1 = 21;
        lineX2 = 73;
        lineY2 = 94;
        drawClipLineGlobal();
        gfx_nop23();
        snapshotNo = currentBufPage;
        currentBufPage = gfx_getDisplayPage();
        blitSprite(107, 48, 209, 0, 111, 47, 0);
        blitSprite(65, 95, 125, 54, 195, 2, 0);
        currentBufPage = snapshotNo;
    }
    gfx_flipPage();
    hudBottomY = (rightPanelState == PANEL_TRACKCAM || leftScreenDisplayState == MAPMODE_RADAR || cockpitVisible == 0) ? SCREEN_HEIGHT : COCKPIT_TOP;
}

void drawThrottleGauge(void) {
    if (cockpitVisible != 0) {
        setDrawColor(COLOR_BLACK);
#ifdef STRICT_TYPES
        fillRectBoth(212, 127, 222, 175);
#else
        fillRectBoth(212, 127, 222, 175, 0xc4);
#endif
        setDrawColor(COLOR_LIGHTRED);
        fillRectBoth(212, 175 - throttle / 3, 222, 175);
        if (100 < throttle) {
            setDrawColor(COLOR_YELLOW);
            fillRectBoth(212, 175 - throttle / 3, 222, 142);
        }
    }
}
void drawFuelGauge(void) {
    if (cockpitVisible == 0) {
        return;
    }
    setDrawColor(COLOR_BLACK);
    fillRectBoth(5, 109, 10, 152);
    setDrawColor(fuelRemaining > 2000 ? COLOR_GREEN : COLOR_YELLOW);
    fillRectBoth(5, 152 - fuelRemaining / 250, 10, 152);
}

void drawVectorShape(const int16 *shapeData) {
    while (*shapeData != -1) {
        gfx_setColor(colorLut[*shapeData++]);
        resetScanlineSpans();
        shapeData += 2;
        while (*shapeData != -1) {
            lineX1 = shapeData[-2];
            lineY1 = shapeData[-1];
            lineX2 = *shapeData++;
            lineY2 = *shapeData++;
            clipAndRasterizeEdge();
        }
        fillScanlineSpans();
        shapeData++;
    }
}

void pauseUntilKey(void) {
    int16 savedTiming;

    audio_engineDroneOff();
    savedTiming = frameTimingAccum;
loop:
    while (kbhit() == 0);
    if (_bios_keybrd(_KEYBRD_READ) == SCAN_ALT_P)
        goto loop;
    updateEngineSound();
    frameTimingAccum = savedTiming;
}
