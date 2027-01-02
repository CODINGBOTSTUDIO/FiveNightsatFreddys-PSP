#include <pspgu.h>
#include <pspgum.h>

#include "included/graphics.h"
#include "included/image.h"

static Image *lastTexImage = NULL;
static int lastTexFunc = -1;
static unsigned int lastTexGen = 0;
static int clutModeReady = 0;

static void drawSpriteCore(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha, float scale, int texFunc)
{
    if (!source || !source->data || scale <= 0.0f) return;
    if (width <= 0 || height <= 0) return;
    if (source->textureWidth <= 0 || source->textureHeight <= 0) return;

    if (source != lastTexImage || texFunc != lastTexFunc || imageGen != lastTexGen){
        lastTexImage = source;
        lastTexFunc = texFunc;
        lastTexGen = imageGen;

        sceGuTexFunc(texFunc, GU_TCC_RGBA);
        sceGuTexMode(source->format, 0, 0, source->isSwizzled);
        sceGuTexImage(0, source->textureWidth, source->textureHeight, source->textureWidth, source->data);
        sceGuTexFilter(GU_NEAREST, GU_NEAREST);

        float u = 1.0f / (float)source->textureWidth;
        float v = 1.0f / (float)source->textureHeight;
        sceGuTexScale(u, v);

        if (source->palette) {
            if (!clutModeReady) {
                sceGuClutMode(GU_PSM_8888, 0, 0xff, 0);
                clutModeReady = 1;
            }
            sceGuClutLoad(source->format == GU_PSM_T8 ? 32 : 2, source->palette);
        }
    }

    struct BlitVertexAlpha {
        unsigned short u, v;
        u32 color;
        short x, y, z;
    } *vertices = (struct BlitVertexAlpha*)
		guGetMemoryChecked(2 * sizeof(struct BlitVertexAlpha));

	if (!vertices) {
		return;
	}

    vertices[0].u = sx;
    vertices[0].v = sy;
    vertices[0].x = dx;
    vertices[0].y = dy;
    vertices[0].z = 1;
    vertices[0].color = GU_RGBA(255, 255, 255, alpha);

    vertices[1].u = sx + width;
    vertices[1].v = sy + height;
    vertices[1].x = dx + (int)((float)width * scale + 0.5f);
    vertices[1].y = dy + (int)((float)height * scale + 0.5f);
    vertices[1].z = 1;
    vertices[1].color = GU_RGBA(255, 255, 255, alpha);

    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, vertices);
}

void drawSpriteAlpha(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha)
{
    drawSpriteCore(sx, sy, width, height, source, dx, dy, alpha, 1.0f, GU_TFX_REPLACE);
}

void drawSpriteFade(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha)
{
    drawSpriteCore(sx, sy, width, height, source, dx, dy, alpha, 1.0f, GU_TFX_MODULATE);
}

void drawSpriteAlphaScaled(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha, float scale)
{
    drawSpriteCore(sx, sy, width, height, source, dx, dy, alpha, scale, GU_TFX_REPLACE);
}

void drawSpriteFadeScaled(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha, float scale)
{
    drawSpriteCore(sx, sy, width, height, source, dx, dy, alpha, scale, GU_TFX_MODULATE);
}

void drawRect(int x, int y, int width, int height, unsigned int color)
{
    struct RectVertex {
        u32 color;
        short x, y, z;
    } *vertices = (struct RectVertex*)guGetMemoryChecked(2 * sizeof(struct RectVertex));

    if (!vertices) return;

    vertices[0].color = vertices[1].color = color;
    vertices[0].x = x;
    vertices[0].y = y;
    vertices[1].x = x + width;
    vertices[1].y = y + height;
    vertices[0].z = vertices[1].z = 1;

    sceGuDisable(GU_TEXTURE_2D);
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, vertices);
    sceGuEnable(GU_TEXTURE_2D);
}