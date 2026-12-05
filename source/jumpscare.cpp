#include "included/jumpscare.hpp"
#include "included/office.hpp"

namespace jumpscare{
    int whichFrame = 0;
    float timePerFrame = 1.3f;
    int creepyFrames = 0;

    void reset(){
        whichFrame = 0;
        timePerFrame = 1.3f;
        creepyFrames = 0;
    }

    static bool isFreddy2(){
        return (int)sprite::n_jumpscare::whichJumpscare == 5;
    }

    static bool isSingle(){
        return (int)sprite::n_jumpscare::whichJumpscare == 6;
    }

    static float framesPerImage(){
        switch ((int)sprite::n_jumpscare::whichJumpscare){
            case 2: return 100.0f / 75.0f;
            case 3: return 100.0f / 99.0f;
            case 4: return 100.0f / 50.0f;
            case 5: return 100.0f / 50.0f;
            default: return 1.3f;
        }
    }

    static int lastFrame(){
        if (isSingle()) return 0;
        return isFreddy2() ? 13 : 10;
    }

    static Image* currentFrameImage(){
        if (isFreddy2()){
            if (whichFrame < 0 || whichFrame > 13) return nullptr;
            return sprite::n_jumpscare::jumpscareAnim2[whichFrame];
        }
        if (whichFrame < 0 || whichFrame > 10) return nullptr;
        return sprite::n_jumpscare::jumpscareAnim[whichFrame];
    }

    namespace render{
        void renderJumpscare(){
            if (sprite::n_jumpscare::loaded == true){
                Image *img = currentFrameImage();
                if (img){
                    drawSpriteAlpha(0, 0, 480, 272, img, 0, 0, 0);
                }
            }
        }
    }

    namespace animate{
        void animateJumpscare(){
            if (isSingle()){
                creepyFrames += 1;
                if (creepyFrames >= 300){
                    sprite::n_jumpscare::unloadJumpscare();
                    sfx::jumpscare::unloadJumpscareSound();
                    sfx::jumpscare::unloadDeadSound();
                    sceKernelExitGame();
                }
                return;
            }

            if (timePerFrame <= 0){
                if (whichFrame == 1){
                    sfx::jumpscare::playJumpscareSound();
                }
                if (whichFrame < lastFrame()){
                    whichFrame += 1;
                }
                else{
                    initDeathScreen();
                    whichFrame = 0;
                }
                timePerFrame = framesPerImage();
            }
            else{
                timePerFrame -= 1;
            }
        }

        void initDeathScreen(){
            state::isJumpscare = false;
            sprite::n_jumpscare::unloadJumpscare();
            office::unloadOfficeResources();
            sfx::jumpscare::unloadJumpscareSound();
            sfx::jumpscare::loadDeadSound();
            sfx::jumpscare::playDeadSound();
            image::n_ending::loadGameOver();
            image::n_ending::loadGoldenFreddy();
            state::isDead = true;
        }
    }
}