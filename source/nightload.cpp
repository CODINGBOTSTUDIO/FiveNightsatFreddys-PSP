#include "included/nightload.hpp"
#include "included/office.hpp"
#include "included/power.hpp"
#include "included/animatronic.hpp"
#include "included/mixer.hpp"

namespace nightload{
    float countdown = 150;
    bool officeObjectsLoaded = false;
    bool isLoading = false;
    bool deactivated = false;
	bool loaded = false;
	bool firstFrameShown = false;
	static bool foxyRunKick = false;

    void reset(){
        countdown = 150;
        officeObjectsLoaded = false;
        isLoading = false;
        deactivated = false;
		loaded = false;
		firstFrameShown = false;
		foxyRunKick = false;
    }

    namespace render{
        void renderClock(){
            if (sprite::nightinfo::clock != nullptr) {
                drawSpriteAlphaScaled(0, 0, 40, 40, sprite::nightinfo::clock, 440, 230, 0, 0.5f);
            } else {
                std::cerr << "Error: sprite::nightinfo::clock is null." << std::endl;
            }
        }
    }

    namespace next{
        void loadOffice(){
            if (officeObjectsLoaded == false && isLoading == false){
                isLoading = true;

                office::loadOfficeResources();

                power::update::setDrainTime();

                office::main::setX();

                animatronic::setDefault();

                call::resetMuteTimer();

                officeObjectsLoaded = true;
            } else if (officeObjectsLoaded && !sprite::UI::office::camsPreloaded()){
                sprite::UI::office::preloadCamsStep(2);
                if (sprite::UI::office::camsPreloaded() && !foxyRunKick){
                    foxyRunKick = true;
                    if (!mixerIsLowMem() && !sprite::UI::office::foxyRunLoaded){
                        sprite::UI::office::foxyRunWanted = true;
                        animatronic::setReload();
                    }
                }
            }
		}

        void initOffice(){
            state::isNightload = false;

            sprite::nightinfo::unloadNightInfoSprite();

            ambience::office::playAmbience();
            ambience::office::playFanSound();
            call::playPhoneCalls();

            state::isOffice = true;
        }
    }
}