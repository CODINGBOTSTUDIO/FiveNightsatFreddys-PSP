#include "included/newspaper.hpp"
#include "included/graphics.h"

#include <pspge.h>
#include <pspgu.h>
#include <cstdint>

extern "C" void* allocVRam(int length);
extern "C" void freeVRam(void* address, int length);

namespace newspaper{
    static constexpr int FADE_IN_FRAMES = 120;
    static constexpr int HOLD_FRAMES = 300;
    static constexpr int FADE_OUT_FRAMES = 120;
    static constexpr int FADE_OUT_START = FADE_IN_FRAMES + HOLD_FRAMES;

    static constexpr int BUF_W = 512;
    static constexpr int SCR_WIDTH = 480;
    static constexpr int SCR_HEIGHT = 272;
    static constexpr int SNAPSHOT_BYTES = BUF_W * SCR_HEIGHT * 2;

    int frame = 0;
    bool deactivated = false;

    static bool skipHeld = true;
    static Image snapshot = {};

    static void freeSnapshot(){
        if (!snapshot.data) return;
        guFinishPendingDraws();
        freeVRam(snapshot.data, SNAPSHOT_BYTES);
        snapshot.data = nullptr;
    }

    void reset(){
        frame = 0;
        deactivated = false;
        skipHeld = true;
        freeSnapshot();
    }

    void captureMenu(void* screen){
        if (!snapshot.data) snapshot.data = (Color*)allocVRam(SNAPSHOT_BYTES);
        if (!snapshot.data) return;

        snapshot.textureWidth = BUF_W;
        snapshot.textureHeight = BUF_W;
        snapshot.imageWidth = SCR_WIDTH;
        snapshot.imageHeight = SCR_HEIGHT;
        snapshot.format = GU_PSM_5650;
        imageGen++;

        void* source = (void*)((uintptr_t)sceGeEdramGetAddr() + (uintptr_t)screen);
        sceGuCopyImage(GU_PSM_5650, 0, 0, SCR_WIDTH, SCR_HEIGHT, BUF_W, source, 0, 0, BUF_W, snapshot.data);
        sceGuTexSync();
        sceGuTexFlush();
    }

    namespace render{
        void renderNewspaper(){
            if (deactivated) return;

            int alpha = 255;
            if (frame < FADE_IN_FRAMES){
                if (!snapshot.data) alpha = 255 * frame / FADE_IN_FRAMES;
            }
            else if (frame > FADE_OUT_START){
                alpha = 255 * (FADE_OUT_START + FADE_OUT_FRAMES - frame) / FADE_OUT_FRAMES;
            }

            drawSpriteFade(0, 0, SCR_WIDTH, SCR_HEIGHT, image::n_newspaper::newspaper, 0, 0, alpha);

            if (snapshot.data && frame < FADE_IN_FRAMES){
                drawSpriteFade(0, 0, SCR_WIDTH, SCR_HEIGHT, &snapshot, 0, 0, 255 - 255 * frame / FADE_IN_FRAMES);
            }
        }
    }

    namespace next{
        void initNightinfo(bool skipDown){
            if (deactivated) return;

            const bool skipPressed = skipDown && !skipHeld;
            skipHeld = skipDown;

            frame++;
            if (frame == FADE_IN_FRAMES) freeSnapshot();
            if (skipPressed && frame > FADE_IN_FRAMES && frame < FADE_OUT_START) frame = FADE_OUT_START;

            if (frame >= FADE_OUT_START + FADE_OUT_FRAMES){
                deactivated = true;
                state::isNewspaper = false;
                music::menu::unloadMenuMusic();

                sfx::menu::unloadStaticSound();

                state::isNightinfo = true;
            }
        }
    }
}