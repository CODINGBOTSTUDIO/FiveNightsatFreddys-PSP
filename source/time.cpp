#include "included/time.hpp"
#include "included/menu.hpp"

namespace timegame{
    int gtime = 0;
    float secondsLeft = 90.0f;
    static u64 lastTick = 0;

    void reset(){
        gtime = 0;
        secondsLeft = 90.0f;
        lastTick = 0;
    }

    namespace render{
        void renderTime(){
            if (gtime == 0){
                drawSpriteAlphaScaled(0, 0, 12, 16, text::global::nightNumbersPixel[gtime + 1], 408, 13, 0, 0.8f);
                drawSpriteAlphaScaled(0, 0, 12, 16, text::global::nightNumbersPixel[gtime + 2], 419, 13, 0, 0.8f);
            }
            else{
                drawSpriteAlphaScaled(0, 0, 12, 16, text::global::nightNumbersPixel[gtime], 419, 13, 0, 0.8f);
            }
            drawSpriteAlphaScaled(0, 0, 42, 26, sprite::UI::office::AM, 437, 13, 0, 0.5f);

            drawSpriteAlphaScaled(0, 0, 63, 14, sprite::UI::office::Night, 414, 33, 0, 0.5f);
            drawSpriteAlphaScaled(0, 0, 12, 16, text::global::nightNumbersPixel[save::whichNight], 449, 32, 0, 0.5f);
        }
    }
    namespace update{
        void updateTime() {
            u64 now;
            now = g_frameTick;
            if (lastTick == 0) { lastTick = now; return; }

            float dt = (float)(now - lastTick) / 1000000.0f;
            lastTick = now;
            if (dt > 0.1f) dt = 0.1f;

            secondsLeft -= dt * (menu::cheats::cheat2 ? 2.0f : 1.0f);
            if (secondsLeft > 0.0f) return;

            gtime += 1;
            secondsLeft += 89.0f;

            switch (gtime) {
                case 2:
                    animatronic::bonnie::incrementDifficulty();
                    break;
                case 3: case 4:
                    animatronic::bonnie::incrementDifficulty();
                    animatronic::chika::incrementDifficulty();
                    animatronic::foxy::incrementDifficulty();
                    break;
                case 6:
                    initSixAm();
                    gtime = 0;
                    break;
                default:
                    break;
            }
        }

        void initSixAm(){
			sixam::start();

			office::blackout::cancel();

			ambience::office::unloadAmbience();
			ambience::office::unloadFanSound();
			call::unloadPhoneCalls();
			sfx::office::unloadSfx();

            if (state::isJumpscare){
                sprite::n_jumpscare::unloadJumpscare();
                sfx::jumpscare::unloadJumpscareSound();
                image::global::n_static::loadStatic();
                image::global::n_static2::loadStatic2();
            }

            state::isOffice = false;
            state::isJumpscare = false;

            sixam::saveIt::saveTheData();

			image::n_sixam::loadLayout();

            sfx::sixam::loadSixAm();

            state::isSixAm = true;
        }
    }
}