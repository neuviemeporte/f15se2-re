// seg000 optimized code (/Ot)
#include "eg3dcam.h"
#include "egcode.h"
#include "egdata.h"
#include "egtypes.h"
#include "offsets.h"
#include "pointers.h"
#include "log.h"
#include "slot.h"
#include "const.h"

#include <dos.h>
#include <memory.h>

void setViewRotation(int16 rotX, int16 rotY, int16 rotZ) {
    buildRotationMatrixFar(g_viewRotMatrix, -rotX, -rotY, -rotZ);
}

// ==== seg000:0x3a90 ====
void setViewPosition(int16 viewX, int16 viewY, int16 viewZ) { /* Original: SetViewPos(X,Y,Z). Store viewer coordinates for 3D transforms. */
    g_viewPosX = viewX;
    g_viewPosY = viewY;
    g_viewPosZ = viewZ;
}

#ifndef NO_ASM
/* Nothing calls this. testVisibilityMask in egmodel.asm does the same. */
// ==== seg000:0x3aa8 ====
int16 isModelPartVisible(void) {
    if (g_modelWideVtxFlag) {
        return (*(*(int32 FAR **)&g_modelStreamPtr)++ & *(int32 *)&g_vtxSignMaskLo) ? 1 : 0;
    }
    return *(*(int16 FAR **)&g_modelStreamPtr)++ & g_vtxSignMaskLo;
}
#endif
