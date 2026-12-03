#include "oslib.h"
#include "sfont.h"
#include <png.h>


static int _getOffset(OSL_SFONT *sfont, unsigned char ch)
{
	int offset;

	if (ch <= 32 || (ch >= 127 && ch <= 159))
		return -1;

	if (ch >= 160)
		offset = ch - 160 + 126 - 33;
	else
		offset = ch - 33;

	return (offset >= sfont->lettersCount) ? -1 : offset;
}

static u16 _getNextPower2(u16 width)
{
	u16 power = 1;

	while (power < width)
	{
		power *= 2;
	}

	return (power < 16) ? 16 : power;
}

static void user_warning_fn(png_structp png_ptr, png_const_charp warning_msg) {
}

typedef struct
{
	u32 *rawdata;
	u16 sizeX;
	u16 sizeY;
	u16 textureSizeX;
	u16 textureSizeY;
} PNG_DATA;

static PNG_DATA* _loadFromPNG(const char *filename) {
	PNG_DATA * volatile pngData = (PNG_DATA*)malloc(sizeof(PNG_DATA));
	if (!pngData)
		return NULL;

	png_structp png_ptr = NULL;
	png_infop info_ptr = NULL;
	FILE *fp = NULL;
	VIRTUAL_FILE *f = NULL;
	u8 **rows = NULL;
	unsigned int sig_read = 0;
	int bit_depth, color_type, interlace_type;
	png_uint_32 pw, ph;
	int passes;

	f = VirtualFileOpen((void*)filename, 0, VF_AUTO, VF_O_READ);
	if (!f) {
		free(pngData);
		return NULL;
	}

	int input_size = 0;
	const unsigned char *input = (const unsigned char*)oslReadEntireFileToMemory(f, &input_size);
	const unsigned char *input_free = input;
	VirtualFileClose(f);

	fp = fmemopen((void *)input, input_size, "rb");
	if (!fp) {
		free((void*)input_free);
		free(pngData);
		return NULL;
	}

	png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, user_warning_fn);
	if (!png_ptr) {
		fclose(fp);
		free((void*)input_free);
		free(pngData);
		return NULL;
	}

	info_ptr = png_create_info_struct(png_ptr);
	if (!info_ptr) {
		png_destroy_read_struct(&png_ptr, NULL, NULL);
		fclose(fp);
		free((void*)input_free);
		free(pngData);
		return NULL;
	}

	if (setjmp(png_jmpbuf(png_ptr))) {
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		fclose(fp);
		free((void*)input_free);
		free(pngData);
		return NULL;
	}

	png_init_io(png_ptr, fp);
	png_set_sig_bytes(png_ptr, sig_read);
	png_read_info(png_ptr, info_ptr);
	png_get_IHDR(png_ptr, info_ptr, &pw, &ph, &bit_depth, &color_type, &interlace_type, NULL, NULL);

	pngData->sizeX = (u16)pw;
	pngData->sizeY = (u16)ph;
	pngData->textureSizeX = _getNextPower2(pngData->sizeX);
	pngData->textureSizeY = _getNextPower2(pngData->sizeY);

	png_set_strip_16(png_ptr);
	png_set_packing(png_ptr);

	if (color_type == PNG_COLOR_TYPE_PALETTE)
		png_set_palette_to_rgb(png_ptr);

	if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
		png_set_expand_gray_1_2_4_to_8(png_ptr);

	if (png_get_valid(png_ptr, info_ptr, PNG_INFO_tRNS))
		png_set_tRNS_to_alpha(png_ptr);

	if (interlace_type == PNG_INTERLACE_ADAM7) {
		passes = png_set_interlace_handling(png_ptr);
		png_read_update_info(png_ptr, info_ptr);
	} else {
		passes = 1;
	}

	pngData->rawdata = (u32*)memalign(16, pngData->textureSizeX * pngData->textureSizeY * sizeof(u32));
	if (!pngData->rawdata) {
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		fclose(fp);
		free((void*)input_free);
		free(pngData);
		return NULL;
	}

	rows = (u8**)malloc(pngData->sizeY * sizeof(u8*));
	if (!rows) {
		png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
		fclose(fp);
		free((void*)input_free);
		free(pngData->rawdata);
		free(pngData);
		return NULL;
	}

	for (int y = 0; y < pngData->sizeY; ++y) {
		rows[y] = (u8*)(pngData->rawdata + y * pngData->textureSizeX);
	}

	for (int pass = 0; pass < passes; ++pass) {
		png_read_rows(png_ptr, rows, NULL, pngData->sizeY);
	}

	free(rows);
	png_read_end(png_ptr, info_ptr);
	png_destroy_read_struct(&png_ptr, &info_ptr, NULL);
	fclose(fp);
	free((void*)input_free);

	return pngData;
}

static u32 _getPixel(PNG_DATA *pngData, u16 x, u16 y)
{
	if (!pngData || x >= pngData->textureSizeX || y >= pngData->textureSizeY)
		return 0;

	return pngData->rawdata[y * pngData->textureSizeX + x];
}

static void _deletePngImage(PNG_DATA *pngData)
{
	if (!pngData)
		return;

	if (pngData->rawdata) {
		free(pngData->rawdata);
		pngData->rawdata = NULL;
	}

	free(pngData);
}

OSL_SFONT *oslLoadSFontFile(char *filename, int pixelFormat) {
	OSL_SFONT *sfont = (OSL_SFONT*)malloc(sizeof(OSL_SFONT));
	if (!sfont) {
		oslHandleLoadNoFailError(filename);
		return NULL;
	}

	PNG_DATA *img = _loadFromPNG(filename);
	if (!img) {
		free(sfont);
		oslHandleLoadNoFailError(filename);
		return NULL;
	}

	unsigned int refcolor = _getPixel(img, 0, 0) & 0x00FFFFFFU;
	int letterCount = 0;
	int x = 0;

	sfont->lettersCount = 0;

	while (x < img->sizeX) {
		int color = _getPixel(img, x, 0);

		if ((color & 0x00FFFFFFU) != refcolor) {
			int pos = x;

			while (x < img->sizeX && ((_getPixel(img, x, 0) & 0x00FFFFFFU) != refcolor)) {
				++x;
			}

			OSL_SFLETTER *lt = (OSL_SFLETTER*)malloc(sizeof(OSL_SFLETTER));
			if (!lt) {
				_deletePngImage(img);
				oslDeleteSFont(sfont);
				oslHandleLoadNoFailError(filename);
				return NULL;
			}

			lt->width = x - pos;
			lt->letter = oslCreateImage(lt->width, img->sizeY - 1, OSL_IN_RAM, pixelFormat);
			if (!lt->letter) {
				free(lt);
				_deletePngImage(img);
				oslDeleteSFont(sfont);
				oslHandleLoadNoFailError(filename);
				return NULL;
			}

			oslClearImage(lt->letter, RGBA(0, 0, 0, 0));
			oslLockImage(lt->letter);

			for (unsigned int dx = pos; dx < pos + lt->width; ++dx) {
				for (int dy = 1; dy < img->sizeY; ++dy) {
					int pixel = _getPixel(img, dx, dy);
					pixel = oslConvertColorEx(lt->letter->palette, lt->letter->pixelFormat, OSL_PF_8888, pixel);
					oslSetImagePixel(lt->letter, dx - pos, dy - 1, pixel);
				}
			}

			oslUnlockImage(lt->letter);
			oslSwizzleImage(lt->letter);

			sfont->letters[letterCount++] = lt;
		} else {
			++x;
		}
	}

	sfont->height = img->sizeY - 1;
	sfont->lettersCount = letterCount;

	_deletePngImage(img);

	return sfont;
}

void oslDeleteSFont(OSL_SFONT *sfont) {
	if (!sfont) return;

	for (int i = 0; i < sfont->lettersCount; ++i) {
		if (sfont->letters[i]) {
			oslDeleteImage(sfont->letters[i]->letter);
			free(sfont->letters[i]);
		}
	}

	free(sfont);
	sfont = NULL;
}

int oslGetSFontTextWidth(OSL_SFONT *sfont, char *text) {
	if (!sfont || !text) return 0;

	int width = 0;

	for (int k = 0; text[k] != '\0'; ++k) {
		int offset = _getOffset(sfont, (unsigned char)text[k]);
		if (offset < 0)
			width += sfont->letters[0]->width;
		else
			width += sfont->letters[offset]->width;
	}

	return width;
}

int oslSFontDrawText(OSL_SFONT *sfont, int x, int y, char *text) {
	if (!sfont || !text) return x;

	int currentX = x;

	for (int k = 0; text[k] != '\0'; ++k) {
		int offset = _getOffset(sfont, (unsigned char)text[k]);
		if (offset < 0)
			currentX += sfont->letters[0]->width;
		else {
			oslDrawImageXY(sfont->letters[offset]->letter, currentX, y);
			currentX += sfont->letters[offset]->width;
		}
	}

	return currentX;
}
