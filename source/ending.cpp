#include "included/ending.hpp"
#include "included/menu.hpp"

namespace ending{
    float waitTime = 900;

    void reset(){
        waitTime = 900;
    }

    namespace render{
        void renderEnding(){
            drawSpriteAlpha(0, 0, 480, 272, image::n_ending::ending, 0, 0, 0);
        }
    }

    namespace wait{
        void waitForFrames(){
            if (waitTime <= 0){
                initMenu();
                waitTime = 900;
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