#include "included/menu.hpp"
#include "included/options.hpp"
#include "included/perspective.hpp"
#include "included/transition.hpp"

namespace menu{
	static constexpr int CUSTOM_NIGHT_FADE_FRAMES = 34;

    int whichFrame = 0;
	int backgroundAlpha = 255;

	void loadMenuResources(bool loadNightText){
		menuCursor::unlocksMode = false;
		menuCursor::onUnlocks = false;
		menuCursor::optionsMode = false;
		menuCursor::onOptions = false;
		menuCursor::warningMode = false;
		menuCursor::warnSel = 0;
		menuCursor::newGameFrames = 0;
		cheats::cheat1 = cheats::cheat2 = cheats::cheat3 = false;
		cheats::selected = 0;
		plush::selected = 0;
		for (int i = 0; i < 4; ++i) plush::chosen[i] = false;
		save::readData();

        image::menu::loadMenuBackground();
		image::menu::loadStatic2();
		n_static2::reset();
        image::menu::loadLogo();
        image::menu::loadCopyright();
        image::menu::loadTextAndCursor();
        sprite::menu::loadStar();
		sprite::UI::customnight::loadActions();

        if (loadNightText){
            text::global::loadNightText();
        }

        music::menu::loadMenuMusic();
        music::menu::playMenuMusic();
        sfx::menu::loadMenuSfx();
        sfx::menu::loadStaticSound();
        sfx::menu::playStaticSound();
    }

    namespace render {
        void renderBackground() {
            if (whichFrame >= 0 && whichFrame < 4) {
				drawSpriteFade(0, 0, 480, 272, image::menu::menuBackground[whichFrame], 0, 0, backgroundAlpha);
			}
        }

        void animateBackground() {
            static u64 lastTick = 0;
			static const u64 TICK_RESOLUTION = sceRtcGetTickResolution();

			static const u64 INTERVAL_TICKS = (TICK_RESOLUTION * 8ULL) / 100ULL;

			u64 now;
			now = g_frameTick;

			if (lastTick == 0) {
				lastTick = now;
				whichFrame = 0;
				return;
			}

			if (now - lastTick >= INTERVAL_TICKS) {
				lastTick = now;

				int value = rand() % 100;

				if (value == 99)
					whichFrame = 3;
				else if (value == 98)
					whichFrame = 2;
				else if (value == 97)
					whichFrame = 1;
				else
					whichFrame = 0;
			}
		}

		void animateBackgroundAlpha() {
			static u64 lastAlphaTick = 0;
			static const u64 TICK_RESOLUTION = sceRtcGetTickResolution();

			static const u64 ALPHA_INTERVAL_TICKS = (TICK_RESOLUTION * 30ULL) / 100ULL;

			u64 now;
			now = g_frameTick;

			if (lastAlphaTick == 0) {
				lastAlphaTick = now;
				backgroundAlpha = 255;
				return;
			}

			if (now - lastAlphaTick >= ALPHA_INTERVAL_TICKS) {
				lastAlphaTick = now;
				backgroundAlpha = 255 - (rand() % 250);
			}
		}

        void renderLogo() {
            drawSpriteAlphaScaled(0, 0, 201, 212, image::menu::logo, 64, 30, 0, 0.38f);
        }

        void renderCopyright() {
            drawSpriteAlphaScaled(0, 0, 226, 14, image::menu::copyright, 358, 258, 0, 0.52f);
        }

        void renderTip() {
            if (!image::menu::tip) return;
            drawSpriteAlphaScaled(0, 0, 336, 21, image::menu::tip, 175, 255, 0, 0.52f);
        }

        void renderStars() {
            const int startX = 64;
            const int starSpacing = 28;

            for (int i = 0; i < save::starAmount && i < 3; ++i) {
                drawSpriteAlphaScaled(0, 0, 57, 55, sprite::menu::star, startX + i * starSpacing, 117, 0, 0.38f);
            }
        }
    }

    namespace n_static{
        int whichFrameStatic = 0;
		float waitFrames2 = 2;
		int staticAlpha = 100;

		static u64 lastAlphaTick = 0;
		static const u64 ALPHA_INTERVAL_MICROS = 90000ULL;

		void renderStatic() {
			if (whichFrameStatic < 0 || whichFrameStatic >= 8)
				return;

			drawSpriteFade(0, 0, 480, 272, image::global::n_static::staticFrames[whichFrameStatic], 0, 0, 255 - staticAlpha);
		}

		void animateStatic() {
			if (waitFrames2 <= 0) {
				whichFrameStatic++;

				if (whichFrameStatic > 7)
					whichFrameStatic = 0;

				waitFrames2 = 2;
			} else {
				waitFrames2--;
			}

			u64 now;
			now = g_frameTick;

			if (lastAlphaTick == 0 || now - lastAlphaTick >= ALPHA_INTERVAL_MICROS) {
				lastAlphaTick = now;
				staticAlpha = 255 - (50 + (rand() % 100));
			}
		}
	}

	namespace n_static2 {
		static int  frame   = 0;
		static bool visible = false;
		static int  alpha   = 155;

		static u64 lastFrameTick = 0, lastAlphaTick = 0, lastVisTick = 0;

		static const u64 FRAME_INTERVAL_MICROS = 100000ULL;
		static const u64 ALPHA_INTERVAL_MICROS =  80000ULL;
		static const u64 VIS_INTERVAL_MICROS   = 300000ULL;

		void reset() {
			frame = 0; visible = false; alpha = 155;
			lastFrameTick = lastAlphaTick = lastVisTick = 0;
		}

		void animate() {
			u64 now;
			now = g_frameTick;

			if (lastFrameTick == 0) {
				lastFrameTick = lastAlphaTick = lastVisTick = now;
				return;
			}

			if (now - lastFrameTick >= FRAME_INTERVAL_MICROS) {
				lastFrameTick = now;
				frame = (frame + 1) & 7;
			}

			if (now - lastAlphaTick >= ALPHA_INTERVAL_MICROS) {
				lastAlphaTick = now;
				alpha = 255 - (100 + (rand() % 100));
			}

			if (now - lastVisTick >= VIS_INTERVAL_MICROS) {
				lastVisTick = now;
				visible = (rand() % 3 == 1);
			}
		}

		void render() {
			if (!visible) return;
			Image* img = image::menu::static2Frames[frame];
			if (!img) return;
			drawSpriteFade(0, 0, 480, 272, img, 0, 0, alpha);
		}
	}

	namespace cheats{
		bool cheat1 = false;
		bool cheat2 = false;
		bool cheat3 = false;
		int selected = 0;

		bool isOn(int i){
			return i == 0 ? cheat1 : (i == 1 ? cheat2 : cheat3);
		}
		void toggle(int i){
			if (i == 0) cheat1 = !cheat1;
			else if (i == 1) cheat2 = !cheat2;
			else cheat3 = !cheat3;
		}
	}

	namespace plush{
		int selected = 0;
		bool chosen[4] = {false, false, false, false};
	}

	namespace rare{
		bool loadNightText = false;
		int frame = 0;

		bool roll(){
			return (rand() % 1000) == 0;
		}

		void toMenu(bool nightText){
			if (roll()){
				loadNightText = nightText;
				frame = 0;
				image::menu::loadRareScreen();
				state::isRare = true;
			} else {
				loadMenuResources(nightText);
				state::isMenu = true;
			}
		}

		void render(){
			Image* img = (frame < 570) ? image::menu::rareScreen[0] : image::menu::rareScreen[1];
			if (img) drawSpriteAlpha(0, 0, 480, 272, img, 0, 0, 0);
		}

		void update(){
			frame++;
			if (frame >= 600){
				image::menu::unloadRareScreen();
				loadMenuResources(loadNightText);
				state::isRare = false;
				state::isMenu = true;
			}
		}
	}

    namespace menuCursor{
        int cursorPos = 0;
		int cursorLimit = 1;
		int posY = 155;
		bool unlocksMode = false;
		bool onUnlocks = false;
		bool optionsMode = false;
		bool onOptions = false;
		bool warningMode = false;
		int warnSel = 0;
		int newGameFrames = 0;

		static const int cursorY[4] = {153, 180, 210, 235};

		inline void updateCursorLimit() {

			cursorLimit = 1;
			if (save::mode1Unlocked) cursorLimit = 2;
			if (save::mode2Unlocked) cursorLimit = 3;
		}

        void moveCursor() {
            updateCursorLimit();

			if (cursorPos < 0) cursorPos = 0;
			if (cursorPos > cursorLimit) cursorPos = cursorLimit;

			posY = cursorY[cursorPos];
		}

        void select() {
            switch (cursorPos) {
                case 0:
					if (save::whichNight >= 2){
						warningMode = true;
						warnSel = 1;
					} else {
						startNewGame();
					}
                    break;
                case 1:
                    initNightinfo();
                    break;

                case 2:
                    initNightinfo();
                    save::whichNight = 6;
                    break;

                case 3:
                    initCustomNight();
                    break;

                default:
                    break;
            }
        }

        void renderCursor(){
            drawSpriteAlphaScaled(0, 0, 204, 34, image::menu::selectionText[0], 64, 178, 0, 0.38f);
			drawSpriteAlphaScaled(0, 0, 203, 33, image::menu::selectionText[1], 64, 153, 0, 0.38f);

			if (save::mode1Unlocked)
				drawSpriteAlphaScaled(0, 0, 227, 44, image::menu::selectionText[2], 64, 208, 0, 0.38f);

			if (save::mode2Unlocked)
				drawSpriteAlphaScaled(0, 0, 306, 44, image::menu::selectionText[3], 64, 233, 0, 0.38f);

			if (cursorPos == 1 && !onUnlocks && !onOptions) {
				drawSpriteAlphaScaled(0, 0, 63, 22, text::global::Night, 64, 195, 0, 0.5f);
				drawSpriteAlphaScaled(0, 0, 20, 20, text::global::nightNumbersNormal[save::whichNight], 102, 194, 0, 0.5f);
			}

			drawSpriteAlphaScaled(0, 0, 170, 34, image::menu::selectionText[4], 397, 234, 0, 0.38f);

			drawSpriteAlphaScaled(0, 0, 140, 34, image::menu::optionsButton, 397, 207, 0, 0.46f);

			if (onOptions){
				drawSpriteAlphaScaled(0, 0, 43, 26, image::menu::selectionCursor, 368, 210, 0, 0.43f);
			} else if (onUnlocks){
				drawSpriteAlphaScaled(0, 0, 43, 26, image::menu::selectionCursor, 368, 235, 0, 0.43f);
			} else {
				drawSpriteAlphaScaled(0, 0, 43, 26, image::menu::selectionCursor, 34, posY, 0, 0.43f);
			}
		}

        void initUnlocks(){
            unlocksMode = true;
            onUnlocks = false;
        }

        void initOptions(){
            optionsMode = true;
            onOptions = false;
            options::selected = 0;
            perspective::load();
        }

        void startNewGame(){
            warningMode = false;
            newGameFrames = 1;
            save::newGame();
        }

        void initNewspaper(){
            state::isMenu = false;
			image::menu::unloadMenuBackground();
			image::menu::unloadStatic2();
			image::menu::unloadLogo();
			image::menu::unloadCopyright();
			image::menu::unloadTextAndCursor();
			sprite::menu::unloadStar();
			sprite::UI::customnight::unloadActions();

			image::n_newspaper::loadNewsPaper();
			sprite::nightinfo::loadNightInfoSprite();

			state::isNewspaper = true;
		}

        void initNightinfo(){
            state::isMenu = false;
            image::menu::unloadMenuBackground();
			image::menu::unloadStatic2();
            image::menu::unloadLogo();
            image::menu::unloadCopyright();
            image::menu::unloadTextAndCursor();
            music::menu::unloadMenuMusic();
			sfx::menu::unloadMenuSfx();
			sfx::menu::unloadStaticSound();
            sprite::menu::unloadStar();
			sprite::UI::customnight::unloadActions();

            sprite::nightinfo::loadNightInfoSprite();
            state::isNightinfo = true;
        }

        void initCustomNight(){
            transition::begin(CUSTOM_NIGHT_FADE_FRAMES);

            state::isMenu = false;
            image::menu::unloadMenuBackground();
			image::menu::unloadStatic2();
            image::menu::unloadLogo();
            image::menu::unloadCopyright();
            sprite::menu::unloadStar();

            sprite::UI::customnight::loadIcons();
            sprite::UI::customnight::loadReticle();
            sprite::UI::customnight::loadInstructions();
            sprite::UI::customnight::loadTitle();
            sprite::UI::customnight::loadArrows();
            sprite::UI::customnight::loadText();
            sprite::UI::customnight::loadNames();

            state::isCustomNight = true;
        }
    }
}

