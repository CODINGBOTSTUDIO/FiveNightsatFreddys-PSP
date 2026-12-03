
#ifndef _SFONT_H
#define _SFONT_H

#ifdef __cplusplus
extern "C" {
#endif


typedef struct
{
	OSL_IMAGE *letter;
	unsigned int width;
} OSL_SFLETTER;

typedef struct
{
	OSL_SFLETTER *letters[256];
	int height;
	int lettersCount;
} OSL_SFONT;

OSL_SFONT *oslLoadSFontFile(char *filename, int pixelFormat);

void oslDeleteSFont(OSL_SFONT *sfont);

int oslGetSFontTextWidth(OSL_SFONT *sfont, char *text);

int oslSFontDrawText(OSL_SFONT *sfont, int x, int y, char *text);


#ifdef __cplusplus
}
#endif

#endif
