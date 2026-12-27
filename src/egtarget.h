#ifndef F15_SE2_EGTARGET
#define F15_SE2_EGTARGET
/* public interface of egtarget.c */

void updateTargetsAndDrawObjects();
void drawHudAndResolveGunfire(void);
int16 findOrPlaceTarget(int16 mapX, int16 mapY);
int16 computeBombFallPitch();
int16 getTargetShape(int16 targetIdx);
void projectWorldToHud(int16 mapX, int16 mapY, int16 alt);
int16 computeMapTargetRange(int16 targetIdx);
int16 computeAircraftRange(int16 objIdx);
int16 computePlayerRange(int16 targetX, int16 targetY, int16 wantBearing);
int16 isTargetOverWater(int16 targetIdx);

#endif /* F15_SE2_EGTARGET */
