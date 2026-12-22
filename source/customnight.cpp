#include "included/customnight.hpp"

namespace customnight{
    float reticlePosition = 0;
    float actualReticlePosition;
    std::string editing = "freddy";

    float crashDelay = 300;
    bool mustCrash = false;

    void reset(){
		reticlePosition = 0;
		actualReticlePosition = 60;
		mustCrash = false;
		crashDelay = 300;
	}

	static float* const kLevel[4] = {
		&animatronic::freddy::totalLevel,
		&animatronic::bonnie::totalLevel,
		&animatronic::chika::totalLevel,
		&animatronic::foxy::totalLevel
	};

    namespace render {
        void renderHeads() {
            if (!mustCrash) {
                for (int i = 0; i < 4; ++i) {
                    drawSpriteAlpha(0, 0, 60, 60, sprite::UI::customnight::icons[i], 60 + (i * 100), 86, 0);
                }
            }
        }

        void renderReticle() {
            if (!mustCrash) {
                drawSpriteAlpha(0, 0, 60, 60, sprite::UI::customnight::reticle, actualReticlePosition, 86, 0);
            }
        }

        void renderInstructions() {
            if (!mustCrash) {
                drawSpriteAlpha(0, 0, 13, 20, sprite::UI::customnight::instructions[0], 10, 10, 0);
                drawSpriteAlpha(0, 0, 13, 20, sprite::UI::customnight::instructions[1], 457, 10, 0);
            }
        }

        void renderTitle() {
            if (!mustCrash) {
				drawSpriteAlphaScaled(0, 0, 384, 44, sprite::UI::customnight::title, 175, 40, 0, 0.35f);
            }
        }

        void renderNames() {
			if (mustCrash) return;
			drawSpriteAlphaScaled(0, 0, 149, 44, sprite::UI::customnight::names[0], 65,  64, 0, 0.35f);
			drawSpriteAlphaScaled(0, 0, 150, 34, sprite::UI::customnight::names[1], 165, 64, 0, 0.35f);
			drawSpriteAlphaScaled(0, 0, 124, 34, sprite::UI::customnight::names[2], 270, 64, 0, 0.35f);
			drawSpriteAlphaScaled(0, 0,  97, 42, sprite::UI::customnight::names[3], 375, 64, 0, 0.35f);
		}

        void renderArrows() {
            if (!mustCrash) {
                for (int i = 0; i < 4; ++i) {
                    int xBase = 60 + (i * 100);
					drawSpriteAlphaScaled(0, 0, 34, 52, sprite::UI::customnight::arrows[0], xBase, 173, 0, 0.4f);
					drawSpriteAlphaScaled(0, 0, 34, 52, sprite::UI::customnight::arrows[1], xBase + 48, 173, 0, 0.4f);
                }
            }
        }

        void renderText() {
            if (!mustCrash) {
                for (int i = 0; i < 4; ++i) {
					drawSpriteAlphaScaled(0, 0, 197, 25, sprite::UI::customnight::levelDesc, 60 + (i * 100), 160, 0, 0.31f);
                }
				drawSpriteAlphaScaled(0, 0, 411, 14, sprite::UI::customnight::difficulty, 60, 225, 0, 0.8f);
            }
        }

        void renderLevels() {
			if (mustCrash) return;
			static const int offsetX[4] = { 88, 188, 288, 388 };
			for (int i = 0; i < 4; ++i) {
				const int v = (int)*kLevel[i];
				drawSpriteAlpha(0, 0, 20, 20, text::global::nightNumbersNormal[v % 10], offsetX[i], 173, 0);
				if (v > 9)
					drawSpriteAlpha(0, 0, 20, 20, text::global::nightNumbersNormal[v / 10], offsetX[i] - 15, 173, 0);
			}
		}

        void renderActions() {
            if (!mustCrash) {
                drawSpriteAlphaScaled(0, 0, 147, 34, sprite::UI::customnight::create, 380, 242, 0, 0.5f);
                drawSpriteAlphaScaled(0, 0, 115, 34, sprite::UI::customnight::exit, 25, 242, 0, 0.5f);
            }
        }

        void renderGoldenFreddy() {
			if (!mustCrash) return;
			drawSpriteAlpha(0, 0, 480, 272, sprite::UI::customnight::goldFreddy, 0, 0, 0);
			if (crashDelay <= 0) sceKernelExitGame();
			else                 crashDelay -= 1;
		}
    }

    namespace edit {
        void plus() {
			if (mustCrash) return;
			float& v = *kLevel[(int)reticlePosition];
			if (v < 20) v += 1;
		}
		void minus() {
			if (mustCrash) return;
			float& v = *kLevel[(int)reticlePosition];
			if (v > 0) v -= 1;
		}
	}

	namespace reticle {
		void moveReticleLeft()  { if (!mustCrash && reticlePosition > 0) reticlePosition -= 1; }
		void moveReticleRight() { if (!mustCrash && reticlePosition < 3) reticlePosition += 1; }
		void updatePosition()   { if (!mustCrash) actualReticlePosition = 60.0f + 100.0f * reticlePosition; }
    }

    namespace actions{
		static void unloadScreen(){
			sprite::UI::customnight::unloadIcons();
			sprite::UI::customnight::unloadReticle();
			sprite::UI::customnight::unloadInstructions();
			sprite::UI::customnight::unloadTitle();
			sprite::UI::customnight::unloadArrows();
			sprite::UI::customnight::unloadText();
			sprite::UI::customnight::unloadNames();
			sprite::UI::customnight::unloadGoldenFreddy();
		}

		void create(){
			if (mustCrash) return;

			const int f = (int)animatronic::freddy::totalLevel;
			const int b = (int)animatronic::bonnie::totalLevel;
			const int c = (int)animatronic::chika::totalLevel;
			const int x = (int)animatronic::foxy::totalLevel;

			if (f == 1 && b == 9 && c == 8 && x == 7){
				mustCrash = true;
				crashDelay = 300;
				unloadScreen();
				sprite::UI::customnight::loadGoldenFreddy();
				sfx::jumpscare::loadJumpscare2Sound();
				sfx::jumpscare::playJumpscare2Sound();
			}
			else{
				animatronic::setCustomAILevels(b, c, x, f);
				save::whichNight = 7;
				state::isCustomNight = false;

				music::menu::unloadMenuMusic();
				sfx::menu::unloadMenuSfx();
				sfx::menu::unloadStaticSound();
				image::menu::unloadTextAndCursor();

				unloadScreen();
				sprite::nightinfo::loadNightInfoSprite();
				state::isNightinfo = true;
			}
		}

		void exit(){
			if (mustCrash) return;
			if (save::whichNight > 5) save::readData();
			state::isCustomNight = false;

			unloadScreen();

			image::menu::loadMenuBackground();
			image::menu::loadLogo();
			image::menu::loadCopyright();
			sprite::menu::loadStar();
			image::menu::loadStatic2();

			menu::menuCursor::moveCursor();
			state::isMenu = true;
		}
	}
}