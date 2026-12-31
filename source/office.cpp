#include "included/office.hpp"
#include "included/camera.hpp"
#include "included/menu.hpp"
#include "included/perspective.hpp"

namespace office{
    int wichOfficeFrame = 0;
    float xPos[6];
    float speed = 1;
    float speedMultiplier = 5;

    float usageCountdown = 10;
    bool leftEdge = false;
    bool rightEdge = true;

    bool leftOn = false;
    bool rightOn = false;
    bool leftClosed = false;
    bool rightClosed = false;

    bool closingLeft = false;
    bool openingLeft = false;
    bool closingRight = false;
    bool openingRight = false;

    std::string state = "none";

	Direction   dir             = Direction::None;
	ButtonState buttonState     = ButtonState::Up;
	ButtonState doorButtonState = ButtonState::Up;
	ButtonState lightButtonState = ButtonState::Up;

	int clickCooldown = 0;

	static const u64 DOOR_SLIDE_MICROS = 533333ULL;
	static u64 leftDoorAnimStart = 0;
	static u64 rightDoorAnimStart = 0;

	namespace plush{
		float posX[4] = {252.0f, 228.0f, 350.0f, 298.0f};
		float posY[4] = {125.0f, 172.0f, 172.0f, 172.0f};
	}

    int leftButtonFrame = 0;
    int rightButtonFrame = 0;

    int leftDoorFrame = 0;
    int rightDoorFrame = 0;

    void loadOfficeResources(){
        sprite::UI::office::setCamCacheMode(mixerIsLowMem());

        officeImage::loadOffice1Sprites();
        officeImage::loadOffice2Sprites();
        officeImage::loadFanSprites();
        officeImage::loadGoldenFreddySprites();
		officeImage::loadPlushSprites();

        sprite::UI::office::loadCamFlip();
        sprite::UI::office::loadCams(-1);

        sprite::office::loadButtons();
        sprite::office::loadDoors();
        sprite::office::loadHallucinations();

        swizzleToVRam = 1;
        sprite::UI::office::loadPowerInfo();
        sprite::UI::office::loadTimeInfo();
        sprite::UI::office::loadMuteCall();
        sprite::UI::office::loadCamUi();
		officeImage::loadHalloweenSprites();
        swizzleToVRam = 0;
        if (perspective::enabled) perspective::load();

        ambience::office::loadAmbience();
        ambience::office::loadFanSound();
        call::loadPhoneCalls();
        sfx::office::loadSfx();
    }

    void unloadOfficeResources(){
        animatronic::waitForReload();
        perspective::unload();

        officeImage::unloadOffice1Sprites();
        officeImage::unloadOffice2Sprites();
        officeImage::unloadFanSprites();
        officeImage::unloadGoldenFreddySprites();
		officeImage::unloadPlushSprites();
		officeImage::unloadHalloweenSprites();

        sprite::office::unloadButtons();
        sprite::office::unloadDoors();
        sprite::office::unloadHallucinations();

        sprite::UI::office::unloadCamFlip();
        sprite::UI::office::unloadPowerInfo();
        sprite::UI::office::unloadTimeInfo();
        sprite::UI::office::unloadMuteCall();
        sprite::UI::office::unloadCams();
        sprite::UI::office::unloadCamUi();

        ambience::office::unloadAmbience();
        ambience::office::unloadFanSound();
        call::unloadPhoneCalls();
        sfx::office::unloadSfx();
    }

    void reset(){
        wichOfficeFrame = 0;

        main::setX();

        leftOn = false;
        rightOn = false;
        leftClosed = false;
        rightClosed = false;
        closingLeft = false;
        openingLeft = false;
        closingRight = false;
        openingRight = false;

        state = "none";

        buttonState     = ButtonState::Up;
		doorButtonState = ButtonState::Up;
		lightButtonState = ButtonState::Up;
		clickCooldown = 0;
		dir             = Direction::None;

        leftButtonFrame = 0;
        rightButtonFrame = 0;

        leftDoorFrame = 0;
        rightDoorFrame = 0;
        leftDoorAnimStart = rightDoorAnimStart = 0;

		easterEgg::reset();
		hallucination::reset();
		blackout::cancel();
		blackout::reset();
		sfx::office::stopRobotVoice();
		lights::resetAttackers();
    }

    namespace render{
		static int fanFrame = 0;
		static int pumpkinFrame = 0;
		static u64 fanLastTick = 0;
		static const u64 FAN_INTERVAL_MICROS = 33333ULL;

		void animateFan(){
			u64 now;
			now = g_frameTick;
			pumpkinFrame = (int)((now / 66667ULL) % 7);

			if (fanLastTick == 0){ fanLastTick = now; return; }

			if (now - fanLastTick >= FAN_INTERVAL_MICROS){
				fanLastTick = now;
				fanFrame = (fanFrame + 1) % 3;
			}
		}

		void renderFan(){
			static const int FAN_WORLD_X = 294;
			static const int FAN_WORLD_Y = 113;

			int screenX = FAN_WORLD_X + (int)xPos[0];

			Image* img = officeImage::fanSprites[fanFrame];
			if (!img) return;

			drawSpriteAlpha(0, 0, 53, 75, img, screenX, FAN_WORLD_Y, 0);
		}

		void renderPumpkin(){
			if (!officeImage::halloween) return;

			drawSpriteAlpha(pumpkinFrame * 44, 66, 42, 43, officeImage::halloween, 257 + (int)xPos[0], 141, 0);
		}

		void renderHalloweenLights(){
			if (!officeImage::halloween) return;

			drawSpriteAlpha(0, 0, 190, 48, officeImage::halloween, (int)xPos[0], 0, 0);
			drawSpriteAlpha(192, 0, 183, 64, officeImage::halloween, 421 + (int)xPos[0], 0, 0);
		}

		void renderGoldenFreddy(){
			if (!animatronic::goldenFreddy::visible) return;

			static const int WORLD_X = 145;
			static const int WORLD_Y = 82;

			int screenX2 = WORLD_X + (int)xPos[0];

			drawSpriteAlphaScaled(0, 0, 270, 260, officeImage::casidy, screenX2, WORLD_Y, 0, 0.78f);
		}

		void renderPlush(){
			if (camera::isUsing && !camera::closing) return;

			static const int cellX[4] = {0, 54, 111, 170};
			static const int cellW[4] = {46, 49, 51, 46};
			const int cellH = 81;
			const int sy = office::blackout::active ? 82 : 0;

			for (int i = 0; i < 4; i++){
				if (!menu::plush::chosen[i]) continue;
				const int w = cellW[i];
				const int dx = (int)(plush::posX[i] + xPos[0] - w / 2.0f);
				const int dy = (int)(plush::posY[i] - cellH / 2.0f);
				drawSpriteAlphaScaled(cellX[i], sy, w, cellH, officeImage::plush, dx, dy, 0, 0.75f);
			}
		}

        void renderOffice(){
            drawSpriteAlpha(0, 0, 480, 272, officeImage::office1Sprites[wichOfficeFrame], xPos[0], 0, 0);
            drawSpriteAlpha(0, 0, 124, 272, officeImage::office2Sprites[wichOfficeFrame], xPos[1], 0, 0);
        }
        void renderButtons(){
            drawSpriteAlpha(0, 0, 33, 90, sprite::office::buttonsLeft[leftButtonFrame], xPos[2]+10, 105, 0);
            drawSpriteAlpha(0, 0, 33, 90, sprite::office::buttonsRight[rightButtonFrame], xPos[3]+15, 100, 0);
        }
        void renderDoors(){
            drawSpriteAlpha(0, 0, 84, 272, sprite::office::doorLeft[leftDoorFrame], xPos[4], 0, 0);
            drawSpriteAlpha(0, 0, 84, 272, sprite::office::doorRight[rightDoorFrame], xPos[5], 0, 0);
        }
    }

    namespace buttons {
        void setButtonFrame() {
            leftButtonFrame = (leftOn ? 2 : 0) + (leftClosed ? 1 : 0);
            rightButtonFrame = (rightOn ? 2 : 0) + (rightClosed ? 1 : 0);
        }
    }

    namespace main {
        void setX() {
            xPos[0] = 0;
            xPos[1] = 480;
            xPos[2] = -5;
            xPos[3] = 550;
            xPos[4] = 30;
            xPos[5] = 480;
        }

        void moveOffice() {
			constexpr float MIN_X = -120.0f;
			constexpr float MAX_X =    0.0f;
			const float delta = speed * speedMultiplier;

			if (dir == Direction::Left && xPos[0] > MIN_X) {
				const float step = std::min(delta, xPos[0] - MIN_X);
				for (int i = 0; i < 6; ++i) xPos[i] -= step;
			}
			else if (dir == Direction::Right && xPos[0] < MAX_X) {
				const float step = std::min(delta, MAX_X - xPos[0]);
				for (int i = 0; i < 6; ++i) xPos[i] += step;
			}

			leftEdge  = (xPos[0] <= MIN_X);
			rightEdge = (xPos[0] >= MAX_X);

			easterEgg::update();
		}
    }

	namespace lights {
		static bool bonnieScared = false;
		static bool chicaScared  = false;

		void click() {
			if (clickCooldown > 0 || camera::isUsing) return;

			if (rightEdge) {
				if (animatronic::bonnie::inOffice && !animatronic::usingCams){
					sfx::office::playError();
					return;
				}
				leftOn  = !leftOn;
				rightOn = false;
				clickCooldown = 10;
				if (leftOn) sfx::office::playLightOn(); else sfx::office::playLightOff();
			}
			else if (leftEdge) {
				if (animatronic::chika::inOffice && !animatronic::usingCams){
					sfx::office::playError();
					return;
				}
				rightOn = !rightOn;
				leftOn  = false;
				clickCooldown = 10;
				if (rightOn) sfx::office::playLightOn(); else sfx::office::playLightOff();
			}
		}

		static bool bonnieAtWindow = false;
		static bool chicaAtWindow  = false;
		static bool foxyAttacking  = false;

		void resetAttackers() {
			bonnieAtWindow = chicaAtWindow = foxyAttacking = false;
		}

		void updateAttackers() {
			const bool bonnieIn = animatronic::bonnie::inOffice;
			const bool chicaIn  = animatronic::chika::inOffice;
			const bool bonnieNow = (int)animatronic::bonnie::position == 6 && !bonnieIn;
			const bool chicaNow  = (int)animatronic::chika::position  == 6 && !chicaIn;
			const bool foxyNow   = animatronic::foxy::atDoor;

			bool off = foxyNow != foxyAttacking;
			if (bonnieNow != bonnieAtWindow && (!bonnieNow || !chicaIn))  off = true;
			if (chicaNow  != chicaAtWindow  && (!chicaNow  || !bonnieIn)) off = true;

			bonnieAtWindow = bonnieNow;
			chicaAtWindow  = chicaNow;
			foxyAttacking  = foxyNow;

			if (off && (leftOn || rightOn)) {
				leftOn = rightOn = false;
				sfx::office::playLightOff();
			}
		}

		void lights() {
			if (animatronic::bonnie::position != 6) bonnieScared = false;
			if (animatronic::chika::position  != 6) chicaScared  = false;

			const bool flickerOff = (rand() % 10 == 0);
			if (leftOn || rightOn) sfx::office::setLightVolume(flickerOff ? 0 : 100);

			if (leftOn){
				wichOfficeFrame = flickerOff ? 0 : ((animatronic::bonnie::position == 6) ? 3 : 2);
				if (animatronic::bonnie::position == 6 && !flickerOff && !bonnieScared) {
					sfx::office::playScare();
					bonnieScared = true;
				}
			}
			else if (rightOn){
				wichOfficeFrame = flickerOff ? 0 : ((animatronic::chika::position == 6) ? 4 : 1);
				if (animatronic::chika::position == 6 && !flickerOff && !chicaScared) {
					sfx::office::playScare();
					chicaScared = true;
				}
			}
			else{
				wichOfficeFrame = 0;
			}
		}
	}

    namespace doors{
        void doors(){
            if (clickCooldown > 0) return;

			u64 now;
			now = g_frameTick;

            if (rightEdge){
				if (closingLeft == false && leftClosed == false){
					if (animatronic::bonnie::inOffice){
						sfx::office::playError();
					}
					else{
						closingLeft = true;
						leftDoorAnimStart = now;
						clickCooldown = 10;
						sfx::office::playDoor();
					}
				}
				else if (openingLeft == false && leftClosed == true){
					openingLeft = true;
					leftDoorAnimStart = now;
					clickCooldown = 10;
					sfx::office::playDoor();
				}
			}
			else if (leftEdge){
				if (closingRight == false && rightClosed == false){
					if (animatronic::chika::inOffice){
						sfx::office::playError();
					}
					else{
						closingRight = true;
						rightDoorAnimStart = now;
						clickCooldown = 10;
						sfx::office::playDoor();
					}
				}
				else if (openingRight == false && rightClosed == true){
					openingRight = true;
					rightDoorAnimStart = now;
					clickCooldown = 10;
					sfx::office::playDoor();
				}
			}
        }

        static int doorSteps(){ return mixerIsLowMem() ? 6 : 13; }

        static int doorFrameAt(u64 step){
            if (!mixerIsLowMem()) return (int)step;
            static const int lowFrames[7] = { 0, 3, 5, 7, 9, 11, 13 };
            if (step > 6) step = 6;
            return lowFrames[step];
        }

        static u64 doorProgress(u64 start){
            u64 now;
            now = g_frameTick;
            u64 elapsed = now - start;
            u64 p = (elapsed * (u64)doorSteps()) / DOOR_SLIDE_MICROS;
            u64 max = (u64)doorSteps();
            return p > max ? max : p;
        }

        void closeLeft(){
            u64 p = doorProgress(leftDoorAnimStart);
            leftDoorFrame = doorFrameAt(p);
            if (p >= (u64)doorSteps()){
                closingLeft = false;
                leftClosed = true;
                animatronic::leftClosed = true;
            }
        }
        void openLeft(){
            u64 p = doorProgress(leftDoorAnimStart);
            leftDoorFrame = doorFrameAt((u64)doorSteps() - p);
            if (leftDoorFrame < 0) leftDoorFrame = 0;
            if (p >= (u64)doorSteps()){
                openingLeft = false;
                leftClosed = false;
                animatronic::leftClosed = false;
            }
        }

        void closeRight(){
            u64 p = doorProgress(rightDoorAnimStart);
            rightDoorFrame = doorFrameAt(p);
            if (p >= (u64)doorSteps()){
                closingRight = false;
                rightClosed = true;
                animatronic::rightClosed = true;
            }
        }
        void openRight(){
            u64 p = doorProgress(rightDoorAnimStart);
            rightDoorFrame = doorFrameAt((u64)doorSteps() - p);
            if (rightDoorFrame < 0) rightDoorFrame = 0;
            if (p >= (u64)doorSteps()){
                openingRight = false;
                rightClosed = false;
                animatronic::rightClosed = false;
            }
        }
    }

	namespace blackout {
		enum class Phase { Dark, Music, Flicker, Black };

		bool active = false;

		static Phase phase = Phase::Dark;
		static int   frame = 0;
		static bool  hidden = false;
		static bool  musicStopped = false;
		static u64   phaseStart = 0, lastStep = 0, lastFaceTick = 0;

		static const u64 STEP_LONG = 5000000ULL;
		static const u64 STEP_SHORT = 2000000ULL;
		static const u64 CAP       = 20000000ULL;
		static const u64 FACE_TICK = 50000ULL;
		static const u64 BURST     = 350000ULL;

		static void enterPhase(Phase p, u64 now){
			phase = p;
			phaseStart = now;
			lastStep = now;
			lastFaceTick = now;
		}

		static bool shouldAdvance(u64 now, u64 step){
			if (now - phaseStart >= CAP) return true;
			if (now - lastStep >= step){
				lastStep = now;
				return rand() % 5 == 0;
			}
			return false;
		}

		void reset(){
			active = false;
			phase = Phase::Dark;
			frame = 0;
			hidden = false;
			musicStopped = false;
			phaseStart = lastStep = lastFaceTick = 0;
		}

		bool allowsFreddyMovement(){
			return active && phase == Phase::Dark;
		}

		void start(){
			sfx::office::stopRandomSfx();
			hallucination::reset();
			active = true;
			frame = 0;
			hidden = false;
			musicStopped = false;
			music::n_ending::stopped = false;

			u64 now;
			now = g_frameTick;
			enterPhase(Phase::Dark, now);

			leftOn = rightOn = false;
			camera::isUsing = camera::opening = camera::closing = false;
			animatronic::usingCams = false;
			if (!call::stopped) call::unloadPhoneCalls();

			closingLeft = closingRight = false;
			if (leftClosed  || leftDoorFrame  > 0){ openingLeft  = true; leftDoorAnimStart  = now; }
			if (rightClosed || rightDoorFrame > 0){ openingRight = true; rightDoorAnimStart = now; }
			if (openingLeft || openingRight) sfx::office::playDoor();

			image::n_noPower::loadNoPower();
			music::n_ending::loadEndingSong();
			sfx::office::playPowerout();
		}

		void cancel(){
			if (!active) return;

			sfx::office::stopPowerout();
			sfx::office::stopWalk();
			ambience::office::unloadAmbience();
			ambience::office::stopFanSound();
			ambience::office::unloadFanSound();
			if (!musicStopped) music::n_ending::unloadEndingSong();
			image::n_noPower::unloadNoPower();

			openingLeft = openingRight = false;
			leftClosed = rightClosed = false;
			animatronic::leftClosed = animatronic::rightClosed = false;
			leftDoorFrame = rightDoorFrame = 0;

			hidden = false;
			phase = Phase::Dark;
			active = false;
		}

		void update(){
			if (!active) return;

			if (openingLeft)  doors::openLeft();
			if (openingRight) doors::openRight();

			u64 now;
			now = g_frameTick;

			switch (phase){
				case Phase::Dark:
					frame = 0;
					hidden = false;
					if (shouldAdvance(now, STEP_LONG)){
						music::n_ending::playEndingSong();
						enterPhase(Phase::Music, now);
					}
					break;

				case Phase::Music:
					hidden = false;
					if (now - lastFaceTick >= FACE_TICK){
						lastFaceTick = now;
						frame = (rand() % 4 == 0) ? 1 : 0;
					}
					if (shouldAdvance(now, STEP_LONG)){
						music::n_ending::unloadEndingSong();
						musicStopped = true;
						sfx::office::stopPowerout();
						frame = 0;
						ambience::office::stopAmbience2();
						ambience::office::playFanSound();
						enterPhase(Phase::Flicker, now);
					}
					break;

				case Phase::Flicker:
					frame = 0;
					hidden = (rand() % 2 == 1);
					ambience::office::setFanVolume(hidden ? 0 : 50);
					if (now - phaseStart >= BURST){
						hidden = true;
						ambience::office::stopFanSound();
						ambience::office::setFanVolume(0);
						enterPhase(Phase::Black, now);
					}
					break;

				case Phase::Black:
					hidden = true;
					if (shouldAdvance(now, STEP_SHORT)){
						image::n_noPower::unloadNoPower();
						sfx::office::unloadSfx();
						ambience::office::unloadAmbience();
						ambience::office::stopFanSound();
						ambience::office::unloadFanSound();

						sfx::jumpscare::loadJumpscareSound();
						sprite::n_jumpscare::whichJumpscare = 1;
						sprite::n_jumpscare::loadJumpscare();

						active = false;
						state::isOffice = false;
						state::isJumpscare = true;
						return;
					}
					break;
			}
		}

		void render(){
			if (!active) return;
			if (!hidden){
				Image* l = image::n_noPower::noPower[frame];
				Image* r = image::n_noPower::noPowerRight[frame];
				if (l) drawSpriteAlpha(0, 0, 480, 272, l, (int)xPos[0], 0, 0);
				if (r) drawSpriteAlpha(0, 0, 124, 272, r, (int)xPos[1], 0, 0);
			}

			office::render::renderDoors();

			if (!hidden) office::render::renderPlush();
		}
	}

	namespace easterEgg {
		bool inHonkZone = false;

		const float HONK_ZONE_START = -21.0f;
		const float HONK_ZONE_END   = -81.0f;
		const float PERSPECTIVE_OFFSET = -10.0f;

		void update(){
			const float x = xPos[0] + (perspective::enabled ? PERSPECTIVE_OFFSET : 0.0f);
			inHonkZone = !rightEdge && x <= HONK_ZONE_START && x >= HONK_ZONE_END;
		}

		void reset(){
			inHonkZone = false;
		}
	}

	namespace hallucination {
		enum class Phase { Idle, Active };

		Phase phase = Phase::Idle;
		int frameIndex = 0;
		u64 lastCheckTick = 0;
		u64 lastFrameTick = 0;
		u64 phaseStartTick = 0;
		bool frameVisible = false;
		bool gfWasVisible = false;

		static const u64 CHECK_INTERVAL_MICROS = 1000000ULL;
		static const u64 FRAME_INTERVAL_MICROS = 22000ULL;
		static const u64 DURATION_MICROS      = 1667000ULL;
		static const int STROBE_ONE_IN        = 10;

		static const int sequence[4] = {3, 1, 2, 0};

		static void start(u64 now){
			phase = Phase::Active;
			frameIndex = 0;
			frameVisible = false;
			lastFrameTick = now;
			phaseStartTick = now;
			sfx::office::playRobotVoice();
		}

		void reset(){
			phase = Phase::Idle;
			frameIndex = 0;
			lastCheckTick = 0;
			lastFrameTick = 0;
			phaseStartTick = 0;
			frameVisible = false;
			gfWasVisible = false;
		}

		void update(){
			u64 now;
			now = g_frameTick;

			if (animatronic::goldenFreddy::visible && !gfWasVisible && phase == Phase::Idle){
				start(now);
			}
			gfWasVisible = animatronic::goldenFreddy::visible;

			switch (phase) {
				case Phase::Idle: {
					if (lastCheckTick == 0){
						lastCheckTick = now;
						return;
					}
					if (now - lastCheckTick >= CHECK_INTERVAL_MICROS){
						lastCheckTick = now;
						if (rand() % 1000 == 0){
							start(now);
						}
					}
					break;
				}

				case Phase::Active: {
					frameVisible = (rand() % STROBE_ONE_IN == 0);

					if (now - lastFrameTick >= FRAME_INTERVAL_MICROS){
						lastFrameTick = now;
						frameIndex = (frameIndex + 1) % 4;
					}

					if (now - phaseStartTick >= DURATION_MICROS){
						phase = Phase::Idle;
						frameIndex = 0;
						frameVisible = false;
						lastCheckTick = now;
						sfx::office::stopRobotVoice();
					}
					break;
				}
			}
		}

		void render(){
			if (phase != Phase::Active || !frameVisible) return;

			drawSpriteAlpha(
				0, 0, 480, 272,
				sprite::office::hallucinations[sequence[frameIndex]],
				0, 0, 0
			);
		}
	}
}