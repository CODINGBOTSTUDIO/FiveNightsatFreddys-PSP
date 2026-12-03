#include "oslib.h"

void oslLockImage(OSL_IMAGE *img)
{
	if (img == osl_curBuf) {
		oslSyncDrawing();

	#ifndef PSP
		int textureEnabled = glIsEnabled(GL_TEXTURE_2D);
		int blendingEnabled = glIsEnabled(GL_BLEND);

		glDisable(GL_TEXTURE_2D);
		glDisable(GL_BLEND);

		emuGlReadPixels(
			0,
			272 - osl_curBuf->sizeY,
			osl_curBuf->sysSizeX,
			osl_curBuf->sizeY,
			GL_RGBA,
			osl_curBuf->pixelFormat,
			osl_curBuf->data
			);

		if (textureEnabled) {
			glEnable(GL_TEXTURE_2D);
		}
		if (blendingEnabled) {
			glEnable(GL_BLEND);
		}
	#endif
	}
}

void oslUnlockImage(OSL_IMAGE *img)
{
	oslUncacheImage(img);

	if (img->data == osl_curTexture) {
		osl_curTexture = NULL;
	}

    #ifndef PSP
	if (img == osl_curBuf) {
		int textureEnabled = glIsEnabled(GL_TEXTURE_2D);
		int blendingEnabled = glIsEnabled(GL_BLEND);

		glDisable(GL_TEXTURE_2D);
		glDisable(GL_BLEND);

		glRasterPos2i(0, 0);
		glPixelZoom(1, -1);
		glDrawPixels(
			img->sysSizeX,
			img->sizeY,
			GL_RGBA,
			emu_pixelPhysFormats[img->pixelFormat],
			img->data
			);

		if (textureEnabled) {
			glEnable(GL_TEXTURE_2D);
		}
		if (blendingEnabled) {
			glEnable(GL_BLEND);
		}
	}
    #endif
}
