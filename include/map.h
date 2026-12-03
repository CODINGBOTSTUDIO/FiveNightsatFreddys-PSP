
#ifndef _OSL_MAP_H_
#define _OSL_MAP_H_

#ifdef __cplusplus
extern "C" {
#endif


typedef struct {
	OSL_IMAGE *img;
	void *map;
	int scrollX;
	int scrollY;
	int tileX;
	int tileY;
	int drawSizeX;
	int drawSizeY;
	int mapSizeX;
	int mapSizeY;
	u8 format;
	u8 flags;
	u8 addit1;
} OSL_MAP;

enum OSL_MAP_FORMATS {
	OSL_MF_U16 = 1,
	OSL_MF_U16_GBA = 2,
};

typedef enum OSL_MAP_FLAGS {
	OSL_MF_SIMPLE = 1,
	OSL_MF_TILE1_TRANSPARENT = 2,
} OSL_MAP_FLAGS;

extern OSL_MAP *oslCreateMap(OSL_IMAGE *img, void *map_data, int tileX, int tileY, int mapSizeX, int mapSizeY, int map_format);

extern void oslDrawMap(OSL_MAP *m);

extern void oslDrawMapSimple(OSL_MAP *m);

extern void oslDeleteMap(OSL_MAP *m);


#ifdef __cplusplus
}
#endif

#endif
