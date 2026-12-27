#ifndef F15_SE2_EGFRAME
#define F15_SE2_EGFRAME
/* public interface of egframe.c */
#include "inttype.h"

void updateMission(void);
void releaseDecoy(int16 decoyType);
void resetAircraftTerrainColors();
void resupplyAircraft(void);
void drawWeaponAmmo();
void drawWeaponSelectMarker(int16 weaponIdx);
void finalizeMission(int16 outcome);
void directorViewObject(int16 viewObj, uint16 priority);
void setDirectorView(ViewMode viewMode, int16 delay);
void logMissionEvent(int16 eventType, int16 eventArg);
void buildTargetLabel(int16 targetIdx);
void loadMissionWorld();
void saveMissionWorld();
int16 objectToScreen(int16 mapX, int16 mapY, int16 *outScreenX, int16 *outScreenY);
int16 randomRange(int16);

#endif /* F15_SE2_EGFRAME */
