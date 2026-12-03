#include "oslib.h"

bool oslMoveImageTo(OSL_IMAGE *img, int newLocation) {
#ifndef PSP
	return 1;
#endif

	if (img->location == newLocation) {
		return 1;
	}

	OSL_IMAGE oldImage = *img;

	img->data = NULL;

	if (!oslAllocImageData(img, newLocation)) {
		img->data = oldImage.data;
		return 0;
	}

	memcpy(img->data, oldImage.data, img->totalSize);

	oslFreeImageData(&oldImage);

	oslUncacheImageData(img);

	return 1;
}
