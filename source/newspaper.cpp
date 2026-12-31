#include "included/newspaper.hpp"
#include "included/graphics.h"
#include "included/transition.hpp"

namespace newspaper{
    static constexpr int FADE_IN_FRAMES = 120;
    static constexpr int HOLD_FRAMES = 300;
    static constexpr int FADE_OUT_FRAMES = 120;
    static constexpr int FADE_OUT_START = FADE_IN_FRAMES + HOLD_FRAMES;

    static constexpr int SCR_WIDTH = 480;
    static constexpr int SCR_HEIGHT = 272;

    int frame = 0;
    bool deactivated = false;

    static bool skipHeld = true;

    void reset(){
        frame = 0;
        deactivated = false;
        skipHeld = true;
    }

    void start(){
        transition::begin(FADE_IN_FRAMES);
    }

    namespace render{
        void renderNewspaper(){
            if (deactivated) return;

            int alpha = 255;
            if (frame > FADE_OUT_START){
                alpha = 255 * (FADE_OUT_START + FADE_OUT_FRAMES - frame) / FADE_OUT_FRAMES;
            }

            drawSpriteFade(0, 0, SCR_WIDTH, SCR_HEIGHT, image::n_newspaper::newspaper, 0, 0, alpha);
        }
    }

    namespace next{
        void initNightinfo(bool skipDown){
            if (deactivated) return;

            const bool skipPressed = skipDown && !skipHeld;
            skipHeld = skipDown;

            frame++;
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