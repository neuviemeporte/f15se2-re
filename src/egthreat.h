#ifndef F15_SE2_EGTHREAT
#define F15_SE2_EGTHREAT
#include "inttype.h"
/* public interface of egthreat.c */

void updateThreatSites();
uint16 computeDetectionRange(int16 threatX, int16 threatY, int16 threatAlt, int16 threatType, int16 *outBearing, uint16 *outRange);
void raiseAlert();
int16 computeThreatScore();
void updateAircraft(void);
void launchAircraft(int16 slot, int16 baseIdx);

#endif /* F15_SE2_EGTHREAT */
