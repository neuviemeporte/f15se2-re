#ifndef F15_SE2_EGTACMAP
#define F15_SE2_EGTACMAP
#include "inttype.h"
#include "egtypes.h"
/* public interface of egtacmap.c */

void renderHudFrame(int16 unused);
void clearRadarPanel();
void setActivePanel(int16);
void refreshActivePanel(int16 panelId);
void initTacMapView(void);
void redrawTacMap(int16, int16);
void zoomIn(void);
void zoomOut(void);
int16 plotMapObject(int16 mapX, int16 mapY, int16 color, int16 big);
int16 readMapPixelColor(int16 mapX, int16 mapY);
void drawMapRangeArc(int16, int16, int16, int16, int16, int16, int16);
void drawScreenLineBothPages(int16 x1, int16 y1, int16 x2, int16 y2);
void drawViewportLine(int16 x1, int16 y1, int16 x2, int16 y2);
int16 objectToScreen(int16 mapX, int16 mapY, int16 *outScreenX, int16 *outScreenY);

#endif /* F15_SE2_EGTACMAP */
