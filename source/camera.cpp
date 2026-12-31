#include "included/camera.hpp"
#include "included/menu.hpp"

namespace camera{
    int whichCamera;
	int whichButton;
    bool isUsing = false;

    bool opening = false;
    bool closing = false;

    int whichFrame;
    float waitFrames = 1;
    float delay = 4;

    int reticleX = 353;
    int reticleY = 115;

    office::ButtonState buttonState = office::ButtonState::Up;

    void reset(){
        whichCamera = 0;
		whichButton = 0;

        isUsing = false;
        animatronic::usingCams = false;
        opening = false;
        closing = false;

        whichFrame = 0;
        waitFrames = 1;
        delay = 4;

        reticleX = 353;
        reticleY = 115;

        buttonState = office::ButtonState::Up;

		recording::visible = true;
		recording::resetBlink();

		flicker2a::reset();
		interference::reset();
    }

	namespace pan {
		float x = 0.0f;
		int dir = 1;
		float pauseLeft = 0.0f;

		static u64 lastTick = 0;

		static const float SCALE = 604.0f / 1600.0f;
		static const float MAX_X = 320.0f * SCALE;

		static const float SPEED = (320.0f / 5.3f) * SCALE;

		static const float PAUSE = 1.67f;

		void reset() {
			x = 0.0f;
			dir = 1;
			pauseLeft = 0.0f;
			lastTick = 0;
		}

		void update() {
			u64 now;
			now = g_frameTick;

			if (lastTick == 0) {
				lastTick = now;
				return;
			}

			float dt = (float)(now - lastTick) / 1000000.0f;
			lastTick = now;

			if (dt > 0.1f)
				dt = 0.1f;

			if (pauseLeft > 0.0f) {
				pauseLeft -= dt;

				if (pauseLeft < 0.0f)
					pauseLeft = 0.0f;

				return;
			}

			x += dir * SPEED * dt;

			if (x >= MAX_X) {
				x = MAX_X;
				dir = -1;
				pauseLeft = PAUSE;
			}
			else if (x <= 0.0f) {
				x = 0.0f;
				dir = 1;
				pauseLeft = PAUSE;
			}
		}

		void draw(Image* left, Image* right) {
			int scroll = (int)x;

			if (left)
				drawSpriteAlpha(0, 0, 480, 272, left, -scroll, 0, 0);

			if (right)
				drawSpriteAlpha(0, 0, 124, 272, right, 480 - scroll, 0, 0);
		}
	}

	namespace flicker2a {
		bool off = false;

		void reset() {
			off = false;
		}

		void update() {
			const bool blink = rand() % 10 < 3;
			const bool bonnieHere = (int)sprite::UI::office::bonniePosition == 3;
			off = blink != bonnieHere;
		}
	}

    namespace render {
        void renderCamFlip() {
            if (closing || opening)
				drawSpriteAlpha(0, 0, 480, 272, sprite::UI::office::camFlip[whichFrame], 0, 0, 0);
        }

        void renderCamera() {
			if (!isUsing || closing) return;

			if (interference::feedHidden()){
				interference::renderFeed();
				return;
			}

			if (whichCamera == 3 && sprite::UI::office::foxyRunFrame >= 0){
				const int f = sprite::UI::office::foxyRunFrame;
				Image* fr = sprite::UI::office::foxyRun[f];
				if (fr){
					Image* frr = sprite::UI::office::foxyRunRight[f];
					if (!frr) frr = sprite::UI::office::camsRight[whichCamera];
					pan::draw(fr, frr);
					return;
				}
			}

			Image* left  = sprite::UI::office::cams[whichCamera];
			Image* right = sprite::UI::office::camsRight[whichCamera];

			if (whichCamera == 3 && flicker2a::off && sprite::UI::office::cam2aFlicker)
				left = sprite::UI::office::cam2aFlicker;

			if (Image* twitch = sprite::UI::office::camTwitchImage(whichCamera))
				left = twitch;

			if (!left) return;

			bool fixedView = (whichCamera == 5 || whichCamera == 9);
			if (fixedView) drawSpriteAlpha(0, 0, 480, 272, left, 0, 0, 0);
			else           pan::draw(left, right);
		}

        void renderUi() {
            if (!isUsing || closing) return;

			drawSpriteAlpha(0, 0, 480, 272, sprite::UI::office::camBorder, 0, 0, 0);
			Image* camMapImg = sprite::UI::office::camMap2
				? (iconBlink::showSelected ? sprite::UI::office::camMap : sprite::UI::office::camMap2)
				: sprite::UI::office::camMap;
			drawSpriteAlphaScaled(0, 0, 160, 160, camMapImg, 320, 118, 0, 0.945f);

			if (camera::recording::visible)
				drawSpriteAlphaScaled(0, 0, 25, 25, sprite::UI::office::recording, 25, 20, 0, 0.75f);

			if (whichCamera >= 0 && whichCamera < 11) {
				static const int camNameWidths[11]  = { 217, 239, 228, 192, 305, 284, 192, 305, 195, 151, 196 };
				static const int camNameHeights[11] = {  26,  26,  24,  26,  26,  26,  26,  26,  26,  26,  26 };

				drawSpriteAlphaScaled(0, 0, camNameWidths[whichCamera], camNameHeights[whichCamera], sprite::UI::office::camNames[whichCamera], 320, 111, 0, 0.4f);
			}

			static const struct { int x; int y; } buttonPositions[11] = {
				{358, 125}, {349, 146}, {338, 177}, {359, 222},
				{359, 238}, {327, 213}, {399, 222}, {399, 238},
				{312, 156}, {438, 207}, {437, 160}
			};

			for (int i = 0; i < 11; ++i) {
				const bool selected = (i == whichCamera && buttonBlink::showSelected);
				Image* img = selected ? sprite::UI::office::camButtonsSelected[whichButton]
									  : sprite::UI::office::camButtons[i];
				drawSpriteAlphaScaled(0, 0, 60, 40, img, buttonPositions[i].x, buttonPositions[i].y, 0, 0.41f);
			}

			if (menu::cheats::cheat3 && sprite::UI::office::mapIcons){
				auto camOf = [](float pos, int kind) -> int {
					switch (kind){
						case 0:
							switch ((int)pos){
								case 0: return 0;  case 1: return 1;  case 2: return 10;
								case 3: return 9;  case 4: return 6;  case 5: return 7;
								default: return -1;
							}
						case 1:
							switch ((int)pos){
								case 0: return 0;  case 1: return 1;  case 3: return 3;
								case 4: return 5;  case 5: return 4;  case 7: return 8;
								default: return -1;
							}
						default:
							switch ((int)pos){
								case 0: return 0;  case 1: return 1;
								case 3: case 4: return 6;  case 5: return 7;
								case 7: case 8: return 10; case 9: return 9;
								default: return -1;
							}
					}
				};
				int cams[4] = {
					camOf(sprite::UI::office::freddyPosition, 0),
					camOf(sprite::UI::office::bonniePosition, 1),
					camOf(sprite::UI::office::chicaPosition,  2),
					(!animatronic::foxy::atDoor && animatronic::foxy::position < 3) ? 2 : -1
				};

				const bool bonnieAtDoor = (int)animatronic::bonnie::position == 6 && !animatronic::bonnie::inOffice;
				const bool chicaAtDoor  = (int)animatronic::chika::position  == 6 && !animatronic::chika::inOffice;
				const bool foxyLeftCove = !animatronic::foxy::atDoor && animatronic::foxy::position >= 3;

				const struct { bool show; int x; int y; } offCamera[4] = {
					{animatronic::freddy::inOffice, 376, 252},
					{bonnieAtDoor,                  376, 232},
					{chicaAtDoor,                   416, 232},
					{foxyLeftCove,                  356, 203}
				};

				auto camCount = [&](int cam) {
					int n = 0;
					for (int j = 0; j < 4; j++) if (cams[j] == cam) n++;
					return n;
				};

				for (int i = 0; i < 4; i++){
					if (offCamera[i].show){
						drawSpriteAlphaScaled(0, i * 21, 47, 23, sprite::UI::office::mapIcons, offCamera[i].x, offCamera[i].y, 0, 0.5f);
						continue;
					}
					if (cams[i] < 0) continue;
					int slot = 0;
					for (int j = 0; j < i; j++) if (cams[j] == cams[i]) slot++;

					const int bx = buttonPositions[cams[i]].x;
					const int by = buttonPositions[cams[i]].y;
					const int count = camCount(cams[i]);

					int ix, iy;
					if (count == 1){
						ix = bx + 17;
						if (ix + 18 > 480) ix = 480 - 18;
						iy = by + 2;
					} else if (count == 3){
						ix = bx + 17;
						if (ix + 18 > 480) ix = 480 - 18;
						iy = by - 2 + slot * 10;
					} else {
						ix = bx + 17;
						if (ix + 18 > 480) ix = 480 - 18;
						iy = by - 3 + slot * 10;
					}
					if (i == 0 && chicaAtDoor){
						if (cams[i] == 6) iy -= 4;
						else if (cams[i] == 7) iy += 4;
					}
					drawSpriteAlphaScaled(0, i * 21, 47, 23, sprite::UI::office::mapIcons, ix, iy, 0, 0.5f);
				}
			}
		}
    }

	namespace recording {
		bool visible = true;
		static u64 lastToggleTick = 0;
		static const u64 BLINK_INTERVAL_MICROS = 1000000ULL;

		void update(){
			u64 now;
			now = g_frameTick;

			if (lastToggleTick == 0){
				lastToggleTick = now;
				return;
			}

			if (now - lastToggleTick >= BLINK_INTERVAL_MICROS){
				visible = !visible;
				lastToggleTick = now;
			}
		}

		void resetBlink(){
			visible = true;
			lastToggleTick = 0;
		}
	}

	namespace buttonBlink {
		bool showSelected = true;
		static u64 lastToggleTick = 0;
		static const u64 BLINK_INTERVAL_MICROS = 500000ULL;

		void update(){
			u64 now;
			now = g_frameTick;

			if (lastToggleTick == 0){
				lastToggleTick = now;
				return;
			}

			if (now - lastToggleTick >= BLINK_INTERVAL_MICROS){
				showSelected = !showSelected;
				lastToggleTick = now;
			}
		}

		void reset(){
			showSelected = true;
			lastToggleTick = 0;
		}
	}
	
	namespace iconBlink {
		bool showSelected = true;
		static u64 lastToggleTick = 0;
		static const u64 BLINK_INTERVAL_MICROS = 1000000ULL;

		void update(){
			u64 now;
			now = g_frameTick;

			if (lastToggleTick == 0){
				lastToggleTick = now;
				return;
			}

			if (now - lastToggleTick >= BLINK_INTERVAL_MICROS){
				showSelected = !showSelected;
				lastToggleTick = now;
			}
		}

		void reset(){
			showSelected = true;
			lastToggleTick = 0;
		}
	}

	namespace n_static{
        int whichFrameStatic = 0;
		float waitFrames2 = 2;
		int staticAlpha = 192;

		void renderStatic() {
			if (whichFrameStatic < 0 || whichFrameStatic >= 8)
				return;

			if (isUsing == true && closing == false){
				drawSpriteFade(0, 0, 480, 272, image::global::n_static::staticFrames[whichFrameStatic], 0, 0, 255 - staticAlpha);
			}
		}

		static int  coin = 0;
		static u64  lastCoinTick = 0;

		void animateStatic() {
			if (waitFrames2 <= 0) {
				whichFrameStatic++;
				if (whichFrameStatic > 7) whichFrameStatic = 0;
				waitFrames2 = 2;
			} else {
				waitFrames2--;
			}

			u64 now;
			now = g_frameTick;
			if (lastCoinTick == 0 || now - lastCoinTick >= 1000000ULL) {
				lastCoinTick = now;
				coin = rand() % 3;
			}

			staticAlpha = 150 + rand() % 50 + coin * 15;
		}
	}

	namespace n_static2 {
		int whichFrame = 0;
		bool active = false;
		u64 lastFrameTick = 0;

		static const u64 FRAME_INTERVAL_MICROS = 16667ULL;

		void trigger(){
			whichFrame = 0;
			lastFrameTick = 0;
			active = true;
		}

		void render(){
			if (active && isUsing && !closing){
				drawSpriteAlpha(0, 0, 480, 272, image::global::n_static2::static2Frames[whichFrame], 0, 0, 0);
			}
		}

		void animate(){
			if (!active) return;

			u64 now;
			now = g_frameTick;

			if (lastFrameTick == 0){
				lastFrameTick = now;
				return;
			}

			if (now - lastFrameTick >= FRAME_INTERVAL_MICROS){
				lastFrameTick = now;
				whichFrame += 1;

				if (whichFrame > 10){
					active = false;
				}
			}
		}
	}

	namespace interference {
		static const float BURST_SECONDS = 5.0f;
		static float timer = 0.0f;
		static u64   lastTick = 0;

		static int lastBonnie = -1;
		static int lastChica = -1;

		void reset(){
			timer = 0.0f;
			lastTick = 0;
			lastBonnie = -1;
			lastChica = -1;
		}

		bool feedHidden(){
			return isUsing && !closing && timer > 0.0f;
		}

		void renderFeed(){
			Image* f = image::global::n_static::staticFrames[n_static::whichFrameStatic];
			if (f) drawSpriteAlpha(0, 0, 480, 272, f, 0, 0, 0);
		}

		static bool bonnieOnCamPos(int p){
			switch (whichCamera){
				case 0: return p == 0;
				case 1: return p == 1;
				case 3: return p == 3;
				case 4: return p == 5;
				case 5: return p == 4;
				case 8: return p == 7;
				default: return false;
			}
		}
		static bool chicaOnCamPos(int p){
			switch (whichCamera){
				case 0:  return p == 0;
				case 1:  return p == 1;
				case 6:  return p == 3 || p == 4;
				case 7:  return p == 5;
				case 9:  return p == 9;
				case 10: return p == 7 || p == 8;
				default: return false;
			}
		}

		bool bonnieOnCamera(){ return bonnieOnCamPos((int)animatronic::bonnie::position); }
		bool chicaOnCamera(){ return chicaOnCamPos((int)animatronic::chika::position); }

		void update(){
			u64 now;
			now = g_frameTick;
			if (lastTick == 0){ lastTick = now; return; }

			float dt = (float)(now - lastTick) / 1000000.0f;
			lastTick = now;
			if (dt > 0.1f) dt = 0.1f;

			if (timer > 0.0f){
				timer -= dt;
				if (timer < 0.0f) timer = 0.0f;
			}

			const int bp = (int)animatronic::bonnie::position;
			const int cp = (int)animatronic::chika::position;

			if (!isUsing || closing){
				lastBonnie = bp;
				lastChica  = cp;
				return;
			}

			const int prevBonnie = lastBonnie;
			const int prevChica  = lastChica;
			lastBonnie = bp;
			lastChica  = cp;

			const bool bonnieMoved = bp != prevBonnie;
			const bool chicaMoved  = cp != prevChica;
			const bool relevant =
				(bonnieMoved && (bonnieOnCamPos(prevBonnie) || bonnieOnCamPos(bp))) ||
				(chicaMoved  && (chicaOnCamPos(prevChica)  || chicaOnCamPos(cp)));

			if (timer <= 0.0f && relevant){
				timer = BURST_SECONDS;
				sfx::office::playGarble();
			}
		}
	}

    namespace animation{
        void camera(){
            if (opening == false && isUsing == false){
                opening = true;
                sfx::office::playCamOpen();
            }
            else if (closing == false && isUsing == true){
                closing = true;
                sfx::office::playCamClose();
				n_static2::active = false;
            }

			ambience::office::setFanVolume(isUsing ? 25 : 10);

			if (closing) animatronic::checkDoorAttacksOnCamClose();
        }

        void openCams(){
            const int flipStep = mixerIsLowMem() ? 2 : 1;
            const int flipWait = mixerIsLowMem() ? 2 : 1;
            if (waitFrames <= 0){
                if (whichFrame < 10){
                    whichFrame += flipStep;
                    if (whichFrame > 10) whichFrame = 10;

                    waitFrames = flipWait;
                }
                else{
                    opening = false;
                    isUsing = true;
                    animatronic::usingCams = true;

					office::leftOn = office::rightOn = false;
					sfx::office::playLightOff();

					sprite::UI::office::rerollPic();
					animatronic::setReload();

					n_static2::trigger();
					recording::resetBlink();
					buttonBlink::reset();
					iconBlink::reset();
                }
            }
            else{
                waitFrames -= 1;
            }
        }
        void closeCams(){
            const int flipStep = mixerIsLowMem() ? 2 : 1;
            const int flipWait = mixerIsLowMem() ? 2 : 1;
            if (delay <= 0){
                if (waitFrames <= 0){
                    if (whichFrame > 0){
                        whichFrame -= flipStep;
                        if (whichFrame < 0) whichFrame = 0;

                        waitFrames = flipWait;
                    }
                    else{
                        closing = false;
                        isUsing = false;
                        animatronic::usingCams = false;
                        delay = 3;

						animatronic::checkDoorAttacksOnCamClose();
                    }
                }
                else{
                    waitFrames -= 1;
                }
            }
            else{
                delay -= 1;
            }
        }

		void forceClose() {
			if (isUsing && !closing && !opening) animation::camera();
		}
    }

    namespace system{
        static void updateCameraAfterChange() {
            sfx::office::playSwitch();
            setReticle();
            n_static2::trigger();
            buttonBlink::reset();
            animatronic::setReload();
        }

        void left() {
            if (!isUsing) return;

            static const struct { int from; int to; } moves[] = {
                {1, 8}, {2, 8},
                {3, 5}, {4, 5},
                {6, 3}, {7, 4},
                {9, 6}, {10, 1}
            };

            for (const auto& move : moves) {
                if (whichCamera == move.from) {
                    whichCamera = move.to;
                    whichButton = move.to;
                    updateCameraAfterChange();
                    return;
                }
            }
        }

        void right() {
            if (!isUsing) return;

            static const struct { int from; int to; } moves[] = {
                {1, 10}, {2, 10},
                {3, 6}, {4, 7},
                {6, 9}, {7, 9},
                {5, 3}, {8, 1}
            };

            for (const auto& move : moves) {
                if (whichCamera == move.from) {
                    whichCamera = move.to;
                    whichButton = move.to;
                    updateCameraAfterChange();
                    return;
                }
            }
        }

        void up() {
            if (!isUsing) return;

            static const struct { int from; int to; } moves[] = {
                {1, 0}, {2, 1}, {3, 2}, {4, 3},
                {7, 6}, {9, 10}
            };

            for (const auto& move : moves) {
                if (whichCamera == move.from) {
                    whichCamera = move.to;
                    whichButton = move.to;
                    updateCameraAfterChange();
                    return;
                }
            }
        }

        void down() {
            if (!isUsing) return;

            static const struct { int from; int to; } moves[] = {
                {0, 1}, {1, 2}, {2, 3}, {3, 4},
                {6, 7}, {10, 9}
            };

            for (const auto& move : moves) {
                if (whichCamera == move.from) {
                    whichCamera = move.to;
                    whichButton = move.to;
                    updateCameraAfterChange();
                    return;
                }
            }
        }

        void setReticle(){
            static const struct { int x; int y; } reticlePositions[] = {
                {353, 115}, {348, 140}, {333, 172}, {352, 212},
                {352, 232}, {318, 209}, {395, 212}, {395, 232},
                {300, 150}, {435, 202}, {435, 150}
            };

            if (whichCamera >= 0 && whichCamera < 11) {
                reticleX = reticlePositions[whichCamera].x;
                reticleY = reticlePositions[whichCamera].y;
            }
        }
    }
}
