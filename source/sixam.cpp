#include "included/sixam.hpp"
#include "included/menu.hpp"
#include "included/ending.hpp"
#include "included/transition.hpp"

namespace sixam{
    int whichNumber = 5;
    float delayChange = 150;
    u64 startTick = 0;
    int completedNight = 0;

    static const float ANIM_END   = 6.0f;
    static const float AFTER_ANIM = 200.0f / 60.0f;
    static const float TOTAL      = ANIM_END + AFTER_ANIM;
    static const float FADE_OUT   = 0.9f;
    static constexpr int FADE_IN_FRAMES = 60;

    static bool chimesStarted = false;

    void start(){
        transition::begin(FADE_IN_FRAMES);
    }

    void reset(){
        whichNumber = 5;
        delayChange = 150;
        startTick = 0;
        chimesStarted = false;
    }

    static float elapsedSec(){
        if (transition::active()) return 0.0f;
        u64 now;
        now = g_frameTick;
        if (startTick == 0) startTick = now;
        return (float)(now - startTick) / 1000000.0f;
    }

    namespace saveIt{
        void saveTheData(){
            completedNight = save::whichNight;
            save::saveData();
        }
    }
    namespace render{
		void renderSixAm(){
			static const float HOLD   = 1.0f;
			static const float SLIDE  = 5.0f;
			static const int   DIGIT_X = 200;
			static const int   DIGIT_Y = 108;
			static const int   TRAVEL  = 48;

			const float elapsed = elapsedSec();
			if (!transition::active() && !chimesStarted){
				chimesStarted = true;
				sfx::sixam::playSixAm();
			}

			float t = (elapsed - HOLD) / SLIDE;
			if (t < 0.0f) t = 0.0f;
			if (t > 1.0f) t = 1.0f;

			int offset = (int)(TRAVEL * t + 0.5f);

			if (t < 1.0f)
				drawSpriteFadeScaled(0, 0, 12, 16, text::global::nightNumbersPixel[5], DIGIT_X, DIGIT_Y - offset, 255, 1.8f);

			drawSpriteFadeScaled(0, 0, 12, 16, text::global::nightNumbersPixel[6], DIGIT_X, DIGIT_Y + TRAVEL - offset, 255, 1.8f);

			if (image::n_sixam::layout)
				drawSpriteAlpha(0, 0, 480, 272, image::n_sixam::layout, 0, 0, 0);

			drawSpriteFade(0, 0, 42, 26, sprite::UI::office::AM, 240, 110, 255);

			if (elapsed > TOTAL){
				const float fade = (elapsed - TOTAL) / FADE_OUT;
				transition::darken(fade < 1.0f ? (int)(255.0f * fade) : 255);
			}
		}
    }
    namespace animate{
        void wait(){
            if (delayChange <= 0){
                whichNumber = 6;
            }
            else{
                delayChange -= 1;
            }
        }
    }
    namespace next{
        void wait(){
            if (elapsedSec() < TOTAL + FADE_OUT) return;

			save::whichNight = completedNight;

			switch (completedNight){
				case 5: case 6: case 7:
					clearRest();
					initEnding();
					break;
				default:
					clearRest();
					initNightinfo();
					break;
			}
		}

		void clearRest(){
			office::unloadOfficeResources();
			image::n_sixam::unloadLayout();
			sfx::sixam::unloadSixAm();
		}
		void initEnding(){
			state::isSixAm = false;
			image::n_ending::loadEnding();
			music::n_ending::loadEndingSong();
			ending::start();
			state::isEnding = true;
		}
        void initNightinfo(){
            state::isSixAm = false;

            save::readData();

            sprite::nightinfo::loadNightInfoSprite();
            sfx::sixam::unloadSixAm();
            state::isNightinfo = true;
        }
        void initMenu(){
            state::isSixAm = false;

            save::readData();
            menu::menuCursor::moveCursor();
			menu::rare::toMenu(true);
        }
    }
}