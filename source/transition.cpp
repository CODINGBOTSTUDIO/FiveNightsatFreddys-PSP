#include "included/transition.hpp"
#include "included/global.hpp"
#include "included/graphics.h"

#include <pspge.h>
#include <pspgu.h>
#include <cstdint>

extern "C" void* allocVRam(int length);
extern "C" void freeVRam(void* address, int length);

void* shownBuffer();

namespace transition {
	static constexpr int BUF_W = 512;
	static constexpr int SCR_W = 480;
	static constexpr int SCR_H = 272;
	static constexpr int SNAPSHOT_BYTES = BUF_W * SCR_H * 2;

	static Image snapshot = {};
	static int frame = 0;
	static int length = 0;

	static void capture() {
		if (!snapshot.data) snapshot.data = (Color*)allocVRam(SNAPSHOT_BYTES);
		if (!snapshot.data) return;

		snapshot.textureWidth = BUF_W;
		snapshot.textureHeight = BUF_W;
		snapshot.imageWidth = SCR_W;
		snapshot.imageHeight = SCR_H;
		snapshot.format = GU_PSM_5650;
		imageGen++;

		void* source = (void*)((uintptr_t)sceGeEdramGetAddr() + (uintptr_t)shownBuffer());
		sceGuCopyImage(GU_PSM_5650, 0, 0, SCR_W, SCR_H, BUF_W, source, 0, 0, BUF_W, snapshot.data);
		sceGuTexSync();
		sceGuTexFlush();
	}

	static void finish() {
		length = 0;
		if (!snapshot.data) return;
		guFinishPendingDraws();
		freeVRam(snapshot.data, SNAPSHOT_BYTES);
		snapshot.data = nullptr;
	}

	void begin(int frames) {
		capture();
		frame = 0;
		length = frames;
	}

	bool active() {
		return length > 0;
	}

	void render() {
		if (!active()) return;
		if (frame >= length) {
			finish();
			return;
		}

		const int alpha = 255 - 255 * frame / length;
		if (snapshot.data) drawSpriteFade(0, 0, SCR_W, SCR_H, &snapshot, 0, 0, alpha);
		else               darken(alpha);
		frame++;
	}

	void darken(int alpha) {
		if (alpha <= 0) return;
		if (alpha > 255) alpha = 255;

		struct Vertex {
			unsigned int color;
			short x, y, z;
		};
		Vertex* v = (Vertex*)guGetMemoryChecked(2 * sizeof(Vertex));
		if (!v) return;

		const unsigned int color = (unsigned int)alpha << 24;
		v[0] = {color, 0, 0, 0};
		v[1] = {color, SCR_W, SCR_H, 0};

		sceGuDisable(GU_TEXTURE_2D);
		sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
		sceGuEnable(GU_TEXTURE_2D);
	}
}