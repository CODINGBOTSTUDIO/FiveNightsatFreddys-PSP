#include "oslib.h"

int osl_autoSwizzleImages = 1;

OSL_IMAGE *oslCreateImage(int larg, int haut, short location, short pixelFormat)                {
	OSL_IMAGE *img;
	img = (OSL_IMAGE*)malloc(sizeof(OSL_IMAGE));
	if (!img)
		goto _error;
	memset(img, 0, sizeof(OSL_IMAGE));
	img->sizeX = larg;
	img->sizeY = haut;
	img->stretchX = larg;
	img->stretchY = haut;
	img->offsetX0 = img->offsetY0 = 0;
	img->offsetX1 = larg, img->offsetY1 = haut;

	if (img->sizeX > 512)           {
		img->sysSizeX = img->sizeX;
	}
	else
		img->sysSizeX = oslGetNextPower2(img->sizeX);

	if (img->sizeY > 512)
		img->sysSizeY = img->sizeY;
	else
		img->sysSizeY = oslGetNextPower2(img->sizeY);


	img->location = location & OSL_LOCATION_MASK;
	img->pixelFormat = pixelFormat;
	oslImageSetAutoStrip(img, 1);
	oslImageIsSwizzledSet(img, 0);
	oslImageIsCopySet(img, 0);
	img->realSizeX = (osl_alignBuffer & 1) ? img->sysSizeX : img->sizeX;
	if (img->realSizeX % (128/osl_pixelWidth[pixelFormat]))                 {
		img->realSizeX /= (128/osl_pixelWidth[pixelFormat]);
		img->realSizeX++;
		img->realSizeX *= (128/osl_pixelWidth[pixelFormat]);
	}
#ifdef PSP
	img->realSizeY = img->sizeY;
	if (osl_alignBuffer & 2)                {
		if (img->realSizeY & 7)
			img->realSizeY = ((img->realSizeY) & ~7) + 8;
	}
#else
	img->realSizeY = img->sysSizeY;
#endif

	if (img->sizeX > 512)
		img->sysSizeX = img->realSizeX;
	if (img->sizeY > 512)
		img->sysSizeY = img->realSizeY;

	img->totalSize = (img->realSizeX*img->realSizeY*osl_pixelWidth[img->pixelFormat])>>3;
	img->palette = NULL;

	if (!oslAllocImageData(img, location))
		goto _error;

	return img;

_error:
	if (img)
		free(img);
	return NULL;
}

void oslDeleteImage(OSL_IMAGE *img)
{
	if (!oslImageIsCopy(img))                       {
		oslFreeImageData(img);
		if (img->palette)
			oslDeletePalette(img->palette);
	}
	free(img);
	img = NULL;
}






void oslFreeImageData(OSL_IMAGE *img)           {
	if (img->data)          {
		if (img->location == OSL_IN_RAM)
		{
			free(img->data);
			img->data = NULL;
		}
		else if (img->location == OSL_IN_VRAM)
			oslVramMgrFreeBlock(img->data, img->totalSize);
	}
}

void *oslAllocImageData(OSL_IMAGE *img, int location)           {
	location &= OSL_LOCATION_MASK;

#ifndef PSP
	location = OSL_IN_RAM;
#endif

	if (img->data)
		oslFreeImageData(img);

	switch (location)                       {
	case OSL_IN_VRAM:
		img->data = oslVramMgrAllocBlock(img->totalSize);
		break;

	case OSL_IN_RAM:
		img->data = memalign(16, img->totalSize);
		break;

	default:
		img->data = NULL;
		break;
	}

	img->location = location;

	return img->data;
}


void oslUncacheImage(OSL_IMAGE *img)
{
	if (img != NULL)
	{
		oslUncacheImageData(img);
		if (img->palette)
			oslUncachePalette(img->palette);
	}
}

void oslCopyImageTo(OSL_IMAGE *imgDst, OSL_IMAGE *imgSrc)
{
	if (imgSrc->pixelFormat != imgDst->pixelFormat || imgSrc->totalSize > imgDst->totalSize || imgSrc->realSizeX != imgDst->realSizeX)                      {
		oslFatalError("oslCopyImageTo: Both images must have the same size and pixel format!");
		return;
	}
	else            {
		oslUncacheImageData(imgDst);
		oslUncacheImageData(imgSrc);
		sceDmacMemcpy(imgDst->data, imgSrc->data, imgSrc->totalSize);
		oslImageIsSwizzledSet(imgDst, oslImageIsSwizzled(imgSrc));
		oslUncacheImageData(imgDst);
	}
}

void oslClearImage(OSL_IMAGE *img, int color)
{
	u32 c64[2];
	if (img->pixelFormat == OSL_PF_5650)            {
		color = (((color&0xff0000)>>19)<<11) | (((color&0xff00)>>10)<<5) | ((color&0xff)>>3);
		color = color | (color<<16);
	}
	else if (img->pixelFormat == OSL_PF_5551)               {
		color = (((color&0xff000000)>>31)<<15) | (((color&0xff0000)>>19)<<10) | (((color&0xff00)>>11)<<5) | ((color&0xff)>>3);
		color = color | (color<<16);
	}
	else if (img->pixelFormat == OSL_PF_4444)                       {
		color = (((color&0xff000000)>>28)<<12) | (((color&0xff0000)>>20)<<8) | (((color&0xff00)>>12)<<4) | ((color&0xff)>>4);
		color = color | (color<<16);
	}
	else if (img->pixelFormat == OSL_PF_8BIT)
		color = color | (color<<8) | (color<<16) | (color<<24);
	else if (img->pixelFormat == OSL_PF_4BIT)
		color = color | (color<<4) | (color<<8) | (color<<12) | (color<<16) | (color<<20) | (color<<24) | (color<<28);
	c64[0] = color;
	c64[1] = color;
	oslFasterMemset((u64*)img->data, (u64*)c64, img->totalSize);
	oslUncacheImageData(img);
}

OSL_IMAGE *oslCreateImageCopy(OSL_IMAGE *src, int newLocation)
{
	OSL_IMAGE *img;
	if (!src)
		return NULL;
	img = oslCreateImage(src->sizeX, src->sizeY, newLocation, src->pixelFormat);
	if (img)
		oslCopyImageTo(img, src);
	return img;
}

OSL_IMAGE *oslCreateSwizzledImage(OSL_IMAGE *src, int newLocation)
{
	OSL_IMAGE *img;
	if (!src)
		return NULL;
	if (oslImageIsSwizzled(src))
		return NULL;
	img = oslCreateImage(src->sizeX, src->sizeY, newLocation, src->pixelFormat);
	if (img)
		oslSwizzleImageTo(img, src);
	return img;
}

int oslVerifyStripBlit(OSL_IMAGE *img)          {
	int i, ud, uf, size;
	float xd, xf, zoomX;
	size = (int)img->offsetX1 - (int)img->offsetX0;
	if (size > OSL_SLICE_SIZE )                   {
		OSL_PRECISE_VERTEX *vertices;

		zoomX = (float)img->stretchX/size;
		for (i=0; i<size; i+=OSL_SLICE_SIZE)                      {
			vertices = (OSL_PRECISE_VERTEX*)sceGuGetMemory(4 * sizeof(OSL_PRECISE_VERTEX));
			ud = i;
			if ((i + OSL_SLICE_SIZE) > size)
				uf = size;
			else
				uf = i + OSL_SLICE_SIZE;
			xd = img->x + i * zoomX;
			xf = img->x + uf * zoomX;

			vertices[0].u = img->offsetX0 + ud;
			vertices[0].v = img->offsetY0;
			vertices[0].x = xd;
			vertices[0].y = img->y;
			vertices[0].z = 0;

			vertices[1].u = img->offsetX0 + uf;
			vertices[1].v = img->offsetY0;
			vertices[1].x = xf;
			vertices[1].y = img->y;
			vertices[1].z = 0;

			vertices[2].u = img->offsetX0 + ud;
			vertices[2].v = img->offsetY1;
			vertices[2].x = xd;
			vertices[2].y = img->y + img->stretchY;
			vertices[2].z = 0;

			vertices[3].u = img->offsetX0 + uf;
			vertices[3].v = img->offsetY1;
			vertices[3].x = xf;
			vertices[3].y = img->y + img->stretchY;
			vertices[3].z = 0;

			sceGuDrawArray(GU_TRIANGLE_STRIP,GU_TEXTURE_32BITF|GU_VERTEX_32BITF|GU_TRANSFORM_2D,4,0,vertices);
		}
		return 1;
	}
	else
		return 0;
}


void oslSetTexture(OSL_IMAGE *img)              {
	oslEnableTexturing();
	if (img->palette && osl_curPalette != img->palette)             {
		osl_curPalette = img->palette;
		sceGuClutMode(img->palette->pixelFormat,0,0xff,0);
		sceGuClutLoad((img->palette->nElements>>3), img->palette->data);
	}
	if (osl_curTexture != img->data)                {
		osl_curTexture = img->data;
		sceGuTexMode(img->pixelFormat, 0, 0, oslImageIsSwizzled(img));
		sceGuTexImage(0, img->sysSizeX, img->sysSizeY, img->realSizeX, img->data);
	}
}


OSL_IMAGE *oslCreateImageTile(OSL_IMAGE *img, int offsetX0, int offsetY0, int offsetX1, int offsetY1)
{
	OSL_IMAGE *newImg;
	newImg = (OSL_IMAGE*)malloc(sizeof(OSL_IMAGE));
	if (!newImg)
		return NULL;
	memcpy(newImg, img, sizeof(OSL_IMAGE));
	oslImageIsCopySet(newImg, 1);
	oslSetImageTile(newImg, offsetX0, offsetY0, offsetX1, offsetY1);
	return newImg;
}

OSL_IMAGE *oslCreateImageTileSize(OSL_IMAGE *img, int offsetX0, int offsetY0, int width, int height)
{
	OSL_IMAGE *newImg;
	newImg = (OSL_IMAGE*)malloc(sizeof(OSL_IMAGE));
	if (!newImg)
		return NULL;
	memcpy(newImg, img, sizeof(OSL_IMAGE));
	oslImageIsCopySet(newImg, 1);
	oslSetImageTileSize(newImg, offsetX0, offsetY0, width, height);
	return newImg;
}


void oslSetImageFrame(OSL_IMAGE *img, int frame)                {
	u32 framesPerLine = img->sizeX / img->frameSizeX;
	u32 line = frame / framesPerLine;

	img->offsetX0 = (frame - line * framesPerLine) * img->frameSizeX;
	img->offsetY0 = line * img->frameSizeY;
	img->offsetX1 = img->offsetX0 + img->frameSizeX;
	img->offsetY1 = img->offsetY0 + img->frameSizeY;
	img->stretchX = img->frameSizeX;
	img->stretchY = img->frameSizeY;
}

int oslImageLocationIsSwizzled(int location)            {
	return ((osl_autoSwizzleImages && !(location & OSL_UNSWIZZLED)) || (location & OSL_SWIZZLED));
}

