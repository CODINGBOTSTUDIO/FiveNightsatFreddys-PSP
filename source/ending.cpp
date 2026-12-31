#include "included/ending.hpp"
#include "included/menu.hpp"
#include "included/transition.hpp"

namespace ending{
    float waitTime = 900;

    static constexpr int FADE_IN_FRAMES = 120;
    static constexpr int FADE_OUT_FRAMES = 120;

    static int fadeOut = 0;
    static bool songStarted = false;

    void start(){
        transition::begin(FADE_IN_FRAMES);
    }

    void reset(){
        waitTime = 900;
        fadeOut = 0;
        songStarted = false;
    }

    namespace render{
        void renderEnding(){
            drawSpriteAlpha(0, 0, 480, 272, image::n_ending::ending, 0, 0, 0);
            transition::darken(255 * fadeOut / FADE_OUT_FRAMES);
        }
    }

    namespace wait{
        void waitForFrames(){
            if (transition::active()) return;

            if (!songStarted){
                songStarted = true;
                music::n_ending::playEndingSong();
            }

            if (waitTime <= 0){
                if (++fadeOut > FADE_OUT_FRAMES){
                    initMenu();
                    reset();
                }
            }
            else{
                waitTime -= 1;
            }
        }

        void initMenu(){
            state::isEnding = false;

            image::n_ending::unloadEnding();
            music::n_ending::unloadEndingSong();

            save::readData();

            menu::rare::toMenu(false);
        }
    }
}