#include "oslib.h"

extern int oslFindColorInPalette(OSL_PALETTE *palette, int paletteSize, OSL_COLOR targetColor) {
	for (int i = 0; i < paletteSize; i++) {
		u32 currentColor = oslConvertColor(OSL_PF_8888, palette->pixelFormat, oslGetPaletteColor(palette, i));
		if (currentColor == targetColor) {
			return i;
		}
	}
	return -1;
}

OSL_IMAGE *oslConvertImageTo(OSL_IMAGE *originalImage, int newLocation, int newFormat) {
	int paletteSize = 1 << osl_paletteSizes[newFormat];
	int width = originalImage->sizeX, height = originalImage->sizeY;
	OSL_IMAGE *newImage;
	int paletteCount = 0;

	newImage = oslCreateImage(width, height, newLocation, newFormat);
	if (!newImage) {
		return NULL;
	}

	if (osl_pixelWidth[newFormat] <= 8) {
		newImage->palette = oslCreatePalette(paletteSize, OSL_PF_8888);
	}

	memset(newImage->data, 0, newImage->totalSize);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			u32 pixel;

			if (osl_pixelWidth[newFormat] <= 8) {
				u32 *paletteData = (u32*)newImage->palette->data;

				pixel = oslConvertColorEx(originalImage->palette, OSL_PF_8888, originalImage->pixelFormat, oslGetImagePixel(originalImage, x, y));

				int colorIndex = oslFindColorInPalette(newImage->palette, paletteCount, pixel);

				if (colorIndex < 0) {
					if (paletteCount < paletteSize) {
						paletteData[paletteCount] = pixel;
						colorIndex = paletteCount++;
					} else {
						colorIndex = 0;
					}
				}

				oslSetImagePixel(newImage, x, y, colorIndex);
			} else {
				pixel = oslConvertColorEx(originalImage->palette, newFormat, originalImage->pixelFormat, oslGetImagePixel(originalImage, x, y));
				oslSetImagePixel(newImage, x, y, pixel);
			}
		}
	}

	oslDeleteImage(originalImage);
	oslUncacheImage(newImage);

	return newImage;
}
