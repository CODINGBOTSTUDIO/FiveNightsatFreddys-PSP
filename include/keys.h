#ifndef _OSL_KEYS_H_
#define _OSL_KEYS_H_

#ifdef __cplusplus
extern "C" {
#endif


typedef union {
	struct {
		int select : 1;
		int reserved1 : 2;
		int start : 1;
		int up : 1;
		int right : 1;
		int down : 1;
		int left : 1;
		int L : 1;
		int R : 1;
		int reserved2 : 2;
		int triangle : 1;
		int circle : 1;
		int cross : 1;
		int square : 1;
		int home : 1;
		int hold : 1;
		int reserved3 : 5;
		int note : 1;
	};
	unsigned int value;
} OSL_KEYLIST;

typedef struct {
	OSL_KEYLIST held;
	OSL_KEYLIST pressed;
	OSL_KEYLIST released;
	OSL_KEYLIST lastHeld;

	short autoRepeatInit;
	short autoRepeatInterval;
	int autoRepeatMask;
	short autoRepeatCounter;

	signed char analogToDPadSensivity;

	signed char analogX;
	signed char analogY;

	int holdAffectsAnalog;
} OSL_CONTROLLER;

enum OSL_KEY_BITS {
	OSL_KEY_SELECT = 1,
	OSL_KEY_START = 4,
	OSL_KEY_UP = 5,
	OSL_KEY_RIGHT = 6,
	OSL_KEY_DOWN = 7,
	OSL_KEY_LEFT = 8,
	OSL_KEY_L = 9,
	OSL_KEY_R = 10,
	OSL_KEY_TRIANGLE = 13,
	OSL_KEY_CIRCLE = 14,
	OSL_KEY_CROSS = 15,
	OSL_KEY_SQUARE = 16,
	OSL_KEY_HOME = 17,
	OSL_KEY_HOLD = 18,
	OSL_KEY_NOTE = 24
};

enum OSL_KEY_MASKS {
	OSL_KEYMASK_SELECT = 0x1,
	OSL_KEYMASK_START = 0x8,
	OSL_KEYMASK_UP = 0x10,
	OSL_KEYMASK_RIGHT = 0x20,
	OSL_KEYMASK_DOWN = 0x40,
	OSL_KEYMASK_LEFT = 0x80,
	OSL_KEYMASK_L = 0x100,
	OSL_KEYMASK_R = 0x200,
	OSL_KEYMASK_TRIANGLE = 0x1000,
	OSL_KEYMASK_CIRCLE = 0x2000,
	OSL_KEYMASK_CROSS = 0x4000,
	OSL_KEYMASK_SQUARE = 0x8000,
	OSL_KEYMASK_HOME = 0x10000,
	OSL_KEYMASK_HOLD = 0x20000,
	OSL_KEYMASK_NOTE = 0x800000
};

#define oslSetKeyAutorepeat(keys, init, interval) \
	(osl_keys->autoRepeatMask = keys, osl_keys->autoRepeatInit = init, osl_keys->autoRepeatInterval = interval)

#define oslSetKeyAutorepeatMask(mask) \
	(osl_keys->autoRepeatMask = mask)

#define oslSetKeyAutorepeatInit(value) \
	(osl_keys->autoRepeatInit = value)

#define oslSetKeyAutorepeatInterval(value) \
	(osl_keys->autoRepeatInterval = value)

#define oslSetKeyAnalogToDPad(sensivity) \
	(osl_keys->analogToDPadSensivity = sensivity)

extern OSL_CONTROLLER *osl_keys;

extern OSL_CONTROLLER osl_pad;

extern OSL_CONTROLLER *oslReadKeys();

extern int oslSetReadKeysFunction(int (*sceCtrlReadBufferPositive)(SceCtrlData *pad_data, int count));

extern int oslUnsetReadKeysFunction();

extern int oslSetHoldForAnalog(int holdForAnalog);

extern int oslWaitKey();

extern int oslKbhit();

extern void oslFlushKey();

typedef union {
	struct {
		int rmplaypause : 1;
		int reserved1 : 1;
		int rmforward : 1;
		int rmback : 1;
		int rmvolup : 1;
		int rmvoldown : 1;
		int rmhold : 1;
		int reserved2 : 1;
	};
	u32 value;
} OSL_REMOTEKEYLIST;

typedef struct {
	OSL_REMOTEKEYLIST held;
	OSL_REMOTEKEYLIST pressed;
	OSL_REMOTEKEYLIST released;
	OSL_REMOTEKEYLIST lastHeld;

	short autoRepeatInit;
	short autoRepeatInterval;
	int autoRepeatMask;
	short autoRepeatCounter;
} OSL_REMOTECONTROLLER;

extern OSL_REMOTECONTROLLER *osl_remotekeys;

extern OSL_REMOTECONTROLLER osl_remote;

extern OSL_REMOTECONTROLLER *oslReadRemoteKeys();

extern void oslFlushRemoteKey();

#define oslSetRemoteKeyAutorepeat(keys, init, interval) \
	(osl_remotekeys->autoRepeatMask = keys, osl_remotekeys->autoRepeatInit = init, osl_remotekeys->autoRepeatInterval = interval)

#define oslSetRemoteKeyAutorepeatMask(mask) \
	(osl_remotekeys->autoRepeatMask = mask)

#define oslSetRemoteKeyAutorepeatInit(value) \
	(osl_remotekeys->autoRepeatInit = value)

#define oslSetRemoteKeyAutorepeatInterval(value) \
	(osl_remotekeys->autoRepeatInterval = value)

int oslIsRemoteExist();


#ifdef __cplusplus
}
#endif

#endif
