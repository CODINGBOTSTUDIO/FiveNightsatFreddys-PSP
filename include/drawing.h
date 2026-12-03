#ifndef _OSL_DRAWING_H_
#define _OSL_DRAWING_H_

#if __has_include("osl_config.h")
#include "osl_config.h"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef PSP
#undef RGB
#endif

#ifndef __cplusplus
#define bool char
#endif


typedef unsigned long OSL_COLOR;


extern void oslInitGfx(int pixelFormat, int bDoubleBuffer);

extern void oslStartDrawing();

extern void oslEndDrawing();

extern void oslSyncDrawing();

extern void oslSwapBuffers();

extern void oslEndGfx();

extern void oslSetSysDisplayListSize(int newSize);



extern void oslClearScreen(int backColor);

extern void oslSetScreenClipping(int x0, int y0, int x1, int y1);

extern void oslSetDepthTest(int enabled);

	#define oslResetScreenClipping() oslSetScreenClipping(0, 0, osl_curBuf->sizeX, osl_curBuf->sizeY)

extern void oslSetAlpha2(u32 effect, u32 coeff1, u32 coeff2);

static inline void oslSetAlpha(u32 effect, u32 coeff1)
{
	oslSetAlpha2(effect, coeff1, 0xFFFFFFFF);
}

typedef struct
{
	int effect;
	int coeff1;
	int coeff2;
} OSL_ALPHA_PARAMS;

extern int osl_currentAlphaEffect;

extern OSL_COLOR osl_currentAlphaCoeff;

extern OSL_COLOR osl_currentAlphaCoeff2;

static inline void oslGetAlphaEx(OSL_ALPHA_PARAMS *alpha)
{
	alpha->effect = osl_currentAlphaEffect;
	alpha->coeff1 = osl_currentAlphaCoeff;
	alpha->coeff2 = osl_currentAlphaCoeff2;
}

static inline void oslSetAlphaEx(OSL_ALPHA_PARAMS *alpha)
{
	oslSetAlpha2(alpha->effect, alpha->coeff1, alpha->coeff2);
}

extern void oslSetBilinearFilter(int enabled);

extern void oslSetDithering(int enabled);

extern void oslSetTransparentColor(OSL_COLOR color);

extern void oslDisableTransparentColor();

extern int osl_bilinearFilterEnabled;

extern int osl_ditheringEnabled;

extern int osl_colorKeyEnabled;

enum
{
	OSL_FX_NONE = 0,
	OSL_FX_FLAT,
	OSL_FX_ALPHA,
	OSL_FX_ADD,
	OSL_FX_SUB
};

	#define OSL_FX_DEFAULT OSL_FX_RGBA

	#define OSL_FX_OPAQUE OSL_FX_NONE

	#define OSL_FX_TINT (OSL_FX_ALPHA | OSL_FX_COLOR)

	#define OSL_FX_RGBA 0x100

	#define OSL_FX_COLOR 0x1000


extern int osl_colorKeyValue;



	#define RGB(r, v, b) ((u32)(r) | ((u32)(v) << 8) | ((u32)(b) << 16) | ((u32)0xff << 24))

	#define RGBA(r, v, b, a) ((u32)(r) | ((u32)(v) << 8) | ((u32)(b) << 16) | ((u32)(a) << 24))

	#define RGB12(r, v, b) ((((b) >> 4) << 8) | (((v) >> 4) << 4) | ((r) >> 4) | (0xf << 12))

	#define RGBA12(r, v, b, a) ((((a) >> 4) << 12) | (((b) >> 4) << 8) | (((v) >> 4) << 4) | ((r) >> 4))

	#define RGB15(r, v, b) ((((b) >> 3) << 10) | (((v) >> 3) << 5) | ((r) >> 3) | (1 << 15))

	#define RGBA15(r, v, b, a) ((((a) >> 7) << 15) | (((b) >> 3) << 10) | (((v) >> 3) << 5) | ((r) >> 3))

	#define RGB16(r, v, b) ((((b) >> 3) << 11) | (((v) >> 2) << 5) | ((r) >> 3))


	#define oslRgbaGet8888(data, r, g, b, a) ((r) = ((data) & 0xff), (g) = (((data) >> 8) & 0xff), (b) = (((data) >> 16) & 0xff), (a) = (((data) >> 24) & 0xff))

	#define oslRgbaGet4444(data, r, g, b, a) ((r) = ((data) & 0xf) << 4, (g) = (((data) >> 4) & 0xf) << 4, (b) = (((data) >> 8) & 0xf) << 4, (a) = (((data) >> 12) & 0xf) << 4)

	#define oslRgbaGet5551(data, r, g, b, a) ((r) = ((data) & 0x1f) << 3, (g) = (((data) >> 5) & 0x1f) << 3, (b) = (((data) >> 10) & 0x1f) << 3, (a) = (((data) >> 15) & 0x1) << 7)

	#define oslRgbGet5650(data, r, g, b) ((r) = ((data) & 0x1f) << 3, (g) = (((data) >> 5) & 0x3f) << 2, (b) = (((data) >> 11) & 0x1f) << 3)

	#define oslRgbaGet4444f(data, r, g, b, a) ((r) = ((data) & 0xf) << 4 | ((data) & 0xf), (g) = (((data) >> 4) & 0xf) << 4 | (((data) >> 4) & 0xf), (b) = (((data) >> 8) & 0xf) << 4 | (((data) >> 8) & 0xf), (a) = (((data) >> 12) & 0xf) << 4 | (((data) >> 12) & 0xf))

	#define oslRgbaGet5551f(data, r, g, b, a) ((r) = ((data) & 0x1f) << 3 | ((data) & 0x1f) >> 2, (g) = (((data) >> 5) & 0x1f) << 3 | (((data) >> 5) & 0x1f) >> 2, (b) = (((data) >> 10) & 0x1f) << 3 | (((data) >> 10) & 0x1f) >> 2, (a) = (((data) >> 15) & 0x1) * 255)

	#define oslRgbGet5650f(data, r, g, b) ((r) = ((data) & 0x1f) << 3 | ((data) & 0x1f) >> 2, (g) = (((data) >> 5) & 0x3f) << 2 | (((data) >> 5) & 0x3f) >> 4, (b) = (((data) >> 11) & 0x1f) << 3 | (((data) >> 10) & 0x1f) >> 2)



extern void oslDrawLine(int x0, int y0, int x1, int y1, OSL_COLOR color);

extern void oslDrawRect(int x0, int y0, int x1, int y1, OSL_COLOR color);

extern void oslDrawFillRect(int x0, int y0, int x1, int y1, OSL_COLOR color);

extern void oslDrawGradientRect(int x0, int y0, int x1, int y1, OSL_COLOR c1, OSL_COLOR c2, OSL_COLOR c3, OSL_COLOR c4);



extern void oslSwizzleTexture(u8 *out, const u8 *in, unsigned int width, unsigned int height);

extern void oslUnswizzleTexture(u8 *out, const u8 *in, unsigned int width, unsigned int height);

extern void oslDrawTile(int u, int v, int x, int y, int tX, int tY);


	#define OSL_PALETTEDATA16 unsigned short __attribute__((aligned(16)))

	#define OSL_PALETTEDATA32 unsigned long __attribute__((aligned(16)))

typedef struct
{
	short pixelFormat;
	short nElements;
	short location;
	void *data;
} OSL_PALETTE;

enum OSL_IMAGE_FLAGS
{
	OSL_IMAGE_SWIZZLED = 1,
	OSL_IMAGE_COPY = 2,
	OSL_IMAGE_AUTOSTRIP = 4
};

typedef struct
{
	u16 sizeX, sizeY;
	u16 sysSizeX, sysSizeY;
	u16 realSizeX, realSizeY;
	void *data;
	u8 flags;
	int totalSize;
	short location;
	short pixelFormat;

	OSL_PALETTE *palette;
	u16 frameSizeX, frameSizeY;

	int x, y;
	int stretchX, stretchY;
	float offsetX0, offsetY0, offsetX1, offsetY1;
	int centerX, centerY;
	int angle;

} OSL_IMAGE;

typedef enum OSL_LOCATION_FLAGS
{
	OSL_IN_NONE = 0,
	OSL_IN_VRAM = 1,
	OSL_IN_RAM = 2,
	OSL_LOCATION_MASK = 7,
	OSL_SWIZZLED = 8,
	OSL_UNSWIZZLED = 16
} OSL_LOCATION_FLAGS;

enum OSL_PIXELFORMATS
{
	OSL_PF_5650 = GU_PSM_5650,
	OSL_PF_5551 = GU_PSM_5551,
	OSL_PF_4444 = GU_PSM_4444,
	OSL_PF_8888 = GU_PSM_8888,
	OSL_PF_4BIT = GU_PSM_T4,
	OSL_PF_8BIT = GU_PSM_T8
};

extern OSL_IMAGE *oslCreateImage(int larg, int haut, short location, short pixelFormat);

extern void oslDeleteImage(OSL_IMAGE *img);

extern OSL_IMAGE *oslLoadImageFile(char *filename, int location, int pixelFormat);

extern OSL_IMAGE *oslLoadImageFilePNG(char *filename, int location, int pixelFormat);

extern OSL_IMAGE *oslLoadImageFileJPG(char *filename, int location, int pixelFormat);

extern OSL_IMAGE *oslLoadImageFileGIF(char *filename, int location, int pixelFormat);

extern int osl_autoSwizzleImages;

static inline void oslSetImageAutoSwizzle(int enabled)
{
	osl_autoSwizzleImages = enabled;
}

extern int osl_alignBuffer;

extern void *oslAllocImageData(OSL_IMAGE *img, int location);

extern void oslFreeImageData(OSL_IMAGE *img);

	#define oslAddVramPrefixPtr(adr) ((void *)((int)(adr) | 0x04000000))

	#define oslRemoveVramPrefixPtr(adr) ((void *)((int)(adr) & (~0x04000000)))

extern int oslImageLocationIsSwizzled(int location);


	#ifdef PSP
	#define oslDrawImageXY(img, px, py) ({ (img)->x=(px), (img)->y=(py); oslDrawImage(img); })

	#define oslDrawImageSimpleXY(img, px, py) ({ (img)->x=(px), (img)->y=(py); oslDrawImageSimple(img); })
	#else
	#define oslDrawImageXY(img, px, py)       \
		{                                     \
			(img)->x = (px), (img)->y = (py); \
			oslDrawImage(img);                \
		}

	#define oslDrawImageSimpleXY(img, px, py) \
		{                                     \
			(img)->x = (px), (img)->y = (py); \
			oslDrawImageSimple(img);          \
		}
	#endif

extern void oslDrawImage(OSL_IMAGE *img);

extern void oslDrawImageSimple(OSL_IMAGE *img);

extern void oslDrawImageBig(OSL_IMAGE *img);



#ifdef PSP
	#define oslSetImageTile(img, x0, y0, x1, y1) ({ (img)->offsetX0=(float)x0, (img)->offsetY0=(float)y0, (img)->offsetX1=(float)x1, (img)->offsetY1=(float)y1; (img)->stretchX = oslAbs((int)((float)((img)->offsetX1) - (float)((img)->offsetX0))), (img)->stretchY = oslAbs((int)((float)((img)->offsetY1) - (float)((img)->offsetY0))); })

	#define oslSetImageTileSize(img, x0, y0, x1, y1) ({ (img)->offsetX0 = (float)(x0), (img)->offsetY0 = (float)(y0), (img)->offsetX1 = (float)(x0) + (float)(x1), (img)->offsetY1 = (float)(y0) + (float)(y1), (img)->stretchX = (int)(x1), (img)->stretchY = (int)(y1); })

	#define oslResetImageTile(img) ({ (img)->offsetX0=0, (img)->offsetY0=0, (img)->offsetX1=(img)->sizeX, (img)->offsetY1=(img)->sizeY; (img)->stretchX = (img)->sizeX, (img)->stretchY = (img)->sizeY; })

	#define oslMirrorImageH(img) ({ float ___tmp;  ___tmp = (img)->offsetX0; (img)->offsetX0 = (img)->offsetX1; (img)->offsetX1 = ___tmp; })

	#define oslMirrorImageV(img) ({ float ___tmp;  ___tmp = (img)->offsetY0; (img)->offsetY0 = (img)->offsetY1; (img)->offsetY1 = ___tmp; })
#else
	#define oslSetImageTile(img, x0, y0, x1, y1)                                                                                                                                        \
		{                                                                                                                                                                               \
			(img)->offsetX0 = (float)x0, (img)->offsetY0 = (float)y0, (img)->offsetX1 = (float)x1, (img)->offsetY1 = (float)y1;                                                         \
			(img)->stretchX = oslAbs((int)((float)((img)->offsetX1) - (float)((img)->offsetX0))), (img)->stretchY = oslAbs((int)((float)((img)->offsetY1) - (float)((img)->offsetY0))); \
		}

	#define oslSetImageTileSize(img, x0, y0, x1, y1)                                                                                                                                                                          \
		{                                                                                                                                                                                                                     \
			(img)->offsetX0 = (float)(x0), (img)->offsetY0 = (float)(y0), (img)->offsetX1 = (float)(x0) + (float)(x1), (img)->offsetY1 = (float)(y0) + (float)(y1), (img)->stretchX = (int)(x1), (img)->stretchY = (int)(y1); \
		}

	#define oslResetImageTile(img)                                                                                    \
		{                                                                                                             \
			(img)->offsetX0 = 0, (img)->offsetY0 = 0, (img)->offsetX1 = (img)->sizeX, (img)->offsetY1 = (img)->sizeY; \
			(img)->stretchX = (img)->sizeX, (img)->stretchY = (img)->sizeY;                                           \
		}

	#define oslMirrorImageH(img)               \
		{                                      \
			float ___tmp;                      \
			___tmp = (img)->offsetX0;          \
			(img)->offsetX0 = (img)->offsetX1; \
			(img)->offsetX1 = ___tmp;          \
		}

	#define oslMirrorImageV(img)               \
		{                                      \
			float ___tmp;                      \
			___tmp = (img)->offsetY0;          \
			(img)->offsetY0 = (img)->offsetY1; \
			(img)->offsetY1 = ___tmp;          \
		}

#endif

	#define oslImageIsMirroredH(img) ((img)->offsetX1 > (img)->offsetX0)

	#define oslImageIsMirroredV(img) ((img)->offsetY1 > (img)->offsetY0)

	#define oslImageRotMoveX(img, x) ((((x) + (img)->centerX * (img)->stretchX) / (img)->sizeX))

	#define oslImageRotMoveY(img, y) ((((y) + (img)->centerY * (img)->stretchY) / (img)->sizeY))

	#define oslSetImageRotCenter(img) ((img)->centerX = (int)oslAbs((img)->offsetX1 - (img)->offsetX0) >> 1, (img)->centerY = (int)oslAbs((img)->offsetY1 - (img)->offsetY0) >> 1)

	#define oslImageSetRotCenter oslSetImageRotCenter

	#define oslCorrectImageHalfBorder(img) ((img)->offsetX0 = (img)->offsetX0 + 0.5f, (img)->offsetY0 = (img)->offsetY0 + 0.5f, (img)->offsetX1 = (img)->offsetX1 - 0.5f, (img)->offsetY1 = (img)->offsetY1 - 0.5f, img->stretchX--, img->stretchY--)

	#define oslResetImageHalfBorder(img) ((img)->offsetX0 = (img)->offsetX0 - 0.5f, (img)->offsetY0 = (img)->offsetY0 - 0.5f, (img)->offsetX1 = (img)->offsetX1 + 0.5f, (img)->offsetY1 = (img)->offsetY1 + 0.5f, img->stretchX++, img->stretchY++)

	#define oslGetImageWidth(img) ((int)oslAbs((img)->offsetX1 - (img)->offsetX0))

	#define oslGetImageHeight(img) ((int)oslAbs((img)->offsetY1 - (img)->offsetY0))

	#define oslGetImageSizeX oslGetImageWidth

	#define oslGetImageSizeY oslGetImageHeight



extern OSL_IMAGE *oslCreateImageTile(OSL_IMAGE *img, int offsetX0, int offsetY0, int offsetX1, int offsetY1);

extern OSL_IMAGE *oslCreateImageTileSize(OSL_IMAGE *img, int offsetX0, int offsetY0, int width, int height);

extern OSL_IMAGE *oslConvertImageTo(OSL_IMAGE *imgOriginal, int newLocation, int newFormat);

extern OSL_IMAGE *oslCreateImageCopy(OSL_IMAGE *src, int newLocation);

extern OSL_IMAGE *oslCreateSwizzledImage(OSL_IMAGE *src, int newLocation);

extern void oslCopyImageTo(OSL_IMAGE *imgDst, OSL_IMAGE *imgSrc);

extern void oslSwizzleImage(OSL_IMAGE *img);

extern void oslUnswizzleImage(OSL_IMAGE *img);

extern void oslSwizzleImageTo(OSL_IMAGE *imgDst, OSL_IMAGE *imgSrc);

extern bool oslMoveImageTo(OSL_IMAGE *img, int newLocation);

extern void oslClearImage(OSL_IMAGE *img, int color);

extern int oslWriteImageFile(OSL_IMAGE *img, const char *filename, int flags);

extern int oslWriteImageFilePNG(OSL_IMAGE *img, const char *filename, int flags);

extern void oslResetImageProperties(OSL_IMAGE *img);

extern void oslScaleImage(OSL_IMAGE *dstImg, OSL_IMAGE *srcImg, int newX, int newY, int newWidth, int newHeight);

extern OSL_IMAGE *oslScaleImageCreate(OSL_IMAGE *img, short newLocation, int newWidth, int newHeight, short newPixelFormat);

enum OSL_WRITE_FLAGS
{
	OSL_WRI_ALPHA = 1
};



static inline void oslSetImageFrameSize(OSL_IMAGE *img, u16 width, u16 height)
{
	img->frameSizeX = width;
	img->frameSizeY = height;
}

extern void oslSetImageFrame(OSL_IMAGE *img, int frame);



extern OSL_PALETTE *oslCreatePaletteEx(int size, int location, short pixelFormat);

static inline OSL_PALETTE *oslCreatePalette(int size, short pixelFormat)
{
	return oslCreatePaletteEx(size, OSL_IN_RAM, pixelFormat);
}

extern OSL_PALETTE *oslCreatePaletteFrom(void *data, int size, short pixelFormat);

extern void oslDeletePalette(OSL_PALETTE *p);

extern int oslGetPaletteColor(OSL_PALETTE *p, int index);

extern void oslUncachePalette(OSL_PALETTE *pal);



static inline void oslUncacheImageData(OSL_IMAGE *img)
{
	if (img != NULL)
		sceKernelDcacheWritebackInvalidateRange(img->data, img->totalSize);
}

extern void oslUncacheImage(OSL_IMAGE *img);

extern int oslGetImagePixel(OSL_IMAGE *img, unsigned int x, unsigned int y);

extern void oslSetImagePixel(OSL_IMAGE *img, unsigned int x, unsigned int y, int pixelValue);

	#define oslGetImageLine(img, y) ((char *)((img)->data) + (y) * (((img)->realSizeX * osl_pixelWidth[(img)->pixelFormat]) >> 3))

	#define oslGetImagePixelAddr(img, x, y) ((char *)((img)->data) + ((((y) * (img)->realSizeX + (x)) * osl_pixelWidth[(img)->pixelFormat]) >> 3))

	#define oslGetImagePixelAdr oslGetImagePixelAddr

void *oslGetSwizzledPixelAddr(OSL_IMAGE *img, unsigned int x, unsigned int y);

extern int oslConvertColor(int pfDst, int pfSrc, int color);

extern int oslConvertColorEx(OSL_PALETTE *p, int pfDst, int pfSrc, int color);

extern void oslLockImage(OSL_IMAGE *img);

extern void oslUnlockImage(OSL_IMAGE *img);

extern const int osl_pixelWidth[];

extern const u8 osl_paletteSizes[];



	#define oslGetDrawBuffer() osl_curBuf

	#define OSL_DEFAULT_BUFFER (&osl_defaultBufferImage)

	#define OSL_SECONDARY_BUFFER (&osl_secondaryBufferImage)

	#define OSL_SCREEN_WIDTH (osl_curBuf->sizeX)

	#define OSL_SCREEN_HEIGHT (osl_curBuf->sizeY)

extern void oslSetDrawBuffer(OSL_IMAGE *img);

extern void oslSetAlphaWrite(int action, int value1, int value2);

extern void oslSetAlphaTest(int condition, int value);

extern void oslDisableAlphaTest();

extern int osl_alphaTestEnabled;

enum OSL_FX_ALPHAWRITE
{
	OSL_FXAW_NONE,

	OSL_FXAW_SET,
};

enum OSL_FX_ALPHATEST
{
	OSL_FXAT_NEVER = GU_NEVER,

	OSL_FXAT_ALWAYS = GU_ALWAYS,

	OSL_FXAT_EQUAL = GU_EQUAL,

	OSL_FXAT_NOTEQUAL = GU_NOTEQUAL,

	OSL_FXAT_LESS = GU_LESS,

	OSL_FXAT_LEQUAL = GU_LEQUAL,

	OSL_FXAT_GREATER = GU_GREATER,

	OSL_FXAT_GEQUAL = GU_GEQUAL
};



	#define oslImageIsCopy(img) (img->flags & OSL_IMAGE_COPY)

	#define oslImageIsSwizzled(img) (img->flags & OSL_IMAGE_SWIZZLED)

	#define oslImageGetAutoStrip(img) (img->flags & OSL_IMAGE_AUTOSTRIP)

static inline void oslImageIsCopySet(OSL_IMAGE *img, bool enabled)
{
	if (enabled)
		img->flags |= OSL_IMAGE_COPY;
	else
		img->flags &= ~OSL_IMAGE_COPY;
}

static inline void oslImageIsSwizzledSet(OSL_IMAGE *img, bool enabled)
{
	if (enabled)
		img->flags |= OSL_IMAGE_SWIZZLED;
	else
		img->flags &= ~OSL_IMAGE_SWIZZLED;
}

static inline void oslImageSetAutoStrip(OSL_IMAGE *img, bool enabled)
{
	if (enabled)
		img->flags |= OSL_IMAGE_AUTOSTRIP;
	else
		img->flags &= ~OSL_IMAGE_AUTOSTRIP;
}





	#ifdef PSP
	#define oslEnableTexturing() ({ if (!osl_textureEnabled)  sceGuEnable(GU_TEXTURE_2D), osl_textureEnabled = 1; })

	#define oslDisableTexturing() ({ if (osl_textureEnabled)  sceGuDisable(GU_TEXTURE_2D), osl_textureEnabled = 0; })

	#else
	#define oslEnableTexturing()                                    \
		{                                                           \
			if (!osl_textureEnabled)                                \
			sceGuEnable(GU_TEXTURE_2D), osl_textureEnabled = 1; \
		}

	#define oslDisableTexturing()                                    \
		{                                                            \
			if (osl_textureEnabled)                                  \
			sceGuDisable(GU_TEXTURE_2D), osl_textureEnabled = 0; \
		}
	#endif

	#define OSL_SLICE_SIZE 64

extern int oslVerifyStripBlit(OSL_IMAGE *img);

extern int osl_currentTexWrapU;

extern int osl_currentTexWrapV;

static inline void oslSetTextureWrap(int u, int v)
{
	sceGuTexWrap(u, v);
	osl_currentTexWrapU = u;
	osl_currentTexWrapV = v;
}

enum OSL_TEXWRAP_MODES
{
	OSL_TW_REPEAT = GU_REPEAT,
	OSL_TW_CLAMP = GU_CLAMP,
};

extern void oslSetTexture(OSL_IMAGE *img);

extern void oslSetTexturePart(OSL_IMAGE *img, int x, int y);

OSL_COLOR oslBlendColors(OSL_COLOR c1, OSL_COLOR c2);

static inline OSL_COLOR oslBlendColor(OSL_COLOR c)
{
	return oslBlendColors(c, osl_currentAlphaCoeff);
}

extern unsigned int *osl_list;

extern int osl_textureEnabled;

extern void *osl_curTexture;

extern void *osl_curPalette;

extern void *osl_curDrawBuf;

extern void *osl_curDispBuf;

extern OSL_IMAGE osl_defaultBufferImage, osl_secondaryBufferImage, *osl_curBuf;

extern int osl_isDrawingStarted;



typedef struct
{
	float u, v;
	float x, y, z;
} OSL_PRECISE_VERTEX;

typedef struct
{
	unsigned short u, v;
	short x, y, z;
} OSL_FAST_VERTEX;

typedef struct
{
	unsigned short u, v;
	unsigned long color;
	short x, y, z;
} OSL_FAST_VERTEX_COLOR32;

typedef struct
{
	unsigned long color;
	short x, y, z;
} OSL_LINE_VERTEX;

typedef struct
{
	unsigned long color;
	short x, y, z;
} OSL_LINE_VERTEX_COLOR32;

typedef struct
{
	float u, v;
	short x, y, z;
} OSL_UVFLOAT_VERTEX;












#ifdef __cplusplus
}
#endif

#endif
