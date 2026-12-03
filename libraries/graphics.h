#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <psptypes.h>

#define	PSP_LINE_SIZE 512
#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272

typedef u32 Color;
#define A(color) ((u8)(color >> 24 & 0xFF))
#define B(color) ((u8)(color >> 16 & 0xFF))
#define G(color) ((u8)(color >> 8 & 0xFF))
#define R(color) ((u8)(color & 0xFF))

typedef struct
{
	int textureWidth;
	int textureHeight;
	int imageWidth;
	int imageHeight;
	Color* data;
} Image;

extern Image* loadImage(const char* filename);

extern void blitImageToImage(int sx, int sy, int width, int height, Image* source, int dx, int dy, Image* destination);

extern void blitImageToScreen(int sx, int sy, int width, int height, Image* source, int dx, int dy);

extern void blitAlphaImageToImage(int sx, int sy, int width, int height, Image* source, int dx, int dy, Image* destination);

extern void blitAlphaImageToScreen(int sx, int sy, int width, int height, Image* source, int dx, int dy);

extern Image* createImage(int width, int height);

extern void freeImage(Image* image);

extern void clearImage(Color color, Image* image);

extern void clearScreen(Color color);

extern void fillImageRect(Color color, int x0, int y0, int width, int height, Image* image);

extern void fillScreenRect(Color color, int x0, int y0, int width, int height);

extern void putPixelScreen(Color color, int x, int y);

extern void putPixelImage(Color color, int x, int y, Image* image);

extern Color getPixelScreen(int x, int y);

extern Color getPixelImage(int x, int y, Image* image);

extern void printTextScreen(int x, int y, const char* text, u32 color);

extern void printTextImage(int x, int y, const char* text, u32 color, Image* image);

extern void saveImage(const char* filename, Color* data, int width, int height, int lineSize, int saveAlpha);

extern void flipScreen();

extern void initGraphics();

extern void disableGraphics();

void drawLineScreen(int x0, int y0, int x1, int y1, Color color);

extern void drawLineImage(int x0, int y0, int x1, int y1, Color color, Image* image);

extern Color* getVramDrawBuffer();

extern Color* getVramDisplayBuffer();

extern void guStart();

#endif
