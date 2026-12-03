#include "oslib.h"
#include "gif_lib.h"

u32 *osl_gifTempPalette;
const short InterlacedOffset[] = { 0, 4, 2, 1 };
const short InterlacedJumps[] = { 8, 8, 4, 2 };
GifPixelType *osl_gifLineBuf = NULL;
static int osl_gifLineBufSize = 0;

static int oslGifEnsureLineBuf(int width)
{
	if (width <= 0)
		return 0;

	if (width > osl_gifLineBufSize) {
		GifPixelType *buf = (GifPixelType*)realloc(osl_gifLineBuf, width * sizeof(GifPixelType));
		if (!buf)
			return 0;
		osl_gifLineBuf = buf;
		osl_gifLineBufSize = width;
	}

	return 1;
}

static void oslGifFreeLineBuf(void)
{
	free(osl_gifLineBuf);
	osl_gifLineBuf = NULL;
	osl_gifLineBufSize = 0;
}

static int fnGifReadFunc(GifFileType* GifFile, GifByteType* buf, int count)
{
	VirtualFileRead(buf, 1, count, (VIRTUAL_FILE*)GifFile->UserData);

	return count;
}

static void fnCopyLine(void* dst, void* src, int count, int pixelFormat)
{
	int x;
	u8 *p_dest1 = (u8*)dst;
	u16 *p_dest2 = (u16*)dst;
	u32 *p_dest4 = (u32*)dst;
	u8 *p_src = (u8*)src;
	u32 pixel_value;

	for (x = 0; x < count; x++) {
		pixel_value = p_src[x];
		if (osl_pixelWidth[pixelFormat] > 8)
			pixel_value = oslConvertColor(pixelFormat, OSL_PF_8888, osl_gifTempPalette[pixel_value]);

		if (osl_pixelWidth[pixelFormat] == 32) {
			p_dest4[x] = pixel_value;
		}
		else if (osl_pixelWidth[pixelFormat] == 16)
			p_dest2[x] = pixel_value;
		else if (osl_pixelWidth[pixelFormat] == 8)
			p_dest1[x] = pixel_value;
		else if (osl_pixelWidth[pixelFormat] == 4) {
			p_dest1[x >> 1] &= ~(15 << ((x & 1) << 2));
			p_dest1[x >> 1] |= (pixel_value & 15) << ((x & 1) << 2);
		}
	}
}

static int DGifGetLineByte(GifFileType *GifFile, GifPixelType *Line, int LineLen, int pixelFormat)
{
	if (LineLen <= 0 || LineLen > osl_gifLineBufSize)
		return GIF_ERROR;

	int result = DGifGetLine(GifFile, osl_gifLineBuf, LineLen);
	fnCopyLine(Line, osl_gifLineBuf, LineLen, pixelFormat);
	return result;
}

OSL_IMAGE *oslLoadImageFileGIF(char *filename, int location, int pixelFormat)
{
	OSL_IMAGE *img = NULL;
	int i, j, alpha, Row = 0, Col = 0, Width, Height, ExtCode, ErrorCode;
	u32 *Palette = NULL;
	GifRecordType RecordType;
	GifByteType *Extension;
	GifFileType *GifFile;
	ColorMapObject *ColorMap;
	int transparentColor = -1;
	int imgLocation = location & OSL_LOCATION_MASK;
	VIRTUAL_FILE *f;

	if (osl_pixelWidth[pixelFormat] > 8) {
		osl_gifTempPalette = (u32*)malloc(256 * sizeof(u32));
		if (!osl_gifTempPalette)
			return NULL;
		Palette = osl_gifTempPalette;
	} else {
		osl_gifTempPalette = NULL;
	}

	f = VirtualFileOpen((void*)filename, 0, VF_AUTO, VF_O_READ);
	if (f) {
		GifFile = DGifOpen(f, fnGifReadFunc, &ErrorCode);

		while (GifFile) {
			if (DGifGetRecordType(GifFile, &RecordType) == GIF_ERROR)
				break;

			switch (RecordType) {
			case IMAGE_DESC_RECORD_TYPE:
				if (DGifGetImageDesc(GifFile) == GIF_ERROR)
					break;

				Row = Col = 0;
				Width = GifFile->Image.Width;
				Height = GifFile->Image.Height;

				if (!oslGifEnsureLineBuf(Width))
					break;

				ColorMap = (GifFile->Image.ColorMap ? GifFile->Image.ColorMap : GifFile->SColorMap);
				if (!ColorMap)
					break;

				img = oslCreateImage(Width, Height, imgLocation, pixelFormat);
				if (!img)
					break;

				if (osl_pixelWidth[pixelFormat] <= 8) {
					ColorMap->ColorCount = oslMin(ColorMap->ColorCount, 1 << osl_paletteSizes[pixelFormat]);
					img->palette = oslCreatePalette(ColorMap->ColorCount, OSL_PF_8888);
					if (!img->palette) {
						oslDeleteImage(img);
						img = NULL;
						break;
					}
					Palette = (u32*)img->palette->data;
				}

				i = ColorMap->ColorCount;
				while (--i >= 0) {
					GifColorType* pColor = &ColorMap->Colors[i];
					if (i == transparentColor || (osl_colorKeyEnabled && RGBA(pColor->Red, pColor->Green, pColor->Blue, 0) == (osl_colorKeyValue & 0x00ffffff)))
						alpha = 0;
					else
						alpha = 0xff;
					Palette[i] = RGBA(pColor->Red, pColor->Green, pColor->Blue, alpha);
				}

				if (GifFile->Image.Interlace) {
					for (i = 0; i < 4; i++) {
						for (j = Row + InterlacedOffset[i]; j < Row + Height; j += InterlacedJumps[i]) {
							DGifGetLineByte(GifFile, (GifPixelType*)oslGetImagePixelAdr(img, Col, j), Width, pixelFormat);
						}
					}
				} else {
					for (i = 0; i < Height; i++) {
						DGifGetLineByte(GifFile, (GifPixelType*)oslGetImagePixelAdr(img, Col, Row), Width, pixelFormat);
						Row++;
					}
				}
				break;

			case EXTENSION_RECORD_TYPE:
				DGifGetExtension(GifFile, &ExtCode, &Extension);

				while (Extension != NULL) {
					if (ExtCode == 249) {
						if (Extension[1] & 1) {
							transparentColor = Extension[4];
						}
					}
					DGifGetExtensionNext(GifFile, &Extension);
				}
				break;

			case TERMINATE_RECORD_TYPE:
				break;

			default:
				break;
			}

			if (RecordType == TERMINATE_RECORD_TYPE)
				break;
		}

		if (GifFile)
			DGifCloseFile(GifFile, &ErrorCode);
		VirtualFileClose(f);

		if (osl_pixelWidth[pixelFormat] > 8)
			free(osl_gifTempPalette);

		oslGifFreeLineBuf();

		if (img) {
			if (oslImageLocationIsSwizzled(location))
				oslSwizzleImage(img);

			oslUncacheImage(img);
		}
	}

	if (!img)
		oslHandleLoadNoFailError(filename);

	return img;
}
