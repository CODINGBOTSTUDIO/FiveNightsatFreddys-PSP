#include <pspkernel.h>
#include "oslib.h"
#include "usb.h"

SceUID modules[8];

static void oslStopUnloadModule(SceUID modID) {
	if (modID >= 0) {
		int status = 0;
		sceKernelStopModule(modID, 0, NULL, &status, NULL);
		sceKernelUnloadModule(modID);
	}
}

int oslInitUsbStorage() {
	u32 retVal = 0;

	const char* modulePaths[] = {
		"flash0:/kd/chkreg.prx",
		"flash0:/kd/npdrm.prx",
		"flash0:/kd/semawm.prx",
		"flash0:/kd/usbstor.prx",
		"flash0:/kd/usbstormgr.prx",
		"flash0:/kd/usbstorms.prx",
		"flash0:/kd/usbstorboot.prx",
		"flash0:/kd/usbdevice.prx"
	};

	for (int i = 0; i < 8; i++) {
		modules[i] = pspSdkLoadStartModule(modulePaths[i], PSP_MEMORY_PARTITION_KERNEL);
		if (modules[i] < 0) {
			return -1;
		}
	}

	retVal = sceUsbStart(PSP_USBBUS_DRIVERNAME, 0, 0);
	if (retVal != 0) {
		return -6;
	}

	retVal = sceUsbStart(PSP_USBSTOR_DRIVERNAME, 0, 0);
	if (retVal != 0) {
		return -7;
	}

	retVal = sceUsbstorBootSetCapacity(0x800000);
	if (retVal != 0) {
		return -8;
	}

	return 0;
}

int oslStartUsbStorage() {
	return sceUsbActivate(0x1c8);
}

int oslStopUsbStorage() {
	int retVal = sceUsbDeactivate(0x1c8);

	sceIoDevctl("fatms0:", 0x0240D81E, NULL, 0, NULL, 0);

	return retVal;
}

int oslDeinitUsbStorage() {
	unsigned long state = oslGetUsbState();
	if (state & PSP_USB_ACTIVATED) {
		oslStopUsbStorage();
	}

	sceUsbStop(PSP_USBSTOR_DRIVERNAME, 0, 0);
	sceUsbStop(PSP_USBBUS_DRIVERNAME, 0, 0);

	for (int i = 7; i >= 0; i--) {
		oslStopUnloadModule(modules[i]);
	}

	return 0;
}
