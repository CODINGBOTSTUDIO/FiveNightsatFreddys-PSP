
#ifndef __OSL_VFPU_H__
#define __OSL_VFPU_H__

#ifdef __cplusplus
extern "C" {
#endif


#ifdef PSP

#include <psptypes.h>
#include "pspmath.h"

#endif

extern float oslVfpu_sinf(float angle, float rayon);

extern float oslVfpu_cosf(float angle, float rayon);


#ifdef __cplusplus
}
#endif

#endif
