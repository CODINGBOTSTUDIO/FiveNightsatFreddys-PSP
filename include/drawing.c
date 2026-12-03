#include "oslib.h"

unsigned int *osl_list = NULL;

void *osl_curTexture = NULL;
void *osl_curPalette = NULL;
void *osl_curDrawBuf = (void*)0;
void *osl_curDispBuf = (void*)0;

int osl_bilinearFilterEnabled = 0;
int osl_ditheringEnabled = 0;
int osl_isDrawingStarted = 0;
int osl_currentAlphaEffect = 0;
int osl_colorKeyEnabled = 0;
int osl_colorKeyValue = 0;
int osl_alignBuffer = 3;
int osl_doubleBuffer = 1;
int osl_textureEnabled = 1;
int osl_alphaTestEnabled = 0;
int osl_currentTexWrapU = 0;
int osl_currentTexWrapV = 0;

OSL_COLOR osl_currentAlphaCoeff = 0xFFFFFFFF;
OSL_COLOR osl_currentAlphaCoeff2 = 0xFFFFFFFF;

OSL_IMAGE osl_defaultBufferImage;
OSL_IMAGE osl_secondaryBufferImage;
OSL_IMAGE *osl_curBuf = NULL;

const int osl_pixelWidth[] = {16, 16, 16, 32, 4, 8};

const u8 osl_paletteSizes[] = {
	0,
	0,
	0,
	0,
	4,
	8
};

void oslSetAlpha2(u32 effect, u32 coeff1, u32 coeff2) {
	int effet;
	osl_currentAlphaEffect = effect | OSL_FX_COLOR;

	if (effect > OSL_FX_NONE) {
		effet = effect & ~OSL_FX_COLOR;

		if (effet == OSL_FX_RGBA) {
			sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
			sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
			sceGuAmbientColor(0xFFFFFFFF);
			osl_currentAlphaCoeff = 0xFFFFFFFF;
			sceGuEnable(GU_BLEND);
			return;
		}

		if (!(effect & OSL_FX_COLOR)) {
			coeff1 = (coeff1 << 24) | 0xFFFFFF;
		}

		if (effet == OSL_FX_ALPHA) {
			sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
			sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
			sceGuAmbientColor(coeff1);
			osl_currentAlphaCoeff = coeff1;
		} else if (effet == OSL_FX_ADD) {
			sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_FIX, 0, coeff2);
			sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
			sceGuAmbientColor(coeff1);
			osl_currentAlphaCoeff = coeff1;
			osl_currentAlphaCoeff2 = coeff2;
		} else if (effet == OSL_FX_SUB) {
			sceGuBlendFunc(GU_REVERSE_SUBTRACT, GU_SRC_ALPHA, GU_FIX, 0, coeff2);
			sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
			sceGuAmbientColor(coeff1);
			osl_currentAlphaCoeff = coeff1;
			osl_currentAlphaCoeff2 = coeff2;
		}

		sceGuEnable(GU_BLEND);
	} else {
		osl_currentAlphaCoeff = 0xFFFFFFFF;
		sceGuDisable(GU_BLEND);
	}
}

void oslSetAlphaWrite(int action, int value1, int value2) {
#ifdef PSP
	if (action == OSL_FXAW_SET) {
		sceGuStencilFunc(GU_ALWAYS, value1, 0xFF);
		sceGuStencilOp(GU_KEEP, GU_REPLACE, GU_REPLACE);
		sceGuEnable(GU_STENCIL_TEST);
	} else if (action == OSL_FXAW_NONE) {
		sceGuDisable(GU_STENCIL_TEST);
	}
#endif
}

void oslDisableTransparentColor() {
	osl_colorKeyEnabled = 0;
	sceGuDisable(GU_COLOR_TEST);
}

void oslSetTransparentColor(OSL_COLOR color) {
	osl_colorKeyEnabled = 1;
	osl_colorKeyValue = color;

	sceGuColorFunc(GU_NOTEQUAL, color, 0xFFFFFFFF);
	sceGuEnable(GU_COLOR_TEST);
}

int oslConvertColor(int pfDst, int pfSrc, int color) {
	int r = 0, g = 0, b = 0, a = 0;

	if (pfSrc == pfDst) {
		return color;
	}

	switch (pfSrc) {
	case OSL_PF_8888:
		oslRgbaGet8888(color, r, g, b, a);
		break;
	case OSL_PF_5650:
		oslRgbGet5650f(color, r, g, b);
		a = 0xff;
		break;
	case OSL_PF_5551:
		oslRgbaGet5551f(color, r, g, b, a);
		break;
	case OSL_PF_4444:
		oslRgbaGet4444f(color, r, g, b, a);
		break;
	default:
		break;
	}

	switch (pfDst) {
	case OSL_PF_8888:
		color = RGBA(r, g, b, a);
		break;
	case OSL_PF_5650:
		color = RGB16(r, g, b);
		break;
	case OSL_PF_5551:
		color = RGBA15(r, g, b, a);
		break;
	case OSL_PF_4444:
		color = RGBA12(r, g, b, a);
		break;
	default:
		break;
	}

	return color;
}

int oslConvertColorEx(OSL_PALETTE *p, int pfDst, int pfSrc, int color) {
	int r = 0, g = 0, b = 0, a = 0;

	if (pfSrc == pfDst) {
		return color;
	}

	if (!p) {
		return oslConvertColor(pfDst, pfSrc, color);
	}

	switch (pfSrc) {
	case OSL_PF_8888:
		oslRgbaGet8888(color, r, g, b, a);
		break;
	case OSL_PF_5650:
		oslRgbGet5650f(color, r, g, b);
		a = 0xff;
		break;
	case OSL_PF_5551:
		oslRgbaGet5551f(color, r, g, b, a);
		break;
	case OSL_PF_4444:
		oslRgbaGet4444f(color, r, g, b, a);
		break;
	case OSL_PF_8BIT:
	case OSL_PF_4BIT:
		color = oslConvertColor(OSL_PF_8888, p->pixelFormat, oslGetPaletteColor(p, color));
		break;
	}

	switch (pfDst) {
	case OSL_PF_8888:
		color = RGBA(r, g, b, a);
		break;
	case OSL_PF_5650:
		color = RGB16(r, g, b);
		break;
	case OSL_PF_5551:
		color = RGBA15(r, g, b, a);
		break;
	case OSL_PF_4444:
		color = RGBA12(r, g, b, a);
		break;
	case OSL_PF_8BIT:
	case OSL_PF_4BIT: {
		for (u32 i = 0; i < p->nElements; i++) {
			if (oslGetPaletteColor(p, i) == color) {
				return i;
			}
		}
		break;
	}
	}

	return color;
}

void oslDrawTile(int u, int v, int x, int y, int tX, int tY) {
	OSL_FAST_VERTEX *vertices = (OSL_FAST_VERTEX*)sceGuGetMemory(2 * sizeof(OSL_FAST_VERTEX));

	vertices[0].u = u;
	vertices[0].v = v;
	vertices[0].x = x;
	vertices[0].y = y;
	vertices[0].z = 0;

	vertices[1].u = u + tX;
	vertices[1].v = v + tY;
	vertices[1].x = x + tX;
	vertices[1].y = y + tY;
	vertices[1].z = 0;

	sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, vertices);
}

void oslStartDrawing() {
	if (osl_isDrawingStarted) {
		return;
	}

	osl_isDrawingStarted = 1;
	osl_curTexture = NULL;
	osl_curPalette = NULL;
	sceGuStart(GU_DIRECT, osl_list);

	oslSetAlpha(OSL_FX_RGBA, 0xff);
}

void oslEndDrawing() {
	if (!osl_isDrawingStarted) {
		return;
	}
	sceGuFinish();
	sceGuSync(0, 0);
	osl_isDrawingStarted = 0;
}

void oslSyncDrawing() {
	if (osl_isDrawingStarted) {
		sceGuFinish();
		sceGuSync(0, 0);
		sceGuStart(GU_DIRECT, osl_list);
	}
}

void oslSetSysDisplayListSize(int newSize) {
	oslEndDrawing();

	if (osl_list) {
		free(osl_list);
	}

	osl_list = (unsigned int*)memalign(16, newSize);
}

void oslInitGfx(int pixelFormat, int bDoubleBuffer) {
	u8 *baseAdr;
	bool alreadyInited = (osl_list != NULL);

	osl_doubleBuffer = bDoubleBuffer;

	if (!alreadyInited) {
		oslSetupFTrigo();
		oslSetSysDisplayListSize(1 << 20);
		sceGuInit();
	}

	sceGuStart(GU_DIRECT, osl_list);
	sceGuDisplay(0);
	sceGuDrawBuffer(pixelFormat, (void*)0, 512);

	if (bDoubleBuffer) {
		sceGuDispBuffer(480, 272, (void*)((0x22000 * osl_pixelWidth[pixelFormat]) >> 3), 512);
		baseAdr = (u8*)(OSL_UVRAM_BASE + ((0x22000 * 2 * osl_pixelWidth[pixelFormat]) >> 3));
		osl_curDrawBuf = (void*)OSL_UVRAM_BASE;
		osl_curDispBuf = (void*)(OSL_UVRAM_BASE + ((0x22000 * osl_pixelWidth[pixelFormat]) >> 3));
	} else {
		sceGuDispBuffer(480, 272, (void*)0, 512);
		baseAdr = (u8*)(OSL_UVRAM_BASE + ((0x22000 * osl_pixelWidth[pixelFormat]) >> 3));
		osl_curDrawBuf = (void*)OSL_UVRAM_BASE;
		osl_curDispBuf = osl_curDrawBuf;
	}

	sceGuDepthBuffer((void*)((u32)baseAdr - (u32)OSL_UVRAM_BASE), 512);
	baseAdr = (u8*)((u32)baseAdr + 0x22000 * 2);
	sceGuOffset(2048 - 480 / 2, 2048 - 272 / 2);
	sceGuViewport(2048, 2048, 480, 272);
	sceGuDepthRange(65535, 0);
	sceGuScissor(0, 0, 480, 272);
	sceGuEnable(GU_SCISSOR_TEST);
	sceGuDepthFunc(GU_GEQUAL);
	sceGuDisable(GU_DEPTH_TEST);
	sceGuFrontFace(GU_CW);
	sceGuShadeModel(GU_SMOOTH);
	sceGuEnable(GU_CULL_FACE);
	sceGuEnable(GU_CLIP_PLANES);
	sceGuEnable(GU_BLEND);
	sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);

	sceGuEnable(GU_TEXTURE_2D);
	osl_textureEnabled = 1;
	sceGuDisable(GU_ALPHA_TEST);
	osl_alphaTestEnabled = 0;
	sceGuDisable(GU_DITHER);
	osl_ditheringEnabled = 0;
	osl_bilinearFilterEnabled = 0;
	oslSetTextureWrap(OSL_TW_REPEAT, OSL_TW_REPEAT);

	oslVramMgrInit();
	oslVramMgrSetParameters((void*)baseAdr, (u32)OSL_UVRAM_END - (u32)baseAdr);

	osl_isDrawingStarted = 0;

	sceGuFinish();
	sceGuSync(0, 0);
	sceDisplayWaitVblankStart();
	sceGuDisplay(1);

	memset(&osl_defaultBufferImage, 0, sizeof(osl_defaultBufferImage));
	osl_defaultBufferImage.sizeX = 480;
	osl_defaultBufferImage.sizeY = 272;
	osl_defaultBufferImage.realSizeX = 512;
	osl_defaultBufferImage.realSizeY = 272;
	osl_defaultBufferImage.pixelFormat = pixelFormat;
	osl_defaultBufferImage.location = OSL_IN_VRAM;
	osl_defaultBufferImage.data = osl_curDrawBuf;
	osl_defaultBufferImage.sysSizeX = 512;
	osl_defaultBufferImage.sysSizeY = 512;
	osl_defaultBufferImage.totalSize = (0x22000 * osl_pixelWidth[pixelFormat]) >> 3;
	oslSetImageTile(&osl_defaultBufferImage, 0, 0, 480, 272);
	osl_curBuf = &osl_defaultBufferImage;

	memcpy(&osl_secondaryBufferImage, &osl_defaultBufferImage, sizeof(osl_secondaryBufferImage));
	osl_secondaryBufferImage.data = osl_curDispBuf;

	oslStartDrawing();
	oslSetAlpha(OSL_FX_RGBA, 0);

	if (!alreadyInited)
		oslInitConsole();
}

void oslSwapBuffers()
{
	if (osl_curBuf != OSL_DEFAULT_BUFFER) {
		oslSetDrawBuffer(OSL_DEFAULT_BUFFER);
	}

	osl_curDispBuf = osl_curDrawBuf;

	if (osl_doubleBuffer) {
#ifdef PSP
		osl_curDrawBuf = oslAddVramPrefixPtr(sceGuSwapBuffers());
#else
		osl_curDrawBuf = oslGetUncachedPtr(sceGuSwapBuffers());
#endif
	}

	osl_defaultBufferImage.data = osl_curDrawBuf;
	osl_secondaryBufferImage.data = osl_curDispBuf;
}

void oslSetBilinearFilter(int enabled)
{
	osl_bilinearFilterEnabled = enabled;
	int filterMode = enabled ? GU_LINEAR : GU_NEAREST;
	sceGuTexFilter(filterMode, filterMode);
}

void oslSetDithering(int enabled)
{
	osl_ditheringEnabled = enabled;
	if (enabled) {
		sceGuEnable(GU_DITHER);
	} else {
		sceGuDisable(GU_DITHER);
	}
}

void oslSetAlphaTest(int condition, int value)
{
	if (!osl_alphaTestEnabled) {
		sceGuAlphaFunc(condition, value, 0xFF);
		sceGuEnable(GU_ALPHA_TEST);
		osl_alphaTestEnabled = 1;
	}
}

void oslDisableAlphaTest()
{
	if (osl_alphaTestEnabled) {
		sceGuDisable(GU_ALPHA_TEST);
		osl_alphaTestEnabled = 0;
	}
}

void oslClearScreen(int backColor)
{
	sceGuClearColor(backColor);
	sceGuClear(GU_COLOR_BUFFER_BIT);
}

void oslSetScreenClipping(int x0, int y0, int x1, int y1)
{
	sceGuScissor(x0, y0, x1, y1);
	sceGuEnable(GU_SCISSOR_TEST);
}

void oslEndGfx()
{
	sceGuTerm();

	if (osl_list) {
		free(osl_list);
		osl_list = NULL;
	}
}

void oslSetDepthTest(int enabled)
{
	if (enabled) {
		sceGuEnable(GU_DEPTH_TEST);
	} else {
		sceGuDisable(GU_DEPTH_TEST);
	}
	osl_alphaTestEnabled = enabled;
}
