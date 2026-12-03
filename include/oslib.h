
#ifndef _OSLIB_H_
#define _OSLIB_H_

#ifdef PSP
    #include <pspkernel.h>
    #include <pspdisplay.h>
    #include <pspdebug.h>
#else
    #define _CRT_SECURE_NO_DEPRECATE
    #include "emu.h"
#endif
#include <stdlib.h>
#include <stdio.h>
#include <malloc.h>
#include <math.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#ifdef PSP
    #include <pspctrl.h>
    #include <psputility.h>
    #include <pspgu.h>
    #include <pspgum.h>
    #include <psppower.h>
    #include <pspiofilemgr.h>
    #include <psphprm.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif



#define OSL_VERSION "1.5.1"

extern void oslInit(int flags);

enum OSL_INITFLAGS {
	OSL_IF_USEOWNCALLBACKS = 1,
	OSL_IF_NOVBLANKIRQ = 2
};

extern void oslQuit();

#define oslSetQuitOnLoadFailure(enabled) (osl_noFail = (enabled))

#define oslSetQuitOnLoadFailureCallback(function) (osl_noFailCallback = function)

#define oslSetExitCallback(function) (osl_exitCallback = function)

extern int osl_intraInit;

extern int osl_noFail;

extern void (*osl_noFailCallback)(const char *filename, u32 reserved);

extern void oslHandleLoadNoFailError(const char *filename);



#define oslSetFrameskip(val) (osl_frameskip = val)

#define oslSetMaxFrameskip(val) (osl_maxFrameskip = val)

#define oslSetVSync(val) (osl_vsyncEnabled = val)

#define oslSyncFrame() oslSyncFrameEx(osl_frameskip, osl_maxFrameskip, osl_vsyncEnabled)

extern void oslEndFrame();

extern int osl_quit;

extern int osl_standByUnpermitted;

extern int (*osl_powerCallback)(int arg1, int arg2, void* common);

extern int (*osl_exitCallback)(int arg1, int arg2, void* common);

extern int osl_vblInterruptNumber;

extern int osl_maxFrameskip;

extern int osl_vsyncEnabled;

extern int osl_frameskip;

extern volatile int osl_vblCount;

extern volatile int osl_vblCallCount;

extern volatile int osl_vblankCounterActive;

extern volatile int osl_skip;

extern volatile int osl_currentFrameRate;

extern int oslSyncFrameEx(int frameskip, int max_frameskip, int vsync);

static inline void oslSetFramerate(int framerate) {
	if (framerate <= 60)
		osl_currentFrameRate = framerate;
}

extern void oslWaitVSync();



extern int sceDmacMemcpy(void *dest, const void *source, unsigned int size);

extern int sceDmacTryMemcpy(void *dest, const void *source, unsigned int size);

extern void oslFasterMemset(u64 *dst, u64 *src, u32 length);

#define oslUncacheData(data, size) sceKernelDcacheWritebackInvalidateRange(data, size);

#define oslGetUncachedPtr(adr) ((void*)((int)(adr) | 0x40000000))

#define oslGetCachedPtr(adr) ((void*)((int)(adr) & (~0x40000000)))

#ifdef PSP
extern void oslFlushDataCache();
#else
extern void oslFlushDataCache();
#endif

void *memalign(size_t alignment, size_t size);

typedef struct {
	int maxAvailable;
	int maxBlockSize;
} OSL_MEMSTATUS;

OSL_MEMSTATUS oslGetRamStatus();



#define oslAbs(x) (((x) < 0) ? (-(x)) : (x))

#define oslMin(x, y) (((x) < (y)) ? (x) : (y))

#define oslMax(x, y) (((x) > (y)) ? (x) : (y))

#define oslMinMax(x, min, max) ((x) < (max) ? ((x) > (min) ? (x) : (min)) : (max))

#define oslNumberof(n) (sizeof(n) / sizeof(*(n)))

extern float oslSin(float angle, float dist);

extern float oslCos(float angle, float dist);

extern int oslSini(int angle, int dist);

extern int oslCosi(int angle, int dist);

extern int oslGetNextPower2(int val);

extern int osl_isinus[361];

extern int osl_icosinus[361];

extern void oslSetupFTrigo();


#ifdef PSP
	 #define oslPrintf(format ...) ({ char __str[1000]; sprintf(__str, ## format); oslConsolePrint(__str); })

	 #define oslPrintf_xy(x, y, str, format ...) ({ osl_consolePosX = x; osl_consolePosY = y; oslPrintf(str, ## format); })
#else
    #define oslPrintf(...) { char __str[1000]; sprintf(__str, __VA_ARGS__); oslConsolePrint(__str); }
    #define oslPrintf_xy(x, y, ...) { osl_consolePosX = x; osl_consolePosY = y; oslPrintf(__VA_ARGS__); }
#endif

#define oslCls() (oslClearScreen(0), oslMoveTo(0, 0))

#define oslMoveTo(x, y) (osl_consolePosX = x * osl_sceFont->charWidths['0'], osl_consolePosY = y * osl_sceFont->charHeight)



extern int oslBenchmarkTestEx(int startend, int slot);

extern int oslMeanBenchmarkTestEx(int startend, int slot);

static inline int oslBenchmarkTest(int startend) {
	return oslBenchmarkTestEx(startend, 0);
}

extern void oslSysBenchmarkDisplay();

enum {
	OSL_BENCH_INIT = 0,
	OSL_BENCH_START,
	OSL_BENCH_END,
	OSL_BENCH_GET,
	OSL_BENCH_GET_LAST,
	OSL_BENCH_DISPLAY
};

#define OSL_BENCH_SLOTS 8

#define OSL_BENCH_SAMPLES 20

#ifndef PSP
extern void Debug(const char *format, ...);
#endif

extern void oslVblankInterrupt(int sub, void *parg);

extern int oslShowSplashScreen1();

extern int oslShowSplashScreen2();

static inline int oslShowSplashScreen(int splashType) {
	if (splashType == 1)
		return oslShowSplashScreen1();
	else if (splashType == 2)
		return oslShowSplashScreen2();
	return 0;
}

static inline int oslShowNeoflashLogo() {
	return oslShowSplashScreen(2);
}

#ifdef PSP
#define OSL_UVRAM_BASE ((u8*)0x04000000)
#else
extern u8 *OSL_UVRAM_BASE;

#define alloca _alloca
#endif

#define OSL_UVRAM_SIZE (2 << 20)

#define OSL_UVRAM_END ((u8*)((u32)OSL_UVRAM_BASE + OSL_UVRAM_SIZE))



#include "oslmath.h"
#include "vram_mgr.h"
#include "VirtualFile.h"
#include "drawing.h"
#include "map.h"
#include "text.h"
#include "messagebox.h"
#include "keys.h"
#include "audio.h"
#include "bgm.h"
#include "usb.h"
#include "dialog.h"
#include "osk.h"
#include "saveload.h"
#include "net.h"
#include "browser.h"
#include "adhoc/pspadhoc.h"
#include "ccc.h"
#include "sfont.h"

#ifdef __cplusplus
}
#endif

#endif
