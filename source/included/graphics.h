#include "image.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void* guGetMemoryChecked(size_t size);
void guFinishPendingDraws(void);

#ifdef __cplusplus
}
#endif

void drawSpriteAlpha(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha);
void drawSpriteFade(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha);

void drawSpriteAlphaScaled(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha, float scale);
void drawSpriteFadeScaled(int sx, int sy, int width, int height, Image* source, int dx, int dy, int alpha, float scale);

void drawRect(int x, int y, int width, int height, unsigned int color);