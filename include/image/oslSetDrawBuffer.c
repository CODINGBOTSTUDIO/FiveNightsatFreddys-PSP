#include "oslib.h"

void oslSetDrawBuffer(OSL_IMAGE *img) {
#ifdef PSP
	osl_curBuf = img;
	sceGuDrawBuffer(img->pixelFormat, oslRemoveVramPrefixPtr(img->data), img->sysSizeX);
#else
	if (img == osl_curBuf)
		return;

	emuConfigure2DTransfer(1);

	if ((osl_curBuf != OSL_SECONDARY_BUFFER && osl_curBuf != OSL_DEFAULT_BUFFER) ||
	    (img != OSL_DEFAULT_BUFFER && img != OSL_SECONDARY_BUFFER)) {
		emuGlReadPixels(0, 272 - osl_curBuf->sizeY, osl_curBuf->sysSizeX, osl_curBuf->sizeY, GL_RGBA,
		                osl_curBuf->pixelFormat, osl_curBuf->data);
	}

	if (img == OSL_SECONDARY_BUFFER || OSL_DEFAULT_BUFFER->data == OSL_SECONDARY_BUFFER->data) {
		glReadBuffer(GL_FRONT);
		glDrawBuffer(GL_FRONT);
	} else {
		glReadBuffer(GL_BACK);
		glDrawBuffer(GL_BACK);
	}

	if ((osl_curBuf != OSL_SECONDARY_BUFFER && osl_curBuf != OSL_DEFAULT_BUFFER) ||
	    (img != OSL_DEFAULT_BUFFER && img != OSL_SECONDARY_BUFFER)) {
		glRasterPos2i(0, 0);
		glPixelZoom(1, -1);
		glDrawPixels(img->sysSizeX, img->sizeY, GL_RGBA, emu_pixelPhysFormats[img->pixelFormat], img->data);
	}

	osl_curBuf = img;

	emuConfigure2DTransfer(0);
#endif

	oslSetScreenClipping(0, 0, img->sizeX, img->sizeY);
}
