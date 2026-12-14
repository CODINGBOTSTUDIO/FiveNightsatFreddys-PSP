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
        inline void drawCheckedSprite(Image *sprite, int srcX, int srcY, int width, int height, int destX, int destY, int options) {
            if (sprite) {
                drawSpriteAlpha(srcX, srcY, width, height, sprite, destX, destY, options);
            } else {
                std::cerr << "Warning: Null sprite passed to drawCheckedSprite!" << std::endl;
            }
        }

        void renderHeads() {
            if (!mustCrash) {
                for (int i = 0; i < 4; ++i) {
                    drawCheckedSprite(sprite::UI::customnight::icons[i], 0, 0, 60, 60, 60 + (i * 100), 80, 0);
                }
            }
        }

        void renderReticle() {
            if (!mustCrash) {
                drawCheckedSprite(sprite::UI::customnight::reticle, 0, 0, 60, 60, actualReticlePosition, 80, 0);
            }
        }

        void renderInstructions() {
            if (!mustCrash) {
                drawCheckedSprite(sprite::UI::customnight::instructions[0], 0, 0, 13, 20, 10, 10, 0);
                drawCheckedSprite(sprite::UI::customnight::instructions[1], 0, 0, 13, 20, 457, 10, 0);
            }
        }

        void renderTitle() {
            if (!mustCrash) {
				drawSpriteAlphaScaled(0, 0, 384, 44, sprite::UI::customnight::title, 160, 25, 0, 0.4f);
            }
        }

        void renderNames() {
			if (mustCrash) return;
			drawSpriteAlphaScaled(0, 0, 149, 44, sprite::UI::customnight::names[0], 60,  55, 0, 0.4f);
			drawSpriteAlphaScaled(0, 0, 150, 34, sprite::UI::customnight::names[1], 160, 55, 0, 0.4f);
			drawSpriteAlphaScaled(0, 0, 124, 34, sprite::UI::customnight::names[2], 265, 55, 0, 0.4f);
			drawSpriteAlphaScaled(0, 0,  97, 42, sprite::UI::customnight::names[3], 370, 55, 0, 0.4f);
		}

        void renderArrows() {
            if (!mustCrash) {
                for (int i = 0; i < 4; ++i) {
                    int xBase = 60 + (i * 100);
					drawSpriteAlphaScaled(0, 0, 34, 52, sprite::UI::customnight::arrows[0], xBase, 160, 0, 0.4f);
					drawSpriteAlphaScaled(0, 0, 34, 52, sprite::UI::customnight::arrows[1], xBase + 48, 160, 0, 0.4f);
                }
            }
        }

        void renderText() {
            if (!mustCrash) {
                for (int i = 0; i < 4; ++i) {
					drawSpriteAlphaScaled(0, 0, 197, 25, sprite::UI::customnight::levelDesc, 60 + (i * 100), 152, 0, 0.25f);
                }
				drawSpriteAlphaScaled(0, 0, 411, 14, sprite::UI::customnight::difficulty, 60, 212, 0, 0.8f);
            }
        }

        void renderLevels() {
			if (mustCrash) return;
			static const int offsetX[4] = { 88, 188, 288, 388 };
			for (int i = 0; i < 4; ++i) {
				const int v = (int)*kLevel[i];
				drawCheckedSprite(text::global::nightNumbersNormal[v % 10], 0, 0, 20, 20, offsetX[i], 160, 0);
				if (v > 9)
					drawCheckedSprite(text::global::nightNumbersNormal[v / 10], 0, 0, 20, 20, offsetX[i] - 15, 160, 0);
			}
		}

        void renderActions() {
            if (!mustCrash) {
                drawCheckedSprite(sprite::UI::customnight::create, 0, 0, 78, 18, 380, 242, 0);
                drawCheckedSprite(sprite::UI::customnight::exit, 0, 0, 69, 18, 10, 242, 0);
            }
        }

        void renderGoldenFreddy() {
			if (!mustCrash) return;
			drawCheckedSprite(sprite::UI::customnight::goldFreddy, 0, 0, 480, 272, 0, 0, 0);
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