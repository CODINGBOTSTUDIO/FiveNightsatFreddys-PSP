#include "included/warning.hpp"
#include "included/menu.hpp"

namespace warning{
    float countdown = 240;
    bool deactivated = false;

	const float TOTAL_FRAMES   = 240.0f;
    const float FADE_DURATION  = 60.0f;

    static bool skipHeld = true;

    void reset(){
        countdown = 240;
        deactivated = false;
        skipHeld = true;
    }

    namespace render{
        void renderWarning(){
            if (deactivated == false){
                int alpha = 255;

                if (countdown > (TOTAL_FRAMES - FADE_DURATION)) {
                    float progress = (TOTAL_FRAMES - countdown) / FADE_DURATION;
                    alpha = (int)(255 * progress);
                }
                else if (countdown < FADE_DURATION) {
                    float progress = countdown / FADE_DURATION;
                    alpha = (int)(255 * progress);
                }

                if (alpha < 0) alpha = 0;
                if (alpha > 255) alpha = 255;

                drawSpriteFadeScaled(0, 0, 465, 124, image::warning::warning, 130, 96, alpha, 0.5f);
            }
        }
    }

    namespace next{
        void initMenu(bool skipDown){
            const bool skipPressed = skipDown && !skipHeld;
            skipHeld = skipDown;
            if (skipPressed && countdown > FADE_DURATION && countdown <= TOTAL_FRAMES - FADE_DURATION) countdown = FADE_DURATION;

            if (countdown <= 0 && deactivated == false){
                deactivated = true;
                state::isWarning = false;

                image::warning::unloadWarning();

                menu::menuCursor::moveCursor();

				menu::rare::toMenu(true);
            }
            else{
                countdown -= 1;
            }
        }
    }
}