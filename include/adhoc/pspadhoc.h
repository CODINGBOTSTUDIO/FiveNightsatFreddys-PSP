
#ifndef _ADHOC_H_
#define _ADHOC_H_


#define ADHOC_ERROR_WLAN                -1
#define ADHOC_ERROR_MAC                 -2
#define ADHOC_ERROR_MODULES             -3
#define ADHOC_ERROR_NET_INIT            -4
#define ADHOC_ERROR_INIT                -5
#define ADHOC_ERROR_CTL_INIT            -6
#define ADHOC_ERROR_CTL_CONNECT         -7
#define ADHOC_ERROR_PDP_CREATE          -8
#define ADHOC_ERROR_MATCHING_INIT       -9
#define ADHOC_ERROR_MATCHING_CREATE     -10
#define ADHOC_ERROR_MATCHING_START      -11

#define MATCHING_JOINED                 0x1
#define MATCHING_SELECTED               0x2
#define MATCHING_REJECTED               0x4
#define MATCHING_CANCELED               0x5
#define MATCHING_ACCEPTED               0x6
#define MATCHING_ESTABLISHED            0x7
#define MATCHING_DISCONNECT             0xa

#define ADHOC_UNINIT                    -1
#define ADHOC_INIT                      0

#define MAX_REMOTEPSP                   100

enum remotePspState {
	OSL_ADHOC_DISCONNECTED = 0,
	OSL_ADHOC_JOINED,
	OSL_ADHOC_SELECTED,
	OSL_ADHOC_REJECTED,
	OSL_ADHOC_CANCELED,
	OSL_ADHOC_ACCEPTED,
	OSL_ADHOC_ESTABLISHED
};

struct remotePsp
{
	u8 macAddress[8];
	char name[257];
	int connectionState;
};

int oslAdhocInit(char *productID);

int oslAdhocGetState();

u8* oslAdhocGetMacAddress();

int oslAdhocGetRemotePspCount();

struct remotePsp *oslAdhocGetPspByMacAddress(const u8 aMacAddress[6]);

struct remotePsp *oslAdhocGetPspByIndex(int index);

int oslAdhocRequestConnection(struct remotePsp *aPsp, int timeOut, int (*requestConnectionCB)(int aPspState));

int oslAdhocSendData(struct remotePsp *pPsp, void *data, int lenData);

int oslAdhocReceiveData(struct remotePsp *pPsp, void *data, int maxLen);

struct remotePsp *oslAdhocGetConnectionRequest();

void oslAdhocRejectConnection(struct remotePsp *aPsp);

void oslAdhocAcceptConnection(struct remotePsp *aPsp);

void oslAdhocTerm();


#endif
