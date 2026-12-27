#ifndef F15_SE2_EG3DMAP
#define F15_SE2_EG3DMAP
/* public interface of eg3dmap.c */
#include "inttype.h"
#include "struct.h"

struct TileObject *findNearestTileObject(uint32 worldX, uint32 worldY);
void replaceTileObject(struct TileObject *a, int16 b, char c);
int16 findReplacedTileObject(int16 lod, int16 subIndex, int16 tileX, int16 tileY);
void testInsideNearestObject(uint32 worldX, uint32 worldY, uint32 worldZ);
void renderMapTerrain(const int16 *, int16, int16, int16);
void beginScene(const int16 *viewParams, int16 heading, int16 pitch, int16 bank, int16 posX, int16 posY, int16 posZ, int16 renderScene);
void drawQueuedObjects();

#endif /* F15_SE2_EG3DMAP */
