#ifndef __IMAGE__
#define __IMAGE__

struct Vertex3DCNP {
	unsigned long color;
	float nx,ny,nz;
	float x,y,z;
};
struct Vertex3DTNP {
	float u,v;
	float nx,ny,nz;
	float x,y,z;
};
struct Vertex3DCP {
	unsigned long color;
	float x,y,z;
};
struct Vertex3DTCP {
	float u,v;
	unsigned long color;
	float x,y,z;
};
struct Vertex3DTCNP {
	float u,v;
	unsigned long color;
	float nx,ny,nz;
	float x,y,z;
};
struct Vertex3DTP {
	float u,v;
	float x,y,z;
};
struct Vertex3DTPfast {
	short u,v;
	short x,y,z;
};
struct Vertex3DCPfast {
	unsigned long color;
	short x,y,z;
};
struct Vertex3DTfast {
	short u,v;
};
struct Vertex3DPfast {
	short x,y,z;
};

typedef unsigned int Color;
typedef struct Image
{
        int textureWidth;
        int textureHeight;
        int imageWidth;
        int imageHeight;
        int isSwizzled;
        int vram;
        int format;
        Color* data;
        Color* palette;
        char filename[256];
} Image;
Image *loadPngFormat(const char *filename, int format);
Image *loadPng(const char *filename);
Image *loadPng5650(const char *filename);
Image *loadPng5551(const char *filename);
Image *loadPng4444(const char *filename);
Image *loadPngT4(const char *filename);
Image *loadPngT8(const char *filename);
void freeImage(Image *image);
void resetVRam();
void reportVRam();
extern int swizzleToVRam;
extern unsigned int imageGen;
extern int imageRamAlloc;
extern int availableVRam;
void swizzleFast(Image *source);
void saveImagePng(const char* filename, Color* data, int width, int height, int lineSize, int saveAlpha);
void saveImageTarga(const char* filename, Color* data, int width, int height, int lineSize, int saveAlpha);
Image *newImage(int width,int height);

struct AnimFrame {
	float scale[3];
	float translate[3];
	struct Vertex3DPfast *vert;
};
struct AnimMesh {
	Image *texture;
	int frameCount;
	int polyCount;
	int skinWidth,skinHeight;
	struct AnimFrame *frames;
	struct Vertex3DTfast *uv;
};
struct AnimMesh *md2Load(const char *fname);
void md2GetFractionalFrame(struct AnimMesh *mesh,int frame,int nextFrame,float fraction,struct Vertex3DTP *buffer,float *minMax);
void md2Free(struct AnimMesh *mesh);

int loadItemImage(const char *fname);
void loadItems();
void freeItems();
int getItemCount();
void setItemPos(int i,float x,float y,float z);
float itemGetVertex(int i, float x, float z);
void renderItem(int i, unsigned int modelcolor);
float *getItemMin(int i);
float *getItemMax(int i);


#endif

