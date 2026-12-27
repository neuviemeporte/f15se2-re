/* eg3dcam.c - position and rotation of the 3D camera */
#include "eg3dcam.h"
#include "egcode.h"
#include "egdata.h"

void setViewRotation(int16 rotX, int16 rotY, int16 rotZ) {
    buildRotationMatrixFar(viewRotMatrix, -rotX, -rotY, -rotZ);
}

void setViewPosition(int16 viewX, int16 viewY, int16 viewZ) {
    viewPosX = viewX;
    viewPosY = viewY;
    viewPosZ = viewZ;
}

#ifndef NO_ASM
/* Nothing calls this. testVisibilityMask in egmodel.asm does the same. */
int16 isModelPartVisible(void) {
    if (modelWidePlaneMasks) {
        return (*(*(int32 FAR **)&modelStreamPtr)++ & *(int32 *)&visiblePlanesLo) ? 1 : 0;
    }
    return *(*(int16 FAR **)&modelStreamPtr)++ & visiblePlanesLo;
}
#endif
