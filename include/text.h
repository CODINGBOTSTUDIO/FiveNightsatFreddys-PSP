#ifndef TEXT_H
#define TEXT_H

#include "intraFont.h"



typedef struct {
	OSL_IMAGE *img;
	unsigned char *charWidths;
	unsigned short *charPositions;
	int isCharWidthConstant;
	int charWidth;
	int charHeight;
	int recentrage;
	unsigned char addedSpace;
	int fontType;
	intraFont *intra;
} OSL_FONT;

typedef struct {
	void *fontdata;
	short pixelFormat;
	unsigned char *charWidths;
	int charWidth;
	int charHeight;
	int lineWidth;
	int recentrage;
	unsigned char addedSpace;
	unsigned short paletteCount;
	unsigned long *paletteData;
} OSL_FONTINFO;

typedef struct {
	char strVersion[12];
	unsigned char pixelFormat;
	unsigned char variableWidth;
	int charWidth, charHeight;
	int lineWidth;
	unsigned char addedSpace;
	unsigned short paletteCount;
	unsigned char reserved[29];
} OSL_FONT_FORMAT_HEADER;

extern OSL_FONT *osl_curFont;

#define oslSetFont(f) (osl_curFont = f)

#define OSL_TEXT_TEXWIDTH 512
#define OSL_TEXT_TEXDECAL 9

#define OSL_FONT_OFT 1
#define OSL_FONT_INTRA 2

#define OSL_TEXT_CHARPOSXY(f,i) (f)->charPositions[i]&(OSL_TEXT_TEXWIDTH-1), ((f)->charPositions[i]>>OSL_TEXT_TEXDECAL)*(f)->charHeight

extern void oslInitConsole();

extern OSL_FONT *oslLoadFontFile(const char *filename);

extern OSL_FONT *oslLoadFont(OSL_FONTINFO *fi);

extern void oslDrawChar(int x, int y, unsigned char c);

extern void oslDrawString(int x, int y, const char *str);

extern void oslDrawStringLimited(int x, int y, int width, const char *str);

#define oslDrawStringf(x, y, ...) { char __str[1000]; sprintf(__str, __VA_ARGS__); oslDrawString(x, y, __str); }

extern void oslConsolePrint(const char *str);

extern void oslSetTextColor(OSL_COLOR color);

extern void oslSetBkColor(OSL_COLOR color);

extern void oslDrawTextBox(int x0, int y0, int x1, int y1, const char *text, int format);

extern void oslDrawTextBoxByWords(int x0, int y0, int x1, int y1, const char *text, int format);

extern void oslDeleteFont(OSL_FONT *f);

extern int oslGetStringWidth(const char *str);

extern int oslGetTextBoxHeight(int width, int maxHeight, const char *text, int format);

extern int osl_consolePosX;

extern int osl_consolePosY;

extern OSL_FONT *osl_sceFont;

extern OSL_FONTINFO osl_sceFontInfo;

extern int oslIntraFontInit(unsigned int options);

extern OSL_FONT *oslLoadIntraFontFile(const char *filename, unsigned int options);

extern void oslLoadAltIntraFontFile(OSL_FONT *font, const char *filename);

extern void oslIntraFontSetStyle(OSL_FONT *f, float size, unsigned int color, unsigned int shadowColor, float angle, unsigned int options);

extern float oslIntraFontPrintColumn(OSL_FONT *f, float x, float y, float width, const char *text);

extern void oslIntraFontShutdown();


#endif
