#include "oslib.h"

static u32 __ramAvailableMaxLinear(void) {
	u32 size = 0;
	u32 sizeBlock = 1024 * 1024;
	u8 *ram;

	while (sizeBlock) {
		size += sizeBlock;

		ram = (u8*)malloc(size);

		if (!ram) {
			size -= sizeBlock;
			sizeBlock >>= 1;
		} else {
			free(ram);
		}
	}

	return size;
}

static u32 __ramAvailable(void) {
	u8 **ram = NULL;
	u32 size = 0;
	u32 count = 0;

	while (1) {
		if (count % 10 == 0) {
			u8 **temp = (u8**)realloc(ram, sizeof(u8*) * (count + 10));
			if (!temp) break;

			ram = temp;
			size += sizeof(u8*) * 10;
		}

		u32 maxLinearSize = __ramAvailableMaxLinear();
		if (!maxLinearSize) break;

		ram[count] = (u8*)malloc(maxLinearSize);
		if (!ram[count]) break;

		size += maxLinearSize;
		count++;
	}

	for (u32 i = 0; i < count; i++) {
		free(ram[i]);
	}
	free(ram);

	return size;
}

OSL_MEMSTATUS oslGetRamStatus(void) {
	OSL_MEMSTATUS ram;
	ram.maxAvailable = __ramAvailable();
	ram.maxBlockSize = __ramAvailableMaxLinear();
	return ram;
}
