#ifndef F15_SE2_EGCOMBAT
#define F15_SE2_EGCOMBAT
#include "inttype.h"
/* public interface of egcombat.c */

void updateProjectiles();
void destroyAircraft(int16 objIdx);
void destroyGroundTarget(int16 targetIdx);
void damagePlayer(void);
void fireWeapon();
void testInsideObject(int16 mapX, int16 mapY, int16 alt);

#endif /* F15_SE2_EGCOMBAT */
