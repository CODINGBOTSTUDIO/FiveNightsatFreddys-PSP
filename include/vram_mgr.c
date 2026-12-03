#include "oslib.h"
#include <limits.h>

u32 osl_vramBase = 0x40000000;
int osl_vramSize = 2 << 20;
int osl_useVramManager = 1;
u32 osl_currentVramPtr;

#define DEFAULT_TABLE_SIZE 1024

int osl_vramBlocksMax = 0, osl_vramBlocksNb = 0;

typedef struct          {
	u32 offset, size;
} OSL_VRAMBLOCK;

#define isBlockFree(i)                          (osl_vramBlocks[i].size & 0x80000000)
#define getBlockSize(i)                         (osl_vramBlocks[i].size & 0x7fffffff)
#define getBlockOffset(i)                       (osl_vramBlocks[i].offset)

#define setBlockFree(i, free)           (osl_vramBlocks[i].size = (osl_vramBlocks[i].size & ((free)? 0xffffffff : 0x7fffffff)) | ((free)? 0x80000000 : 0))
#define setBlockSize(i, nsize)          (osl_vramBlocks[i].size = (osl_vramBlocks[i].size & ~0x7fffffff) | (nsize))
#define setBlockOffset(i, noffset)      (osl_vramBlocks[i].offset = noffset)

OSL_VRAMBLOCK *osl_vramBlocks;

void oslVramMgrInit() {
	if (!osl_useVramManager || osl_vramBlocksMax > 0)
		return;

	osl_vramBlocksMax = DEFAULT_TABLE_SIZE;
	osl_vramBlocksNb = 1;
	osl_vramBlocks = (OSL_VRAMBLOCK*)malloc(osl_vramBlocksMax * sizeof(OSL_VRAMBLOCK));
	if (!osl_vramBlocks) {
		osl_useVramManager = 0;
		osl_vramBlocksMax = 0;
		osl_vramBlocksNb = 0;
		return;
	}

	osl_vramBlocks[0].size = 0;

	setBlockOffset(0, 0);
	setBlockSize(0, osl_vramSize);
	setBlockFree(0, 1);
}

void *oslVramMgrAllocBlock(int blockSize) {
	int i;

	if (blockSize <= 0 || blockSize > INT_MAX - 15)
		return NULL;

	blockSize = (blockSize + 15) & ~15;

	if (!osl_useVramManager) {
		int ptr = osl_currentVramPtr;
		if (osl_currentVramPtr + blockSize >= osl_vramBase + osl_vramSize)
			return NULL;
		osl_currentVramPtr += blockSize;
		return (void*)ptr;
	}

	for (i = 0; i < osl_vramBlocksNb; i++) {
		if (isBlockFree(i) && getBlockSize(i) >= blockSize)
			break;
	}

	if (i >= osl_vramBlocksNb)
		return NULL;

	if (getBlockSize(i) == blockSize && i != osl_vramBlocksNb - 1) {
		setBlockFree(i, 0);
	} else {
		osl_vramBlocksNb++;

		if (osl_vramBlocksNb >= osl_vramBlocksMax) {
			OSL_VRAMBLOCK *oldBlock = osl_vramBlocks;
			osl_vramBlocksMax += DEFAULT_TABLE_SIZE;
			osl_vramBlocks = (OSL_VRAMBLOCK*)realloc(osl_vramBlocks, osl_vramBlocksMax * sizeof(*osl_vramBlocks));

			if (!osl_vramBlocks) {
				osl_vramBlocks = oldBlock;
				osl_vramBlocksMax -= DEFAULT_TABLE_SIZE;
				osl_vramBlocksNb--;
				return NULL;
			}
		}

		memmove(osl_vramBlocks + i + 1, osl_vramBlocks + i, sizeof(OSL_VRAMBLOCK) * (osl_vramBlocksNb - i - 1));

		setBlockSize(i, blockSize);
		setBlockOffset(i, getBlockOffset(i + 1));
		setBlockFree(i, 0);

		setBlockSize(i + 1, getBlockSize(i + 1) - blockSize);
		setBlockOffset(i + 1, getBlockOffset(i + 1) + blockSize);
	}

	return (void*)(getBlockOffset(i) + osl_vramBase);
}

int oslVramMgrFreeBlock(void *blockAddress, int blockSize) {
	int i, j, updateNeeded;
	int blockOffset = (u32)blockAddress - (u32)osl_vramBase;

	if (!osl_useVramManager) {
		if (blockSize <= 0 || blockSize > INT_MAX - 15)
			return 0;
		blockSize = (blockSize + 15) & ~15;
		osl_currentVramPtr -= blockSize;
		if (osl_currentVramPtr < osl_vramBase)
			osl_currentVramPtr = osl_vramBase;
		return 1;
	}

	for (i = 0; i < osl_vramBlocksNb; i++) {
		if (getBlockOffset(i) == blockOffset)
			break;
	}

	if (i >= osl_vramBlocksNb)
		return 0;

	setBlockFree(i, 1);

	do {
		updateNeeded = 0;
		for (j = 0; j < osl_vramBlocksNb - 1; j++) {
			if ((isBlockFree(j) && isBlockFree(j + 1))
			    || (isBlockFree(j) && getBlockSize(j) == 0)) {
				int newSize = getBlockSize(j) + getBlockSize(j + 1), newAdd = getBlockOffset(j);
				memmove(osl_vramBlocks + j, osl_vramBlocks + j + 1, sizeof(OSL_VRAMBLOCK) * (osl_vramBlocksNb - j - 1));
				setBlockOffset(j, newAdd);
				setBlockSize(j, newSize);
				osl_vramBlocksNb--;
				updateNeeded = 1;
			}
		}

	} while (updateNeeded);

	return 1;
}

int oslVramMgrSetParameters(void *baseAddr, int size) {
	int curVramSize = osl_vramSize;
	int blockNum = osl_vramBlocksNb - 1;
	int sizeDiff;

	if (!osl_useVramManager)
		return 0;
	if (size < 0 || size > INT_MAX - 15)
		return 0;
	size = (size + 15) & ~15;

	sizeDiff = size - curVramSize;

	if (isBlockFree(blockNum) && getBlockSize(blockNum) + sizeDiff >= 0) {
		setBlockSize(blockNum, getBlockSize(blockNum) + sizeDiff);
		osl_vramBase = (u32)baseAddr;
		osl_vramSize = size;
		osl_currentVramPtr = osl_vramBase;
	}
	else
		return 0;
	return 1;
}
