#include "included/jumpscare.hpp"
#include "included/office.hpp"

namespace jumpscare{
    int whichFrame = 0;
    int ticks = 0;
    int creepyFrames = 0;
    static Image* shown = nullptr;

    struct Anim{
        int speed;
        int length;
        int scream;
        int count;
        signed char images[31];
    };

    static const Anim anims[5] = {
        { 60, 35,  0, 21, {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,9,10} },
        { 75, 39,  8, 11, {0,1,2,3,4,5,6,7,8,9,10} },
        { 99, 39,  9, 16, {8,9,9,7,2,2,3,1,0,6,5,7,4,8,8,8} },
        { 50, 50,  0, 25, {0,0,1,1,2,3,4,5,6,7,8,9,10,9,8,9,8,8,8,8,8,8,8,8,8} },
        { 50, 62, 14, 31, {0,0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13} }
    };

    void reset(){
        whichFrame = 0;
        ticks = 0;
        creepyFrames = 0;
        shown = nullptr;
    }

    static bool isFreddy2(){
        return (int)sprite::n_jumpscare::whichJumpscare == 5;
    }

    static bool isSingle(){
        return (int)sprite::n_jumpscare::whichJumpscare == 6;
    }

    static const Anim& currentAnim(){
        const int w = (int)sprite::n_jumpscare::whichJumpscare;
        return anims[(w >= 1 && w <= 5) ? w - 1 : 0];
    }

    static Image* currentFrameImage(){
        if (isSingle()) return sprite::n_jumpscare::jumpscareAnim[0];

        const Anim& a = currentAnim();
        whichFrame = a.images[(ticks * a.speed / 100) % a.count];

        Image* img = isFreddy2() ? sprite::n_jumpscare::jumpscareAnim2[whichFrame]
                                 : sprite::n_jumpscare::jumpscareAnim[whichFrame];
        if (img) shown = img;
        return shown;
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
                    sfx::jumpscare::unloadJumpscare2Sound();
                    initDeathScreen();
                }
                return;
            }

            const Anim& a = currentAnim();
            if (ticks == a.scream) sfx::jumpscare::playJumpscareSound();

            ticks += 1;
            if (ticks >= a.length) initDeathScreen();
        }

        void initDeathScreen(){
            state::isJumpscare = false;
            reset();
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