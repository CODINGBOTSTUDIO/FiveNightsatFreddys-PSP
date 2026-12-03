#include "included/newspaper.hpp"

namespace newspaper{
    float countdown = 300;
    bool deactivated = false;

    const float FADE_DURATION = 30.0f;

    void reset(){
        countdown = 300;
        deactivated = false;
    }

    namespace render{
        void renderNewspaper(){
            if (deactivated == false){
                int alpha = 255;

                if (countdown > (300 - FADE_DURATION)) {
                    float progress = (300 - countdown) / FADE_DURATION;
                    alpha = (int)(255 * progress);
                }
                else if (countdown < FADE_DURATION) {
                    float progress = countdown / FADE_DURATION;
                    alpha = (int)(255 * progress);
                }

                if (alpha < 0) alpha = 0;
                if (alpha > 255) alpha = 255;

                drawSpriteFade(0, 0, 480, 272, image::n_newspaper::newspaper, 0, 0, alpha);
            }
        }
    }

    namespace next{
        void initNightinfo(){
            if (countdown <= 0 && deactivated == false){
                deactivated = true;
                state::isNewspaper = false;
                music::menu::unloadMenuMusic();

				sfx::menu::unloadStaticSound();

                state::isNightinfo = true;
            }
            else{
                countdown -= 1;
            }
        }
    }
}