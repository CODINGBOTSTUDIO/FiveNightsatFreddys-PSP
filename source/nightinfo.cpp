#include "included/nightinfo.hpp"
#include <psprtc.h>

namespace nightinfo{
    float countdown = 150;
    bool nightObjectsLoaded = false;
    bool isLoading = false;
    bool deactivated = false;
    bool loadedMain = false;

	const float FADE_DURATION = 30.0f;

    void reset(){
        countdown = 150;
        nightObjectsLoaded = false;
        isLoading = false;
        deactivated = false;
        loadedMain = false;
    }

    namespace n_static2 {
		int whichFrame = 0;
		bool finished = false;
		bool active = false;
		u64 lastFrameTick = 0;

		static const u64 FRAME_INTERVAL_MICROS = 16667ULL;

		void begin(){
			whichFrame = 0;
			finished = false;
			lastFrameTick = 0;
			active = true;
		}

		void render(){
			if (active && !finished){
				drawSpriteAlpha(0, 0, 480, 272, image::global::n_static2::static2Frames[whichFrame], 0, 0, 0);
			}
		}

		void animate(){
			if (!active || finished) return;

			u64 now;
			sceRtcGetCurrentTick(&now);

			if (lastFrameTick == 0){
				lastFrameTick = now;
				return;
			}

			if (now - lastFrameTick >= FRAME_INTERVAL_MICROS){
				lastFrameTick = now;
				whichFrame += 1;

				if (whichFrame > 10){
					finished = true;
					active = false;
				}
			}
		}
	}

    namespace render{
        void renderNightinfo() {
            int alpha = 255;
			if (countdown < FADE_DURATION) {
				alpha = (int)(255.0f * (countdown / FADE_DURATION));
				if (alpha < 0) alpha = 0;
				if (alpha > 255) alpha = 255;
			}

			if (sprite::nightinfo::info != nullptr) {
				drawSpriteFade(0, 0, 113, 48, sprite::nightinfo::info, 185, 100, alpha);
			}
			if (text::global::nightNumbersPixel[save::whichNight] != nullptr) {
				drawSpriteFade(0, 0, 12, 16, text::global::nightNumbersPixel[save::whichNight], 182, 132, alpha);
			}

			int symIdx = (save::whichNight >= 4) ? 3 : (save::whichNight - 1);
			if (symIdx >= 0 && symIdx <= 3 && text::global::symbols2[symIdx] != nullptr) {
				drawSpriteFade(0, 0, 30, 17, text::global::symbols2[symIdx], 193, 131, alpha);
			}

			n_static2::render();
		}
    }
    namespace next{
		void loadNightload(){
			if (nightObjectsLoaded == false && isLoading == false){
				isLoading = true;

				if (image::n_newspaper::loaded == true){
					image::n_newspaper::unloadNewsPaper();
				}

				image::global::n_static2::loadStatic2();
				n_static2::begin();

				sfx::office::loadSfx();
				sfx::office::playSwitch();

				nightObjectsLoaded = true;
			}
        }
        void initNightload(){
            if (countdown <= 0 && nightObjectsLoaded == true && deactivated == false){
                state::isNightinfo = false;

				sfx::menu::unloadMenuSfx();
                state::isNightload = true;
            }
            else{
                if (nightObjectsLoaded || countdown > FADE_DURATION){
					countdown -= 1;
				}
            }
        }
    }
}