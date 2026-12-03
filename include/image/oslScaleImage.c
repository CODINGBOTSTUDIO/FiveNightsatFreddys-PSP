#include "oslib.h"


#define RGBA_GETR(pixel)        ((pixel)&0xff)
#define RGBA_GETG(pixel)        (((pixel)>>8)&0xff)
#define RGBA_GETB(pixel)        (((pixel)>>16)&0xff)
#define RGBA_GETA(pixel)        (((pixel)>>24)&0xff)
#ifndef MIN
#define MIN(a, b)       ((a) < (b) ? (a) : (b))
#endif

static void readRow(OSL_IMAGE *img, int row, unsigned int *xelrow)
{
	int x;
	int pixel;
	for( x = 0; x < img->sizeX; x++ ) {
		pixel = oslGetImagePixel(img, x, row);
		xelrow[x] = (unsigned int)oslConvertColor(OSL_PF_8888, img->pixelFormat, pixel );
	}
}

static void writeRow(OSL_IMAGE *img, unsigned int *xelrow, int startx, int row, int width)
{
	int x;
	int pixel;
	for( x = 0; x < width; x++ ) {
		pixel = oslConvertColor(img->pixelFormat, OSL_PF_8888, xelrow[x]);
		oslSetImagePixel(img, x+startx, row, pixel);
	}
}

static void zeroAccum(int col, float rs[], float gs[], float bs[], float as[])
{
	int x;
	for( x = 0; x < col; x++ ) {
		rs[x] = gs[x] = bs[x] = as[x] = 0.0;
	}
}
static void accumOutputRow(unsigned int* const xelrow, float const fraction,
                           float rs[], float gs[], float bs[], float as[], int const cols)
{
	int x;

	for( x = 0; x < cols; x++ ) {
		rs[x] += fraction * RGBA_GETR(xelrow[x]);
		gs[x] += fraction * RGBA_GETG(xelrow[x]);
		bs[x] += fraction * RGBA_GETB(xelrow[x]);
		as[x] += fraction * RGBA_GETA(xelrow[x]);
	}
}

static void horizontalScale(const float rs[], const float gs[], const float bs[], const float as[],
                            unsigned int newxelrow[], const int cols, const int newcols, const float xscale)
{
	float r, g, b, a;
	float fraccoltofill, fraccolleft;
	unsigned int col;
	unsigned int newcol;

	newcol = 0;
	fraccoltofill = 1.0;
	r = g = b = a = 0;
	for (col = 0; col < cols; ++col) {
		fraccolleft = xscale;
		while (fraccolleft >= fraccoltofill) {
			r += fraccoltofill * rs[col];
			g += fraccoltofill * gs[col];
			b += fraccoltofill * bs[col];
			a += fraccoltofill * as[col];
			newxelrow[newcol] = RGBA( MIN(0xff, (int)(r + 0.5) ),
			                          MIN(0xff, (int)(g + 0.5) ),
			                          MIN(0xff, (int)(b + 0.5) ),
			                          MIN(0xff, (int)(a + 0.5) ) );
			fraccolleft -= fraccoltofill;
			newcol++;
			fraccoltofill = 1.0;
			r = g = b = 0.0;
		}
		if (fraccolleft > 0.0) {
			r += fraccolleft * rs[col];
			g += fraccolleft * gs[col];
			b += fraccolleft * bs[col];
			a += fraccolleft * as[col];
			fraccoltofill -= fraccolleft;
		}
	}

	if (newcol < newcols ) {
		r += fraccoltofill * rs[cols-1];
		g += fraccoltofill * gs[cols-1];
		b += fraccoltofill * bs[cols-1];
		a += fraccoltofill * as[cols-1];
		newxelrow[newcol] = RGBA( MIN(0xff, (int)(r + 0.5) ),
		                          MIN(0xff, (int)(g + 0.5) ),
		                          MIN(0xff, (int)(b + 0.5) ),
		                          MIN(0xff, (int)(a + 0.5) ) );
	}
}

void oslScaleImage(OSL_IMAGE *dstImg, OSL_IMAGE *srcImg, int newX, int newY, int newWidth, int newHeight)
{
	float rowsleft;
	float fracrowtofill;
	int rowsread;
	int row;

	unsigned int* orgxelrow;
	unsigned int* newxelrow;
	float* rs;
	float* gs;
	float* bs;
	float* as;

	float xscale = (float)newWidth / srcImg->sizeX;
	float yscale = (float)newHeight / srcImg->sizeY;

	rowsread = 0;
	rowsleft = 0.0;
	fracrowtofill = 1.0;

	orgxelrow = malloc( srcImg->sizeX * sizeof(orgxelrow[0]) );
	rs = malloc( srcImg->sizeX * sizeof(rs[0]) );
	gs = malloc( srcImg->sizeX * sizeof(gs[0]) );
	bs = malloc( srcImg->sizeX * sizeof(bs[0]) );
	as = malloc( srcImg->sizeX * sizeof(bs[0]) );
	newxelrow = malloc( newWidth * sizeof(newxelrow[0]) );

	for( row = 0; row < newHeight; ++row ) {

		if ( newHeight == srcImg->sizeY ) {
			readRow( srcImg, row, orgxelrow );
		}
		else {
			zeroAccum(srcImg->sizeX, rs, gs, bs, as);
			while (fracrowtofill > 0) {
				if (rowsleft <= 0.0) {
					if (rowsread < srcImg->sizeY) {
						readRow( srcImg, rowsread, orgxelrow );
						++rowsread;
					}
					else {
					}
					rowsleft = yscale;
				}
				if (rowsleft < fracrowtofill) {
					accumOutputRow(orgxelrow, rowsleft, rs, gs, bs, as, srcImg->sizeX);
					fracrowtofill -= rowsleft;
					rowsleft = 0.0;
				}
				else {
					accumOutputRow(orgxelrow, fracrowtofill, rs, gs, bs, as, srcImg->sizeX);
					rowsleft = rowsleft - fracrowtofill;
					fracrowtofill = 0.0;
				}
			}
			fracrowtofill = 1.0;
		}


		horizontalScale(rs, gs, bs, as, newxelrow, srcImg->sizeX, newWidth, xscale);
		writeRow(dstImg, newxelrow, newX, newY + row, newWidth);

	}
	free( newxelrow );
	free( as );
	free( bs );
	free( gs );
	free( rs );
	free( orgxelrow );

	return;
}

OSL_IMAGE *oslScaleImageCreate(OSL_IMAGE *img, short newLocation, int newWidth, int newHeight, short newPixelFormat)
{
	if (!img) {
		return NULL;
	}

	OSL_IMAGE *newImg = oslCreateImage(newWidth, newHeight, newLocation, newPixelFormat);
	if (!newImg) {
		return NULL;
	}

	oslScaleImage(newImg, img, 0, 0, newWidth, newHeight);

	if (oslImageLocationIsSwizzled(newLocation)) {
		oslSwizzleImage(newImg);
	}

	oslUncacheImage(newImg);

	return newImg;
}
