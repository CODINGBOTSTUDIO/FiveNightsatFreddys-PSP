#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <malloc.h>
#include <setjmp.h>

#include <png.h>

#ifdef _PSP
#include <pspgu.h>
#include <pspkernel.h>
#else
#define GU_PSM_5650 (0)
#define GU_PSM_8888 (3)
#define GU_PSM_T4 (4)
#define GU_PSM_T8 (5)
#endif

#ifdef FNAF_DEBUG
    #define LOG(...) printf(__VA_ARGS__)
#else
    #define LOG(...) ((void)0)
#endif

#define png_infopp_NULL (png_infopp)NULL
#define int_p_NULL (int*)NULL
#define png_bytep_NULL (png_bytep)NULL

#include "included/image.h"
#include "included/graphics.h"

#define MAX(X, Y) ((X) > (Y) ? (X) : (Y))
int imageRamAlloc=0;

void *allocVRam(int length);
void freeVRam(void *address, int length);

extern Image *vimage[64];

static SceUID vramOwner = -1;

static inline int vramAllowed(void)
{
    return swizzleToVRam && vramOwner >= 0 && sceKernelGetThreadId() == vramOwner;
}

static inline void ramAllocAdd(int d)
{
    unsigned int intr = sceKernelCpuSuspendIntr();
    imageRamAlloc += d;
    sceKernelCpuResumeIntr(intr);
}

static inline void genBump(void)
{
    unsigned int intr = sceKernelCpuSuspendIntr();
    imageGen++;
    sceKernelCpuResumeIntr(intr);
}

#pragma pack(push, 1)
typedef struct SpriteEntry {
    char     name[96];
    uint32_t offset;
    uint32_t size;
    uint16_t width;
    uint16_t height;
    uint8_t  pixfmt;
    uint8_t  flags;
    uint32_t reserved;
    uint8_t  pad[14];
} SpriteEntry;
#pragma pack(pop)

static SpriteEntry* g_spriteEntries = NULL;
static uint32_t     g_spriteCount   = 0;
static FILE*        g_spriteFp      = NULL;
static int          g_spriteState   = 0;

static unsigned char* g_readBuf = NULL;
static uint32_t       g_readCap = 0;
static SceUID         g_loadLock = -1;

static void releaseBuf(void* p)
{
    if (p != g_readBuf) free(p);
}

#define CAM_BIG_BYTES   278528
#define CAM_SMALL_BYTES  69632
#define CAM_BIG_COUNT   6
#define CAM_SMALL_COUNT 4
#define CAM_POOL (CAM_BIG_COUNT + CAM_SMALL_COUNT)

static void*  g_pool[CAM_POOL];
static size_t g_poolSize[CAM_POOL];
static int    g_poolUsed[CAM_POOL];

#define BLOCK_UNIT  139264
#define BLOCK_COUNT 19

static unsigned char* g_block = NULL;
static unsigned char  g_blockUsed[BLOCK_COUNT];

static void* blockTake(size_t bytes)
{
    const int need = (int)((bytes + BLOCK_UNIT - 1) / BLOCK_UNIT);
    void* p = NULL;
    int i, run = 0;
    unsigned int intr = sceKernelCpuSuspendIntr();
    for (i = 0; g_block && i < BLOCK_COUNT; i++) {
        run = g_blockUsed[i] ? 0 : run + 1;
        if (run == need) {
            const int first = i - need + 1;
            g_blockUsed[first] = (unsigned char)need;
            for (i = first + 1; i < first + need; i++) g_blockUsed[i] = 0xff;
            p = g_block + (size_t)first * BLOCK_UNIT;
            break;
        }
    }
    sceKernelCpuResumeIntr(intr);
    return p;
}

static int blockGive(void* p)
{
    unsigned char* c = (unsigned char*)p;
    if (!g_block || c < g_block || c >= g_block + (size_t)BLOCK_COUNT * BLOCK_UNIT) return 0;

    const int first = (int)((c - g_block) / BLOCK_UNIT);
    unsigned int intr = sceKernelCpuSuspendIntr();
    memset(&g_blockUsed[first], 0, g_blockUsed[first]);
    sceKernelCpuResumeIntr(intr);
    return 1;
}

static void* poolTake(size_t bytes)
{
    void* p = NULL;
    int i;
    unsigned int intr = sceKernelCpuSuspendIntr();
    for (i = 0; i < CAM_POOL; i++)
        if (g_pool[i] && !g_poolUsed[i] && g_poolSize[i] == bytes) {
            g_poolUsed[i] = 1;
            p = g_pool[i];
            break;
        }
    sceKernelCpuResumeIntr(intr);
    return p;
}

static int poolGive(void* p)
{
    if (blockGive(p)) return 1;

    int i, found = 0;
    unsigned int intr = sceKernelCpuSuspendIntr();
    for (i = 0; i < CAM_POOL; i++)
        if (p && g_pool[i] == p) {
            g_poolUsed[i] = 0;
            found = 1;
            break;
        }
    sceKernelCpuResumeIntr(intr);
    return found;
}

static int spriteIndexInit(void)
{
    if (g_spriteState != 0) return g_spriteState > 0;
    g_spriteState = -1;

    FILE* f = fopen("romfs/sprites.bin", "rb");
    if (!f) return 0;

    unsigned char hdr[16];
    if (fread(hdr, 1, 16, f) != 16 || memcmp(hdr, "FPS1", 4) != 0) {
        fclose(f);
        return 0;
    }

    uint32_t count;
    memcpy(&count, hdr + 4, 4);
    if (count == 0 || count > 4096 || sizeof(SpriteEntry) != 128) {
        fclose(f);
        return 0;
    }

    SpriteEntry* entries = (SpriteEntry*)malloc(sizeof(SpriteEntry) * count);
    if (!entries || fseek(f, 16, SEEK_SET) != 0 ||
        fread(entries, sizeof(SpriteEntry), count, f) != count) {
        free(entries);
        fclose(f);
        return 0;
    }
	
	for (uint32_t i = 0; i < count; i++)
    entries[i].name[sizeof(entries[i].name) - 1] = '\0';

    g_spriteEntries = entries;
    g_spriteCount   = count;
    g_spriteFp      = f;
    g_spriteState   = 1;

    for (uint32_t i = 0; i < count; i++)
        if (entries[i].size > g_readCap) g_readCap = entries[i].size;
    g_readBuf = (unsigned char*)malloc(g_readCap);
    if (!g_readBuf) g_readCap = 0;
    return 1;
}

static const SpriteEntry* spriteFind(const char* name)
{
    if (!spriteIndexInit()) return NULL;
    for (uint32_t i = 0; i < g_spriteCount; ++i)
        if (strcmp(g_spriteEntries[i].name, name) == 0)
            return &g_spriteEntries[i];
    return NULL;
}

typedef struct PngMem {
    const unsigned char* data;
    size_t size;
    size_t pos;
} PngMem;

static void pngReadMem(png_structp png_ptr, png_bytep out, png_size_t len)
{
    PngMem* m = (PngMem*)png_get_io_ptr(png_ptr);

    if (m->pos > m->size || len > m->size - m->pos)
        png_error(png_ptr, "sprites.bin: odczyt poza koniec wpisu");

    memcpy(out, m->data + m->pos, len);
    m->pos += len;
}

static int getNextPower2(int width)
{
	int b = width;
	int n;
	for (n = 0; b != 0; n++) b >>= 1;
	b = 1 << n;
	if (b == 2 * width) b >>= 1;
	return b;
}

static Image *pngFail(png_structp *p, png_infop *i, FILE *fp, unsigned char *mem)
{
    png_destroy_read_struct(p, i, png_infopp_NULL);
    if (fp) fclose(fp);
    releaseBuf(mem);
    return NULL;
}

static void user_warning_fn(png_structp png_ptr, png_const_charp warning_msg)
{
    (void)png_ptr;
    (void)warning_msg;
    LOG("PNGWARN: %s\n", warning_msg);
}

static void user_error_fn(png_structp png_ptr, png_const_charp error_msg)
{
    (void)error_msg;
    LOG("PNGERROR: %s\n", error_msg);
    png_longjmp(png_ptr, 1);
}

static void pngAbortImage(Image *image, Color *out, size_t bytes)
{
    if (image && image->palette)
        free(image->palette);
    if (out) {
        if (image && image->vram) {
            int i;
            for (i = 0; i < 64; i++)
                if (vimage[i] == image) vimage[i] = 0;
            freeVRam(out, (int)bytes);
        } else if (!poolGive(out)) {
            free(out);
            ramAllocAdd(-(int)bytes);
        }
    }
    free(image);
}

static int getSwizzleHeight(int height)
{
    return (height + 7) & ~7;
}

static int getImageBytesPerPixel(int format)
{
    switch (format) {
        case GU_PSM_5650:
        case GU_PSM_5551:
        case GU_PSM_4444:
            return 2;

        case GU_PSM_8888:
            return 4;

        default:
            return 0;
    }
}

static size_t align16Size(size_t size)
{
    return (size + 15) & ~(size_t)15;
}

#define C5(v) (((v) * 31 + 127) / 255)
#define C6(v) (((v) * 63 + 127) / 255)
#define C4(v) (((v) * 15 + 127) / 255)

static unsigned short colorTo5650(Color c)
{
    unsigned int r = c & 0xff, g = (c >> 8) & 0xff, b = (c >> 16) & 0xff;
    return (unsigned short)(C5(r) | (C6(g) << 5) | (C5(b) << 11));
}
static unsigned short colorTo5551(Color c)
{
    unsigned int r = c & 0xff, g = (c >> 8) & 0xff, b = (c >> 16) & 0xff, a = c >> 24;
    return (unsigned short)(C5(r) | (C5(g) << 5) | (C5(b) << 10) | (a >= 128 ? 0x8000 : 0));
}
static unsigned short colorTo4444(Color c)
{
    unsigned int r = c & 0xff, g = (c >> 8) & 0xff, b = (c >> 16) & 0xff, a = c >> 24;
    return (unsigned short)(C4(r) | (C4(g) << 4) | (C4(b) << 8) | (C4(a) << 12));
}

#define PAL_HASH_SIZE 512

typedef struct {
    uint32_t color;
    int16_t  index;
} PalHashSlot;

static int palLookupOrAdd(PalHashSlot* tab, volatile unsigned int* pal,
                          volatile int* palCount, int palMax, unsigned int c)
{
    uint32_t h = (c * 2654435761u) >> 23;

    for (;;) {
        PalHashSlot* s = &tab[h];
        if (s->index < 0) {
            if (*palCount >= palMax)
                return -1;
            int idx = (*palCount)++;
            pal[idx] = c;
            s->color = c;
            s->index = (int16_t)idx;
            return idx;
        }
        if (s->color == c)
            return s->index;
        h = (h + 1) & (PAL_HASH_SIZE - 1);
    }
}

static size_t getImageDataBytes(const Image *image)
{
    int bufferHeight = getSwizzleHeight(image->imageHeight);

    if (image->format == GU_PSM_T4)
        return ((size_t)image->textureWidth / 2) * (size_t)bufferHeight;

    if (image->format == GU_PSM_T8)
        return (size_t)image->textureWidth * (size_t)bufferHeight;

    int bpp = getImageBytesPerPixel(image->format);

    if (bpp == 0)
        return 0;

    return (size_t)image->textureWidth * (size_t)bufferHeight * (size_t)bpp;
}

Image *newImage(int width, int height)
{
	if (width <= 0 || height <= 0 || width > 512 || height > 512)
		return NULL;

    Image *image = (Image *)calloc(1, sizeof(Image));

    if (!image)
        return NULL;

    snprintf( image->filename, sizeof(image->filename), "local%dx%d", width, height);

    image->format = GU_PSM_8888;
    image->imageWidth = width;
    image->imageHeight = height;

    image->textureWidth = 512;
    while (image->textureWidth > 8 && (image->textureWidth >> 1) >= width)
		image->textureWidth >>= 1;

    image->textureHeight = 512;
    while ((image->textureHeight >> 1) >= height)
        image->textureHeight >>= 1;

    image->isSwizzled = 0;
    image->vram = 0;
    image->palette = 0;

    int bufferHeight = getSwizzleHeight(image->imageHeight);

    size_t dataBytes = (size_t)image->textureWidth * (size_t)bufferHeight * sizeof(Color);

    image->data = (Color *)memalign(16, dataBytes);

    if (!image->data) {
        free(image);
        return NULL;
    }

    memset(image->data, 0, dataBytes);

    ramAllocAdd((int)dataBytes);

    genBump();
    return image;
}

static Image *loadPngImpl(const char *filename, int format, int pooled)
{
    volatile const int bpp = getImageBytesPerPixel(format);
    volatile const int isT4 = (format == GU_PSM_T4);
    volatile const int isT8 = (format == GU_PSM_T8);
    if (bpp == 0 && !isT4 && !isT8) {
        LOG("Unsupported PNG texture format: %d\n", format);
        return NULL;
    }

    const SpriteEntry* sent = spriteFind(filename);
    unsigned char* volatile memBuf = NULL;
    PngMem pm = { NULL, 0, 0 };
    FILE *fp = NULL;

    if (sent && g_spriteFp &&
        fseek(g_spriteFp, (long)sent->offset, SEEK_SET) == 0) {
        memBuf = (sent->size <= g_readCap) ? g_readBuf
                                          : (unsigned char*)malloc(sent->size);
        if (memBuf &&
            fread(memBuf, 1, sent->size, g_spriteFp) != sent->size) {
            releaseBuf((void*)memBuf);
            memBuf = NULL;
        }
    }

    if (!memBuf) {
        fp = fopen(filename, "rb");
        if (!fp) return NULL;
    }

    png_structp png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptr) { if (fp) fclose(fp); releaseBuf((void*)memBuf); return NULL; }
    png_set_error_fn(png_ptr, (png_voidp)NULL, user_error_fn, user_warning_fn);

    png_infop info_ptr = png_create_info_struct(png_ptr);
    if (!info_ptr) return pngFail(&png_ptr, NULL, fp, (unsigned char*)memBuf);

    Image *volatile image = NULL;
    Color *volatile out   = NULL;
    volatile size_t bytes = 0;

    volatile unsigned int pal[256];
    volatile int palCount = 1;
    pal[0] = 0;

    PalHashSlot palHash[PAL_HASH_SIZE];
    if (isT4 || isT8) {
        memset(palHash, 0xFF, sizeof(palHash));
        palHash[0].color = 0;
        palHash[0].index = 0;
    }

    unsigned int pngLine[512];

    if (setjmp(png_jmpbuf(png_ptr))) {
        LOG("PNG read failed: %s\n", filename);
        pngAbortImage((Image *)image, (Color *)out, bytes);
        return pngFail(&png_ptr, &info_ptr, fp, (unsigned char*)memBuf);
    }

    if (memBuf) {
        pm.data = memBuf;
        pm.size = sent->size;
        pm.pos  = 0;
        png_set_read_fn(png_ptr, &pm, pngReadMem);
    } else {
        png_init_io(png_ptr, fp);
    }
    png_read_info(png_ptr, info_ptr);

    png_uint_32 width, height;
    int bit_depth, color_type, interlace_type;
    png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth,
                 &color_type, &interlace_type, int_p_NULL, int_p_NULL);

    if (width > 512 || height > 512) {
        LOG("PNG too big: %s\n", filename);
        return pngFail(&png_ptr, &info_ptr, fp, (unsigned char*)memBuf);
    }
    if (interlace_type != PNG_INTERLACE_NONE) {
        LOG("Interlaced PNG not supported: %s\n", filename);
        return pngFail(&png_ptr, &info_ptr, fp, (unsigned char*)memBuf);
    }

    png_set_strip_16(png_ptr);
    png_set_packing(png_ptr);
    if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png_ptr);
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptr);
    if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png_ptr);
    if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptr);
    png_set_filler(png_ptr, 0xff, PNG_FILLER_AFTER);
    png_read_update_info(png_ptr, info_ptr);

    image = (Image *)calloc(1, sizeof(Image));
    if (!image) return pngFail(&png_ptr, &info_ptr, fp, (unsigned char*)memBuf);

    image->format        = format;
    image->imageWidth    = (int)width;
    image->imageHeight   = (int)height;
    image->textureWidth  = getNextPower2((int)width);
    if (image->textureWidth < 8) image->textureWidth = 8;
    if (isT4 && image->textureWidth < 32) image->textureWidth = 32;
    if (isT8 && image->textureWidth < 16) image->textureWidth = 16;
    image->textureHeight = getNextPower2((int)height);
    snprintf(image->filename, sizeof(image->filename), "%s", filename);

    int bufferHeight = getSwizzleHeight(image->imageHeight);
    if (isT4)
        bytes = align16Size(((size_t)image->textureWidth / 2) * (size_t)bufferHeight);
    else if (isT8)
        bytes = align16Size((size_t)image->textureWidth * (size_t)bufferHeight);
    else
        bytes = align16Size((size_t)image->textureWidth * bufferHeight * bpp);

    if (pooled == 2)
        out = (Color *)blockTake(bytes);
    else if (pooled)
        out = (Color *)poolTake(bytes);

    if (!out && vramAllowed()) {
        out = (Color *)allocVRam((int)bytes);
        if (out) {
            int slot = -1, i;
            for (i = 0; i < 64; i++) if (vimage[i] == 0) { slot = i; break; }
            if (slot < 0) {
                freeVRam(out, (int)bytes);
                out = NULL;
            } else {
                vimage[slot] = image;
                image->vram = 1;
            }
        }
    }
    if (!out) {
        out = (Color *)memalign(16, bytes);
        if (!out) {
            free(image);
            image = NULL;
            return pngFail(&png_ptr, &info_ptr, fp, (unsigned char*)memBuf);
        }
        ramAllocAdd((int)bytes);
    }
    memset(out, 0, bytes);

    const unsigned int rowBlocks = (unsigned int)((size_t)image->textureWidth * bpp / 16);
    int x, y;

    for (y = 0; y < (int)height; y++) {
        png_read_row(png_ptr, (png_bytep)pngLine, png_bytep_NULL);

        if (isT4 || isT8) {
            const int blockPixW = isT4 ? 32 : 16;
            const int palMax = isT4 ? 16 : 256;
            const int blocksPerRow = image->textureWidth / blockPixW;
            unsigned char *outb = (unsigned char *)out;
            for (x = 0; x < (int)width; x++) {
                unsigned int c = pngLine[x];
                int idx = palLookupOrAdd(palHash, pal, &palCount, palMax, c);
                if (idx < 0)
                    png_error(png_ptr, "palette: too many colors");
                size_t off = ((size_t)((y >> 3) * blocksPerRow + (x / blockPixW))) * 128
                           + (size_t)(y & 7) * 16 + (size_t)((x % blockPixW) >> (isT4 ? 1 : 0));
                if (isT4) {
                    if (x & 1) outb[off] |= (unsigned char)(idx << 4);
                    else       outb[off] |= (unsigned char)idx;
                } else {
                    outb[off] = (unsigned char)idx;
                }
            }
        } else if (bpp == 4) {
            unsigned int *dst = (unsigned int *)out
                              + (size_t)(y >> 3) * rowBlocks * 32 + (y & 7) * 4;
            for (x = 0; x < (int)width; x++)
                dst[(x >> 2) * 32 + (x & 3)] = pngLine[x];
        } else {
            unsigned short *dst = (unsigned short *)out
                                + (size_t)(y >> 3) * rowBlocks * 64 + (y & 7) * 8;
            if (format == GU_PSM_5650) {
                for (x = 0; x < (int)width; x++) dst[(x >> 3) * 64 + (x & 7)] = colorTo5650(pngLine[x]);
            } else if (format == GU_PSM_5551) {
                for (x = 0; x < (int)width; x++) dst[(x >> 3) * 64 + (x & 7)] = colorTo5551(pngLine[x]);
            } else {
                for (x = 0; x < (int)width; x++) dst[(x >> 3) * 64 + (x & 7)] = colorTo4444(pngLine[x]);
            }
        }
    }

    if (isT4 || isT8) {
        const int palMax = isT4 ? 16 : 256;
        image->palette = (Color *)memalign(16, palMax * sizeof(Color));
        if (!image->palette)
            png_error(png_ptr, "palette: alloc failed");
        memset(image->palette, 0, palMax * sizeof(Color));
        memcpy(image->palette, (const void *)pal, (size_t)(int)palCount * sizeof(unsigned int));
    }

#ifdef _PSP
    sceKernelDcacheWritebackRange(out, bytes);
    if ((isT4 || isT8) && image->palette)
        sceKernelDcacheWritebackRange(image->palette, (isT4 ? 16 : 256) * sizeof(Color));
#endif

    image->data = out;
    image->isSwizzled = 1;
    genBump();

    Image *result = image;
    png_destroy_read_struct(&png_ptr, &info_ptr, png_infopp_NULL);
    if (fp) fclose(fp);
    releaseBuf((void*)memBuf);
    return result;
}

static Image *loadPngLocked(const char *filename, int format, int pooled)
{
    if (g_loadLock >= 0) sceKernelWaitSema(g_loadLock, 1, 0);
    Image *img = loadPngImpl(filename, format, pooled);
    if (g_loadLock >= 0) sceKernelSignalSema(g_loadLock, 1);
    return img;
}

Image *loadPngFormat(const char *filename, int format)
{
    return loadPngLocked(filename, format, 0);
}

Image *loadPng5650Block(const char *filename)
{
    return loadPngLocked(filename, GU_PSM_5650, 2);
}

Image *loadPngT8Block(const char *filename)
{
    return loadPngLocked(filename, GU_PSM_T8, 2);
}

Image *loadPng5650Cam(const char *filename)
{
    return loadPngLocked(filename, GU_PSM_5650, 1);
}

void imageInit(int useCamPool)
{
    int i;
    g_loadLock = sceKernelCreateSema("png_lock", 0, 1, 1, NULL);
    spriteIndexInit();
    if (!useCamPool) return;

    g_block = (unsigned char*)memalign(16, (size_t)BLOCK_COUNT * BLOCK_UNIT);
    if (g_block) ramAllocAdd(BLOCK_COUNT * BLOCK_UNIT);

    for (i = 0; i < CAM_POOL; i++) {
        size_t bytes = (i < CAM_BIG_COUNT) ? CAM_BIG_BYTES : CAM_SMALL_BYTES;
        g_pool[i] = memalign(16, bytes);
        if (!g_pool[i]) continue;
        g_poolSize[i] = bytes;
        ramAllocAdd((int)bytes);
    }
}

Image *loadPng(const char *filename)
{
    return loadPngFormat( filename, GU_PSM_8888);
}

Image *loadPng5650(const char *filename)
{
    return loadPngFormat( filename, GU_PSM_5650);
}

Image *loadPng5551(const char *filename)
{
    return loadPngFormat( filename, GU_PSM_5551);
}

Image *loadPng4444(const char *filename)
{
    return loadPngFormat( filename, GU_PSM_4444);
}

Image *loadPngT4(const char *filename)
{
    return loadPngFormat( filename, GU_PSM_T4);
}

Image *loadPngT8(const char *filename)
{
    return loadPngFormat( filename, GU_PSM_T8);
}


Image *vimage[64];

void freeImage(Image *image)
{
    if (!image) return;

    if (sceKernelGetThreadId() == vramOwner) guFinishPendingDraws();

    if (image->palette) {
        free(image->palette);
        image->palette = NULL;
    }

    if (image->data) {
        size_t bytes = align16Size(getImageDataBytes(image));
        if (image->vram) {
            int i;
            for (i = 0; i < 64; i++)
                if (vimage[i] == image) vimage[i] = 0;
            freeVRam(image->data, (int)bytes);
			
			if (sceKernelGetThreadId() != vramOwner)
                LOG("WARN: freeImage(vram) z obcego watku: %s\n", image->filename);
        } else if (!poolGive(image->data)) {
            free(image->data);
            ramAllocAdd(-(int)bytes);
        }
    }
    genBump();
    free(image);
}


void saveImagePng(const char* filename, Color* data, int width, int height, int lineSize, int saveAlpha)
{
	FILE *fp = fopen(filename, "wb");
	if (!fp) return;

	png_structp png_ptr = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	png_infop info_ptr = png_ptr ? png_create_info_struct(png_ptr) : NULL;
	unsigned char *line = (unsigned char *)malloc(width * (saveAlpha ? 4 : 3));

	if (info_ptr && line) {
		if (!setjmp(png_jmpbuf(png_ptr))) {
			png_init_io(png_ptr, fp);
			png_set_IHDR(png_ptr, info_ptr, width, height, 8,
				saveAlpha ? PNG_COLOR_TYPE_RGBA : PNG_COLOR_TYPE_RGB,
				PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
			png_write_info(png_ptr, info_ptr);
			for (int y = 0; y < height; y++) {
				for (int i = 0, x = 0; x < width; x++) {
					Color color = data[x + y * lineSize];
					line[i++] = color & 0xff;
					line[i++] = (color >> 8) & 0xff;
					line[i++] = (color >> 16) & 0xff;
					if (saveAlpha) line[i++] = (color >> 24) & 0xff;
				}
				png_write_row(png_ptr, line);
			}
			png_write_end(png_ptr, info_ptr);
		}
	}

	free(line);
	if (png_ptr) png_destroy_write_struct(&png_ptr, &info_ptr);
	fclose(fp);
}

int swizzleToVRam=0;
unsigned int imageGen=0;
int availableVRam=0x200000-0x89000;
int biggestVRam=0;
struct VRamBlock {
	struct VRamBlock *next,*prev;
	unsigned char *addr;
	int length;
} *vramBlock=0;

void reportVRam()
{
	struct VRamBlock *b;

    int i = 0;

    for (b = vramBlock; b != 0; b = b->next) {
        i++;
    }

    LOG("There is %d VRAM available in %d blocks (biggest is %d)\n", availableVRam, i, biggestVRam);

    size_t used = 0;
    int count = 0;

    for (i = 0; i < 64; i++) {
        if (vimage[i]) {
            size_t bytes = getImageDataBytes( vimage[i]);

            bytes = align16Size(bytes);

            used += bytes;
            count++;

            LOG("vimage: %s\n", vimage[i]->filename);
        }
    }

    LOG("^^^ %d vimages use %u bytes of vram\n", count, (unsigned int)used);
}

void resetVRam()
{
	vramOwner = sceKernelGetThreadId();
    unsigned char *nextVRam = (unsigned char *)0x04000000 + 0x89000;
    availableVRam = 0x200000 - 0x89000;

    while (vramBlock) {
        struct VRamBlock *next = vramBlock->next;
        free(vramBlock);
        vramBlock = next;
    }
    vramBlock = (struct VRamBlock *)malloc(sizeof(struct VRamBlock));
    if (!vramBlock) {
        availableVRam = biggestVRam = 0;
        return;
    }
    vramBlock->next = 0;
    vramBlock->prev = 0;
    vramBlock->addr = nextVRam;
    vramBlock->length = availableVRam;
    biggestVRam = availableVRam;

    #ifdef FNAF_DEBUG
        LOG("reset: ");
        reportVRam();
    #endif
}

void *allocVRam(int length)
{
	struct VRamBlock *b;
	struct VRamBlock *biggest=NULL,*closest=NULL,*alloc=NULL;
	if(biggestVRam<length) return 0;
	for(b=vramBlock;b!=NULL;b=b->next) {
		if(biggest==0 || biggest->length<b->length) biggest=b;
		if(b->length>=length) {
			if(closest==0 || closest->length>b->length) closest=b;
		}
	}
	if(closest) {
		alloc=closest;
	} else if(biggest && biggest->length>=length) {
		alloc=biggest;
	}
	if(alloc) {
		unsigned char *out=(unsigned char*)alloc->addr;
		if(length==alloc->length) {
			if(alloc->prev) alloc->prev->next=alloc->next;
			if(alloc->next) alloc->next->prev=alloc->prev;
			if(alloc->prev==0) vramBlock=alloc->next;
			free(alloc);
		} else {
			alloc->length-=length;
			alloc->addr+=length;
		}
		biggestVRam=0;
		availableVRam=0;
		for(b=vramBlock;b!=NULL;b=b->next) {
			if(b->length>biggestVRam) biggestVRam=b->length;
			availableVRam+=b->length;
		}
		#ifdef FNAF_DEBUG
			LOG("alloc: ");
			reportVRam();
		#endif
		return out;
	}
	#ifdef FNAF_DEBUG
		LOG("ASSERT COULDN'T ALLOC: ");
		reportVRam();
	#endif
	return 0;
}

void freeVRam(void *address,int length)
{
	struct VRamBlock *b,*curr=0;

	for(b=vramBlock;b!=0;b=b->next) {
		if(b->addr+b->length==address) {
			b->length+=length;
			curr=b;
			break;
		}
	}
	if(!curr) {
		curr=(struct VRamBlock *)malloc(sizeof(struct VRamBlock));
		if (!curr) return;
		curr->next=0;
		curr->prev=0;
		curr->addr=(unsigned char *)address;
		curr->length=length;
		for(b=vramBlock;b!=0;b=b->next) {
			if((int)b->addr>(int)address) {
				curr->prev=b->prev;
				curr->next=b;
				b->prev=curr;
				if(curr->prev) {
					curr->prev->next=curr;
				} else {
					vramBlock=curr;
				}
				break;
			}
		}
		if(vramBlock==0) vramBlock=curr;
		else if(curr->next==0 && curr->prev==0 && vramBlock!=curr) {
			struct VRamBlock *tail=vramBlock;
			while(tail->next) tail=tail->next;
			tail->next=curr;
			curr->prev=tail;
		}
	}
	if(curr->next && curr->next->addr==curr->addr+curr->length) {
		b=curr->next;
		curr->length+=b->length;
		curr->next=b->next;
		if(curr->next) curr->next->prev=curr;
		free(b);
	}
	biggestVRam=0;
	availableVRam=0;
	for(b=vramBlock;b!=NULL;b=b->next) {
		if(b->length>biggestVRam) biggestVRam=b->length;
		availableVRam+=b->length;
	}
	#ifdef FNAF_DEBUG
		LOG("post-free vram: ");
		reportVRam();
	#endif
}

void swizzleFast(Image *source)
{
    if (source == 0) {
        return;
    }

    if (source->isSwizzled) {
        return;
    }

	if (source->format != GU_PSM_8888) {
        return;
    }

    int oldVram = source->vram;
    int bufferHeight = getSwizzleHeight(source->imageHeight);
    size_t dataBytes = (size_t)source->textureWidth * (size_t)bufferHeight * sizeof(Color);
    int oldDataBytes = source->textureWidth * bufferHeight * sizeof(Color);

    Color *out = NULL;

    if (vramAllowed()) {
        out = (Color *)allocVRam((int)dataBytes);

        if (out) {
            source->vram = 1;

            if (!oldVram) {
				int i;
				for (i = 0; i < 64; i++) {
					if (vimage[i] == 0) {
						vimage[i] = source;
						break;
					}
				}
			}
        }
    }

    if (!out) {
        out = (Color *)memalign( 16, dataBytes);

        if (!out) {
            LOG("^^^couldn't do it!\n");

            return;
        }

        source->vram = 0;
        ramAllocAdd((int)dataBytes);
    }

    memset( out, 0, dataBytes);

    unsigned int widthBlocks = (unsigned int)source->textureWidth / 4;
    unsigned int blockx;
    unsigned int blocky;
    unsigned int *dst = (unsigned int *)out;

    for (blocky = 0; blocky < (unsigned int)(bufferHeight / 8); ++blocky) {
        for (blockx = 0; blockx < widthBlocks; ++blockx) {
            unsigned int row;

            for (row = 0; row < 8; ++row) {
                unsigned int y = blocky * 8 + row;

                unsigned int *dstRow = dst + blocky * widthBlocks * 32 + blockx * 32 + row * 4;

                if (y >= (unsigned int)source->imageHeight) {
                    continue;
                }

                const unsigned int *srcRow = (const unsigned int *)source->data + y * source->textureWidth + blockx * 4;

                unsigned int pixel;

                for (pixel = 0; pixel < 4; ++pixel) {
                    unsigned int x = blockx * 4 + pixel;

                    if (x < (unsigned int)source->imageWidth) {
                        dstRow[pixel] = srcRow[pixel];
                    }
                }
            }
        }
    }

    if (oldVram) {
		freeVRam(source->data, oldDataBytes);
		if (!source->vram) {
			for (int i = 0; i < 64; i++)
				if (vimage[i] == source) vimage[i] = 0;
		}
	} else {
		free(source->data);
		ramAllocAdd(-oldDataBytes);
	}

    source->data = (Color *)out;

    source->isSwizzled = 1;

#ifdef _PSP
    sceKernelDcacheWritebackRange(source->data, dataBytes);
#endif
}


typedef struct
{
  unsigned char id_length;
  unsigned char colormap_type;
  unsigned char image_type;

  short	cm_first_entry;
  short	cm_length;
  unsigned char cm_size;

  short	x_origin;
  short	y_origin;
  short	width;
  short	height;

  unsigned char pixel_depth;
  unsigned char image_descriptor;

} tga_header_t;

void saveImageTarga(const char* filename, Color* data, int width, int height, int lineSize, int saveAlpha)
{
	(void)saveAlpha;
	FILE* fp;
	int x, y;
	tga_header_t head;

	if ((fp = fopen(filename, "wb")) == NULL) return;

	head.id_length=0;
	fwrite(&head.id_length,1,1,fp);
	head.colormap_type=0;
	fwrite(&head.colormap_type,1,1,fp);
	head.image_type=2;
	fwrite(&head.image_type,1,1,fp);
	head.cm_first_entry=0;
	fwrite(&head.cm_first_entry,2,1,fp);
	head.cm_length=0;
	fwrite(&head.cm_length,2,1,fp);
	head.cm_size=0;
	fwrite(&head.cm_size,1,1,fp);
	head.x_origin=0;
	fwrite(&head.x_origin,2,1,fp);
	head.y_origin=0;
	fwrite(&head.y_origin,2,1,fp);
	head.width=width;
	fwrite(&head.width,2,1,fp);
	head.height=height;
	fwrite(&head.height,2,1,fp);
	head.pixel_depth=24;
	fwrite(&head.pixel_depth,1,1,fp);
	head.image_descriptor=0x00;
	fwrite(&head.image_descriptor,1,1,fp);

	for(y=height-1;y>=0;y--) {
		for(x=0;x<width;x++) {
			fwrite((char *)(data+y*lineSize+x)+2,1,1,fp);
			fwrite((char *)(data+y*lineSize+x)+1,1,1,fp);
			fwrite((char *)(data+y*lineSize+x)+0,1,1,fp);
		}
	}

	fclose(fp);
}

#if 0
struct FastFont {
	Image *texture;
	int height;
	struct Glyph {
		int active;
		int x,y,w,h;
		int kern_left,kern_right,kern_bottom;
	} glyph[256];
} fastFont[6];

int loadFastFont(struct FastFont *font,const char *filename)
{
	font->height=1;
	printf("Loading font '%s'\n",filename);
	if(font->texture) return 1;
	FILE *file=fopen(filename,"r");
	if(!file) {
		font->texture=0;
		return 0;
	}
	font->texture=0;
	char line[256];
	line[255]=0;
	while( fgets(line,255,file) ) {
		if(strncmp(line,"Char=",5)==0) {
			int ch=0;
			int x=0,y=0,w=0,h=0,kern_left=0,kern_right=0,kern_bottom=0;
			char c=0;
			int res=sscanf(line,"Char=\"%c\"; %d,%d,%d,%d; %d,%d,%d;",&c,&x,&y,&w,&h,&kern_left,&kern_right,&kern_bottom);
			ch=c;
			if(res<5) {
				res=sscanf(line,"Char=%x; %d,%d,%d,%d; %d,%d,%d;",&ch,&x,&y,&w,&h,&kern_left,&kern_right,&kern_bottom);
			}
			if(res>=5) {
				font->glyph[(unsigned int)ch].active=1;
				font->glyph[(unsigned int)ch].x=x;
				font->glyph[(unsigned int)ch].y=y;
				font->glyph[(unsigned int)ch].w=w;
				font->glyph[(unsigned int)ch].h=h;
				font->glyph[(unsigned int)ch].kern_left=kern_left;
				font->glyph[(unsigned int)ch].kern_right=kern_right;
				font->glyph[(unsigned int)ch].kern_bottom=kern_bottom;
			}
		} else if(strncmp(line,"Height=",7)==0) {
			font->height=1;
			sscanf(line,"Height=%d",&font->height);
		} else if(strncmp(line,"Bitmap=",7)==0) {
			char imagePath[256];
			if(strstr(line,"\n")) strstr(line,"\n")[0]=0;
			if(strstr(line,"\r")) strstr(line,"\r")[0]=0;
			strcpy(imagePath,line+7);
			font->texture=loadPng(imagePath);
			if(!font->texture) {
				strcpy(imagePath,"USRDIR/");
				strcat(imagePath,line+7);
				font->texture=loadPng(imagePath);
			}
#ifdef _PSP
			swizzleFast(font->texture);
#endif
			if(font->texture) printf("Loaded %s\n",imagePath);
			else printf("Could not find '%s'\n",imagePath);
		}
	}
	if(!font->texture) return 0;
	printf("Success for font '%s'\n",filename);
	return 1;
}

void initFastFont()
{
	int oldVRam=swizzleToVRam;
	swizzleToVRam=0;
	loadFastFont(&fastFont[FONT_HEADLINE],"data/Headline32bluered.fnt");
	loadFastFont(&fastFont[FONT_BODY],"data/Body20blue.fnt");
	loadFastFont(&fastFont[FONT_BODYHIGHLIGHT],"data/Body20brown.fnt");
	loadFastFont(&fastFont[FONT_MESSAGE],"data/Body14blue.fnt");
	loadFastFont(&fastFont[FONT_SMALL],"data/Small10red.fnt");
	loadFastFont(&fastFont[FONT_SMALLHIGHLIGHT],"data/Small10black.fnt");
	swizzleToVRam=oldVRam;
}

void extentMessage(int *w,int *h, enum FontId fontId, const char *message)
{
	struct FastFont *font=&fastFont[fontId];
	unsigned int i;
	if(!font->texture) return;
	*w=0;
	for(i=0;i<strlen(message);i++) {
		int ch=(unsigned char)message[i];
		if(font->glyph[ch].active) {
			*w+=font->glyph[ch].w+font->glyph[ch].kern_right+1;
		} else {
			printf("Missing font char: '%c'\n",(char)ch);
			*w+=font->height;
		}
	}
	*h=fastFont[fontId].height;
}

void drawMessage(int x,int y, enum FontId fontId, const char *message)
{
	struct FastFont *font=&fastFont[fontId];
	unsigned int i;
	if(!font->texture) return;
	for(i=0;i<strlen(message);i++) {
		int ch=(unsigned char)message[i];
		if(font->glyph[ch].active) {
			drawSprite(font->glyph[ch].x,
				font->glyph[ch].y,font->glyph[ch].w,
				font->glyph[ch].h,font->texture,
				x-font->glyph[ch].kern_left,
				y+font->glyph[ch].kern_bottom);
			x+=font->glyph[ch].w+font->glyph[ch].kern_right+1;
		} else {
			printf("Missing font char: '%c'\n",(char)ch);
			x+=font->height;
		}
	}
}

void drawMessageAlpha(int x,int y, enum FontId fontId, const char *message,int alpha)
{
	struct FastFont *font=&fastFont[fontId];
	unsigned int i;
	if(!font->texture) return;
	for(i=0;i<strlen(message);i++) {
		int ch=(unsigned char)message[i];
		if(font->glyph[ch].active) {
			drawSpriteAlpha(font->glyph[ch].x,
				font->glyph[ch].y,font->glyph[ch].w,
				font->glyph[ch].h,font->texture,
				x+font->glyph[ch].kern_left,
				y+font->glyph[ch].kern_bottom,alpha);
			x+=font->glyph[ch].w+font->glyph[ch].kern_right+1;
		} else {
			printf("Missing font char: '%c'\n",(char)ch);
			x+=font->height;
		}
	}
}

void drawMessageFormat(int x,int y,enum FontId fontId, const char *message)
{
	char *s=strdup(message);
	char *freeable=s;
	int i;
	int max=strlen(s);
	char *msg=s;
	int line=0;

	for(i=0;i<max;i++) {
		if(s[i]=='\n') {
			s[i]=0;
			drawMessage(x,y+line*fastFont[fontId].height,fontId,msg);
			line++;
			msg=&s[i+1];
		}
	}
	if(msg[0]!=0) {
		drawMessage(x,y+line*fastFont[fontId].height,fontId,msg);
	}

	free(freeable);
}

struct ImageCache {
	char fname[256];
	Image *image;
} cell[32];

int cellNext=0;

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272

Image *loadCell(const char *fname)
{
	Image *image=0;
	int i;

	for(i=0;i<cellNext;i++) {
		if(strcmp(cell[i].fname,fname)==0) {
			image=cell[i].image;
			return image;
		}
	}

	if(!image) {
		image=loadPng(fname);
		if(!image) {
			char buf[256];
			strcpy(buf,"USRDIR/");
			strcat(buf,fname);
			image=loadPng(buf);
		}
		if(image) {
			strcpy(cell[cellNext].fname,fname);
			cell[cellNext++].image=image;
		}
	}
	if(!image) printf("Could not load cell '%s'\n",fname);
	if(!image) return 0;
	return image;
}

void drawCell(int x,int y,const char *fname)
{
	Image *image=loadCell(fname);
	if(!image) return;
	printf("Drawing cell '%s', loaded successfully\n",fname);
	if(x+image->imageWidth<0 || y+image->imageHeight<0 || x>SCREEN_WIDTH || y>SCREEN_HEIGHT) return;

	drawSprite(0,0,image->imageWidth,image->imageHeight,image,x,y);
}

void freeCells()
{
	int i;
	for(i=0;i<cellNext;i++) {
		freeImage(cell[i].image);
		cell[i].image=0;
		cell[i].fname[0]=0;
	}
	cellNext=0;
}
#endif