#ifndef OSK_H
#define OSK_H


typedef struct {
	SceUtilityOskParams oskParams;
} OSL_KEYBOARD;

extern OSL_KEYBOARD* osl_osk;

extern OSL_KEYBOARD* oslInitOskEx(int nData, int language);

extern int oslInitOskDataEx(OSL_KEYBOARD *kbd, int idx, unsigned short *desc,
                            unsigned short *intext, int textLimit, int linesNumber);

extern int oslActivateOskEx(OSL_KEYBOARD *kbd, int waitcycle);

extern int oslOskIsActiveEx(OSL_KEYBOARD *kbd);

extern void oslDeActivateOskEx(OSL_KEYBOARD *kbd);

extern int oslOskGetResultEx(OSL_KEYBOARD *kbd, int idx);

extern unsigned short* oslOskOutTextEx(OSL_KEYBOARD *kbd, int idx);

extern void oslEndOskEx(OSL_KEYBOARD *kbd);

#define OSL_OSK_RESULT_UNCHANGED    PSP_UTILITY_OSK_RESULT_UNCHANGED

#define OSL_OSK_RESULT_CANCELLED    PSP_UTILITY_OSK_RESULT_CANCELLED

#define OSL_OSK_RESULT_CHANGED      PSP_UTILITY_OSK_RESULT_CHANGED

#define OSL_OSK_CANCEL    PSP_UTILITY_OSK_RESULT_CANCELLED

#define OSL_OSK_CHANGED    PSP_UTILITY_OSK_RESULT_CHANGED

#define OSL_OSK_UNCHANGED    PSP_UTILITY_OSK_RESULT_UNCHANGED

void oslInitOsk(char *descStr, char *initialStr, int textLimit, int linesNumber, int language);

void oslDrawOsk();

int oslOskIsActive();

int oslGetOskStatus();

int oslOskGetResult();

void oslOskGetText(char *text);

void oslOskGetTextUCS2(unsigned short *text);

void oslEndOsk();


#endif
