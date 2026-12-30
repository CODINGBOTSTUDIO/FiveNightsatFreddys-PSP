#include "included/perspective.hpp"
#include "included/graphics.h"

#include <pspge.h>
#include <psputils.h>
#include <pspgu.h>
#include <cmath>
#include <cstdint>

extern "C" void* allocVRam(int length);
extern "C" void freeVRam(void* address, int length);

namespace perspective {
	bool enabled = true;

	static constexpr int BUF_W = 512;
	static constexpr int SCR_W = 480;
	static constexpr int SCR_H = 272;
	static constexpr int STRIP_W = 4;
	static constexpr int COLUMNS = SCR_W / STRIP_W;

	static constexpr int ALIGN = 8192;
	static constexpr int BLOCK_BYTES = BUF_W * SCR_H * 2 + ALIGN;

	static constexpr float OBJECT_W = 1324.0f;
	static constexpr float OBJECT_H = 754.0f;
	static constexpr float OBJECT_POS = -22.0f;
	static constexpr float ZOOM = 300.0f;
	static constexpr float PI = 3.14159265f;
	static constexpr float SCALE_X = SCR_W / 1280.0f;
	static constexpr float SCALE_Y = SCR_H / 720.0f;

	struct Vertex {
		float u, v;
		float x, y, z;
	};

	static void* block = nullptr;
	static void* texture = nullptr;
	static void* target = nullptr;
	static bool active = false;
	static Vertex __attribute__((aligned(64))) vertices[COLUMNS * 2];

	static void buildTable() {
		const float centerY = (OBJECT_POS + OBJECT_H / 2.0f) * SCALE_Y;
		for (int i = 0; i < COLUMNS; i++) {
			const float x = (i + 0.5f) * STRIP_W / SCALE_X - OBJECT_POS;
			const float height = OBJECT_H + ZOOM * (sinf(x * PI / OBJECT_W) - 1.0f);
			const float ratio = height / OBJECT_H;
			const float top = centerY - centerY * ratio;
			const float bottom = centerY + (SCR_H - centerY) * ratio;
			const float left = (float)(i * STRIP_W);
			const float right = left + STRIP_W;
			vertices[i * 2] = {left,  top,    left,  0.0f,         0.0f};
			vertices[i * 2 + 1] = {right, bottom, right, (float)SCR_H, 0.0f};
		}
		sceKernelDcacheWritebackRange(vertices, sizeof(vertices));
	}

	void load() {
		if (block) return;
		block = allocVRam(BLOCK_BYTES);
		if (!block) return;

		const uintptr_t aligned = ((uintptr_t)block + ALIGN - 1) & ~(uintptr_t)(ALIGN - 1);
		texture = (void*)aligned;
		target = (void*)(aligned - (uintptr_t)sceGeEdramGetAddr());
		buildTable();
	}

	void unload() {
		if (!block) return;
		guFinishPendingDraws();
		freeVRam(block, BLOCK_BYTES);
		block = texture = target = nullptr;
		active = false;
	}

	void rebind() {
		if (active) sceGuDrawBufferList(GU_PSM_5650, target, BUF_W);
	}

	void begin() {
		if (!enabled || !block) return;
		active = true;
		rebind();
		sceGuClear(GU_COLOR_BUFFER_BIT);
	}

	void end(void* screen) {
		if (!active) return;
		active = false;
		sceGuDrawBufferList(GU_PSM_5650, screen, BUF_W);

		sceGuTexFlush();
		sceGuTexMode(GU_PSM_5650, 0, 0, 0);
		sceGuTexImage(0, BUF_W, BUF_W, BUF_W, texture);
		sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
		sceGuTexFilter(GU_NEAREST, GU_NEAREST);
		sceGuTexWrap(GU_CLAMP, GU_CLAMP);
		sceGuDisable(GU_CULL_FACE);
		sceGuDisable(GU_BLEND);
		sceGuDisable(GU_ALPHA_TEST);

		sceGuDrawArray(GU_SPRITES, GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D, COLUMNS * 2, 0, vertices);

		sceGuEnable(GU_ALPHA_TEST);
		sceGuEnable(GU_BLEND);
		sceGuEnable(GU_CULL_FACE);
		sceGuTexWrap(GU_REPEAT, GU_REPEAT);
		imageGen++;
	}
}