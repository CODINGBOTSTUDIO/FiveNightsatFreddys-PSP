#include "included/powerout.hpp"

namespace powerout {
    int whichFrame = 0;
    bool belowMain = false;

    static u64 startTick = 0;
    static u64 nextFlickerTick = 0;
    static u64 jumpscareTick = 0;

    static u64 randMicros(int minMs, int maxMs) {
        return (u64)(minMs + rand() % (maxMs - minMs + 1))
               * 1000ULL;
    }

    void reset() {
        whichFrame = 0;
        belowMain = false;

        startTick = 0;
        nextFlickerTick = 0;
        jumpscareTick = 0;
    }

    namespace render {
        void renderPowerout() {
            drawSpriteAlpha(0, 0, 480, 272, image::n_noPower::noPower[whichFrame], 0, 0, 0);
        }
    }

    namespace animate {
        void initJumpscare();

        void animatePowerOut() {
            u64 now;
            sceRtcGetCurrentTick(&now);

            if (startTick == 0) {
                startTick = now;

                nextFlickerTick = now + randMicros(500, 500);

                jumpscareTick = now + randMicros(12000, 60000);
            }

            if (!belowMain) {

                if (now >= nextFlickerTick) {
                    whichFrame = (rand() % 4 == 0) ? 1 : 0;

                    nextFlickerTick = now + randMicros(500, 500);
                }

                if (now - startTick >= (u64)12 * sceRtcGetTickResolution()) {
                    belowMain = true;
                    whichFrame = 0;
                }
            }

            if (belowMain) {
                whichFrame = 0;

                if (!music::n_ending::stopped) {
                    music::n_ending::unloadEndingSong();
                    music::n_ending::stopped = true;
                }

                if (now >= jumpscareTick) {
                    initJumpscare();

                    startTick = 0;
                    nextFlickerTick = 0;
                    jumpscareTick = 0;
                }
            }
        }

        void initJumpscare() {
            state::isPowerOut = false;

            image::n_noPower::unloadNoPower();
            sfx::jumpscare::loadJumpscareSound();

            sprite::n_jumpscare::whichJumpscare = 1;
            sprite::n_jumpscare::loadJumpscare();

            state::isJumpscare = true;
        }
    }
}
