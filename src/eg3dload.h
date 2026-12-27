#ifndef F15_SE2_EG3DLOAD
#define F15_SE2_EG3DLOAD
/* public interface of eg3dload.c */
#include "egtypes.h"

void load3DAll();
void showLoadError(const char *);
void replaceExtension(char *path, const char *extension);

#endif /* F15_SE2_EG3DLOAD */
