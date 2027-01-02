#include "included/dead.hpp"
#include "included/office.hpp"
#include "included/menu.hpp"
#include "included/transition.hpp"

namespace dead{
    float waitFrames = 600;
    float gameOverWaitFrames = 600;
    bool showingGameOver = false;

    static constexpr int GAME_OVER_FADE_FRAMES = 60;

    void reset(){
        waitFrames = 600;
        gameOverWaitFrames = 600;
        showingGameOver = false;
		n_goldenEgg::triggered = false;
        n_goldenEgg::crashDelay = 60;
    }

	void setStaticFrames(float frames){
		waitFrames = (frames < 60.0f) ? 60.0f : frames;
	}

    namespace n_static{
        int whichFrameStatic = 0;
        float waitFrames2 = 5;

        void renderStatic(){
            drawSpriteAlpha(0, 0, 480, 272, image::global::n_static::staticFrames[whichFrameStatic], 0, 0, 0);
        }
        void animateStatic(){
            if (waitFrames2 <= 0){
                whichFrameStatic += 1;

                if (whichFrameStatic > 3){
                    whichFrameStatic = 0;
                }

                waitFrames2 = 5;
            }
            else{
                waitFrames2 -= 1;
            }
        }
    }

	namespace n_gameOver {
        void render(){
            if (showingGameOver && !n_goldenEgg::triggered){
                drawSpriteAlpha(0, 0, 480, 272, image::n_ending::gameOver, 0, 0, 0);
            }
        }
    }

	namespace n_goldenEgg {
        bool triggered = false;
        float crashDelay = 60;

        void render(){
            if (triggered){
                drawSpriteAlpha(0, 0, 480, 272, image::n_ending::goldFreddy, 0, 0, 0);
            }
        }

        void update(){
            if (!triggered) return;

            if (crashDelay <= 0){
                sceKernelExitGame();
            }
            else{
                crashDelay -= 1;
            }
        }
    }

    namespace wait{
        void waitForFrames(){
			if (n_goldenEgg::triggered){
                n_goldenEgg::update();
                return;
            }

            if (!showingGameOver){
                if (waitFrames <= 0){
					showingGameOver = true;
					transition::begin(GAME_OVER_FADE_FRAMES);
					sfx::jumpscare::unloadDeadSound();
				}
                else{
                    waitFrames -= 1;
                }
            }
            else if (!transition::active()){
                if (gameOverWaitFrames <= 0){
                    if (rand() % 10000 == 0){
                        triggerGoldenEgg();
                    }
                    else{
                        initMenu();
                        waitFrames = 600;
                        gameOverWaitFrames = 600;
                        showingGameOver = false;
                    }
                }
                else{
                    gameOverWaitFrames -= 1;
                }
            }
        }

		void triggerGoldenEgg(){
			sfx::jumpscare::loadJumpscare2Sound();
			sfx::jumpscare::playJumpscare2Sound();

			n_goldenEgg::triggered = true;
			n_goldenEgg::crashDelay = 60;
		}

        void initMenu(){
            state::isDead = false;

            sfx::jumpscare::unloadDeadSound();

            office::unloadOfficeResources();

			image::n_ending::unloadGameOver();
			image::n_ending::unloadGoldenFreddy();


            image::global::n_static2::loadStatic2();

            save::readData();

            menu::rare::toMenu(false);
        }
    }
}