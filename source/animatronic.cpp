#include "included/animatronic.hpp"
#include "included/camera.hpp"
#include "included/power.hpp"

#ifdef FNAF_DEBUG
    #define LOG(...) printf(__VA_ARGS__)
#else
    #define LOG(...) ((void)0)
#endif

namespace animatronic{
    bool isMoving = false;
    bool reloaded = true;
    bool usingCams = false;
    bool leftClosed = false;
    bool rightClosed = false;
    bool jumpscaring = false;
    bool locked = false;
    bool unloaded = false;
    static bool pendingOfficeUnload = false;
	static volatile int reloadPending = 0;

    static float sharedDirectionTimer = 0.0f;
    static int bonnieDirection = 1;
    static int chicaDirection = 1;
    static int moveWho = 0;
    static bool movementDeferred = false;
    static bool bonnieWasOnCamera = false;
    static bool chicaWasOnCamera = false;

    float waitBeforeForceReset = 450;

	float deltaTime = 0.0f;
    static u64 lastFrameTick = 0;
	static u64 forcedDownLast = 0;
	static u64 whisperLast = 0;

    void updateDeltaTime(){
        u64 now;
		now = g_frameTick;

		if (lastFrameTick == 0){
			lastFrameTick = now;
			deltaTime = 0.0f;
			return;
		}

		deltaTime = (float)(now - lastFrameTick) / 1000000.0f;
		lastFrameTick = now;
		if (deltaTime > 0.1f) deltaTime = 0.1f;
	}

    int ThreadIdR;
    int PspThreadStatus = 1;

    void waitForReload(){
        while (!reloaded) sceKernelDelayThread(10000);
    }

    void reset(){
        waitForReload();

        freddy::levelOnes = 0;
        freddy::levelTenths = 0;
        freddy::totalLevel = 0;
        freddy::atDoor = false;

        bonnie::levelOnes = 0;
        bonnie::levelTenths = 0;
        bonnie::totalLevel = 0;
        bonnie::atDoor = false;

        chika::levelOnes = 0;
        chika::levelTenths = 0;
        chika::totalLevel = 0;
        chika::atDoor = false;

        foxy::levelOnes = 0;
        foxy::levelTenths = 0;
        foxy::totalLevel = 0;
        foxy::atDoor = false;

        freddy::position = 0;
        bonnie::position = 0;
        chika::position = 0;
        foxy::position = 0;
        sprite::UI::office::bonnieCam1bClose = false;
        sprite::UI::office::chicaD1 = false;

		lastFrameTick = 0;
		forcedDownLast = 0;
		deltaTime = 0.0f;
		sharedDirectionTimer = 0.0f;
        bonnieDirection = 1;
        chicaDirection = 1;
        moveWho = 0;
        movementDeferred = false;
        bonnieWasOnCamera = chicaWasOnCamera = false;

		freddy::resetState();
		foxy::resetState();
		goldenFreddy::resetState();
		bonnie::delay = 4.97f;  bonnie::inOtherRoom = false;
		chika::delay  = 4.98f;  chika::inOtherRoom = false;
		bonnie::resetDirectionState();
		chika::resetDirectionState();

		bonnie::inOffice = false;
		chika::inOffice = false;


        isMoving = false;

		{
			unsigned int intr = sceKernelCpuSuspendIntr();
			reloadPending = 0;
			reloaded = true;
			isMoving = false;
			sceKernelCpuResumeIntr(intr);
		}

		usingCams = false;
        leftClosed = false;
        rightClosed = false;
        jumpscaring = false;
        unloaded = false;
        locked = false;
        pendingOfficeUnload = false;

        waitBeforeForceReset = 450;

		whisperLast = 0;

        sprite::n_jumpscare::whichJumpscare = 0;

    }

    void forceAnimatronicAiReset(){
        if (waitBeforeForceReset <= 0 && jumpscaring == false){

            if (reloaded == true && isMoving == true){
                isMoving = false;
            }
            if (isMoving == true && reloaded == true && freddy::delay > 0 && bonnie::delay > 0 && chika::delay > 0 && foxy::delay > 0){
                isMoving = false;
            }

            if (freddy::position > 6){
                freddy::position = 6;
            }
            if (bonnie::position > 6 && bonnie::position != 7){
                bonnie::position = 6;
            }
            if (chika::position > 6 && chika::position != 7 && chika::position != 8 && chika::position != 9){
                chika::position = 6;
            }
            if (foxy::position > 4){
                foxy::position = 4;
            }

            if (foxy::position == 0){
                foxy::position = 0;
            }

            if (bonnie::inOtherRoom == true && bonnie::position != 7){
                bonnie::inOtherRoom = false;
            }
            if (chika::inOtherRoom == true && chika::position != 7 && chika::position != 8 && chika::position != 9){
                chika::inOtherRoom = false;
            }

            if (freddy::atDoor == true && freddy::position < 6){
                freddy::atDoor = false;
            }
            if (bonnie::atDoor == true && bonnie::position < 6){
				bonnie::atDoor = false;
				bonnie::inOffice = false;
            }
            if (chika::atDoor == true && chika::position < 6){
				chika::atDoor = false;
				chika::inOffice = false;
            }
            if (foxy::atDoor == true && foxy::position < 4){
                foxy::atDoor = false;
            }

            LOG("forcefully reseted AI\n");

            waitBeforeForceReset = 450;
        }
        else{
            waitBeforeForceReset -= 1;
        }
    }

    static SceUID reloadSema = -1;

    static void reloadWork(){
        for (;;){
            unsigned int intr = sceKernelCpuSuspendIntr();
            int snap = reloadPending;
            sceKernelCpuResumeIntr(intr);
            if (snap <= 0) return;

            if (!jumpscaring)
                sprite::UI::office::loadCams(camera::isUsing ? camera::whichCamera : -1);

            intr = sceKernelCpuSuspendIntr();
            reloadPending -= snap;
            if (reloadPending < 0) reloadPending = 0;
            if (reloadPending == 0){ reloaded = true; isMoving = false; }
            sceKernelCpuResumeIntr(intr);
        }
    }

    int reloadCams(SceSize, void*){
        for (;;){
            if (sceKernelWaitSema(reloadSema, 1, 0) < 0) break;
            while (sceKernelPollSema(reloadSema, 1) == 0) {}
            reloadWork();
        }
        return 0;
    }

    static bool ensureReloadWorker(){
        if (reloadSema >= 0 && ThreadIdR > 0) return true;
        if (reloadSema < 0){
            reloadSema = sceKernelCreateSema("reload_sema", 0, 0, 255, NULL);
            if (reloadSema < 0) return false;
        }
        ThreadIdR = sceKernelCreateThread("load_thread", reloadCams, 0x30, 0x8000, 0, NULL);
        if (ThreadIdR < 0 || sceKernelStartThread(ThreadIdR, 0, NULL) < 0){
            if (ThreadIdR >= 0) sceKernelDeleteThread(ThreadIdR);
            ThreadIdR = -1;
            return false;
        }
        return true;
    }

    void setReload(){
        if (jumpscaring || office::blackout::active) return;

        unsigned int intr = sceKernelCpuSuspendIntr();
        reloadPending = reloadPending + 1;
        reloaded = false;
        isMoving = true;
        sceKernelCpuResumeIntr(intr);

        if (!ensureReloadWorker()){
            reloadWork();
            return;
        }
        sceKernelSignalSema(reloadSema, 1);
    }

	static void forcedDownTick() {
		u64 now;
		now = g_frameTick;
		if (forcedDownLast == 0) { forcedDownLast = now; return; }
		if (now - forcedDownLast < 30000000ULL) return;
		forcedDownLast = now;

		if (usingCams && (bonnie::inOffice || chika::inOffice)) camera::animation::forceClose();
	}

	static void whisperTick() {
		if (save::whichNight < 4) return;
		if (office::blackout::active) return;

		u64 now;
		now = g_frameTick;
		if (whisperLast == 0) { whisperLast = now; return; }
		if (now - whisperLast < 100000ULL) return;
		whisperLast = now;

		const bool bonnie2B = ((int)bonnie::position == 5);
		const bool chica4B  = ((int)chika::position == 5);

		if (!bonnie2B && !chica4B) {
			sfx::office::setWhisper(0);
			return;
		}

		if (!usingCams) {
			sfx::office::setWhisper(1 + (rand() % 5) * 5);
		} else if ((bonnie2B && camera::whichCamera == 4) ||
				   (chica4B  && camera::whichCamera == 7)) {
			sfx::office::setWhisper(1 + (rand() % 5) * 20);
		}
	}

	static u64 kitchenClatterLast = 0;
	static void kitchenClatterTick() {
		if (((int)chika::position != 9) || office::blackout::active) {
			sfx::office::stopKitchen();
			return;
		}

		const int vol = !usingCams ? 10 : (camera::whichCamera == 9 ? 75 : 20);
		sfx::office::setKitchenVolume(vol);

		u64 now;
		now = g_frameTick;
		if (kitchenClatterLast == 0) { kitchenClatterLast = now; return; }
		if (now - kitchenClatterLast < 4000000ULL) return;
		kitchenClatterLast = now;

		sfx::office::playKitchenHit(vol);
	}

	static u64 kitchenMusicLastPlay = 0;
	static void freddyKitchenMusicTick() {
		if (((int)freddy::position != 3) || office::blackout::active) {
			kitchenMusicLastPlay = 0;
			if (sfx::office::isKitchenMusicPlaying()) sfx::office::stopKitchenMusic();
			return;
		}

		u64 now;
		now = g_frameTick;

		sfx::office::setKitchenMusicVolume((usingCams && camera::whichCamera == 9) ? 50 : 5);

		if (kitchenMusicLastPlay == 0 || now - kitchenMusicLastPlay >= 300000000ULL) {
			kitchenMusicLastPlay = now;
			sfx::office::playKitchenMusic();
		}
	}

	static void audioVolumeTick() {
		if (sfx::office::isPirateSongPlaying())
			sfx::office::setPirateVolume((usingCams && camera::whichCamera == 2) ? 15 : 5);

		kitchenClatterTick();
		freddyKitchenMusicTick();
	}

	static void watchedStepsTick() {
		const bool bonnieNow = camera::interference::bonnieOnCamera();
		const bool chicaNow  = camera::interference::chicaOnCamera();

		if ((bonnieNow && !bonnieWasOnCamera) || (chicaNow && !chicaWasOnCamera))
			sfx::office::muteSteps();

		bonnieWasOnCamera = bonnieNow;
		chicaWasOnCamera  = chicaNow;
	}

    void runAiLoop(){
		if (jumpscaring) return;

		updateDeltaTime();

		freddy::wait();
		if (jumpscaring) return;
		bonnie::wait();
		if (jumpscaring) return;
		chika::wait();
		if (jumpscaring) return;

		sharedDirectionTimer += deltaTime;
		while (sharedDirectionTimer >= 1.0f) {
			sharedDirectionTimer -= 1.0f;
			bonnieDirection = rand() % 2 + 1;
			chicaDirection = rand() % 2 + 1;
		}

		movementDeferred = false;
		if (moveWho == 1) bonnie::processMovementDecision();
		else if (moveWho == 2) chika::processMovementDecision();
		if (!movementDeferred) moveWho = 0;
		watchedStepsTick();
		if (jumpscaring) return;

		foxy::wait();
		if (jumpscaring) return;
		office::lights::updateAttackers();

		foxy::updateSong();
		forcedDownTick();
		if (jumpscaring) return;
		goldenFreddy::update();
		if (jumpscaring) return;
		whisperTick();
		audioVolumeTick();

		if (!usingCams) sprite::UI::office::rerollPic();
	}

    void runPoweroutFreddy(){
		if (!office::blackout::active) return;

		updateDeltaTime();
		if (office::blackout::allowsFreddyMovement()) freddy::wait();
	}

    void unloadMain(){
        state::isOffice = false;
        pendingOfficeUnload = true;
        camera::opening = false;

        sfx::office::stopWhisper2();
        sfx::jumpscare::loadJumpscareSound();
        initJumpscare();
    }

    void finishPendingUnload(){
        if (!pendingOfficeUnload) return;
        pendingOfficeUnload = false;

        waitForReload();
    }

    void initJumpscare(){
        state::isJumpscare = true;
    }

	void checkDoorAttacksOnCamClose(){
		if (jumpscaring) return;
		if (chika::inOffice){ chika::triggerJumpscare();  return; }
		if (bonnie::inOffice){ bonnie::triggerJumpscare(); return; }
	}

	static void officePresenceTick(u64& last){
		u64 now;
		now = g_frameTick;
		if (last == 0){ last = now; return; }
		if (now - last >= 5000000ULL){
			last = now;
			if (usingCams && rand() % 3 == 0)
				sfx::office::playBreath();
		}
	}

    namespace freddy {
		int levelOnes = 0;
		int levelTenths = 0;
		float totalLevel = 0;
		int randomNumber = 0;

		float position = 0;
		float delay = 3.02f;

		bool atDoor = false;
		bool inOffice = false;
		float officeAttackTimer = 0;
		u64 lastOfficeCheckTick = 0;

		static bool  counting = false;
		static bool  pending  = false;
		static float counter  = 0.0f;

		static const int kCam[6] = { 0, 1, 10, 9, 6, 7 };

		static float moveSeconds() { return (1000.0f - totalLevel * 100.0f) / 60.0f; }

		void resetState() {
			counting = pending = false;
			counter = 0.0f;
			inOffice = false;
			atDoor = false;
			delay = 3.02f;
			lastOfficeCheckTick = 0;
		}

		void wait() {
			if (inOffice) {
				if (!office::blackout::active) checkOfficeAttack();
				return;
			}

			int p = (int)position;
			if (usingCams && p >= 0 && p <= 5 && camera::whichCamera == kCam[p]) counter = 0.0f;

			if (counting) {
				counter += deltaTime;
				if (!usingCams && counter >= moveSeconds()) {
					counter = 0.0f;
					counting = false;
					pending = true;
				}
			}
			if (pending) tryPendingMove();

			delay -= deltaTime;
			if (delay <= 0.0f) {
				delay += 3.02f;
				generateRandom();
			}
		}

		void incrementDifficulty() { totalLevel += 1; }

		void generateRandom() {
			randomNumber = rand() % 20;
			evaluateMovement();
		}

		void evaluateMovement() {
			if (randomNumber < totalLevel && !usingCams) {
				counting = true;
				pending = false;
			}
		}

		static const int kMoveVol[5][2] = { {15, 30}, {20, 35}, {30, 40}, {40, 60}, {60, 75} };

		static void advance() {
			pending = false;
			const int from = (int)position;
			position += 1;
			if (from >= 0 && from <= 4)
				sfx::office::playFreddyMove(kMoveVol[from][0], kMoveVol[from][1]);
			reloadPosition();
		}

		void tryPendingMove() {
			if (jumpscaring || isMoving || (office::blackout::active && !office::blackout::allowsFreddyMovement())) return;

			switch ((int)position) {
				case 0:
					if (bonnie::position == 0 || chika::position == 0) return;
					advance();
					break;

				case 1: case 2: case 3:
					advance();
					break;

				case 4:
					if (office::rightOn) return;
					advance();
					break;

				case 5:
					if (!usingCams || camera::whichCamera == 7) return;

					if (!rightClosed && !office::closingRight) {
						pending = false;
						inOffice = true;
						officeAttackTimer = 1.0f;
						lastOfficeCheckTick = 0;
						position = 6;
						reloadPosition();
						sfx::office::playFreddyMove(80, 100);
						sfx::office::playWhisper2();
					} else if (rightClosed && !office::openingRight && camera::whichCamera != 6) {
						pending = false;
						position = 4;
						reloadPosition();
						sfx::office::playFreddyMove(60, 75);
					}
					break;
			}
		}

		void checkOfficeAttack() {
			u64 now;
			now = g_frameTick;

			if (lastOfficeCheckTick == 0) { lastOfficeCheckTick = now; return; }

			if (now - lastOfficeCheckTick >= 1000000ULL) {
				lastOfficeCheckTick = now;

				if ((!usingCams || camera::closing) && !office::blackout::active && !foxy::atDoor && rand() % 4 == 1) {
					triggerJumpscare();
				}
			}
		}

		void triggerJumpscare() {
			if (jumpscaring) return;
			jumpscaring = true;
			sprite::n_jumpscare::whichJumpscare = 5;
			sprite::n_jumpscare::loadJumpscare();
			unloadMain();
		}

		void moveForward() { advance(); }

		void reloadPosition() {
			sprite::UI::office::freddyPosition = position;
			setReload();
		}
	}
    namespace bonnie {
        int levelOnes = 0;
		int levelTenths = 0;
		float totalLevel = 0;
		int randomNumber = 0;

		bool inOtherRoom = false;
		float position = 0;
		float delay = 4.97f;

		bool atDoor = false;
		bool inOffice = false;
		static u64 lastPresenceTick = 0;

		void resetDirectionState() {
			sharedDirectionTimer = 0.0f;
			bonnieDirection = 1;
			chicaDirection = 1;
		}

		enum Node : int8_t { N1A, N1B, NBACK, N2A, N2B, NCLOSET, NDOOR };

		static const int8_t kNext[6][2] = {
			 { NBACK,   N1B   },
			 { NBACK,   N2A   },
			 { N1B,     N2A   },
			 { NCLOSET, N2B   },
			 { NCLOSET, NDOOR },
			 { NDOOR,   N2A   },
		};

		static const int kLegacy[7] = { 0, 1, 7, 3, 5, 4, 6 };

		static int currentNode() {
			switch ((int)position) {
				case 0: return N1A;
				case 1: return N1B;
				case 3: return N2A;
				case 4: return NCLOSET;
				case 5: return N2B;
				case 6: return NDOOR;
				case 7: return NBACK;
				default: return N1B;
			}
		}

		void wait() {
			if (inOffice) {
				officePresenceTick(lastPresenceTick);
			}

			delay -= deltaTime;
			if (delay <= 0.0f) {
				delay += 4.97f;
				generateRandom();
			}
		}

		void incrementDifficulty() {
			totalLevel += 1;
		}

		void generateRandom() {
			randomNumber = rand() % 20;
			if (shouldMoveOrAttack()) moveWho = 1;
		}

		bool shouldMoveOrAttack() {
			return (randomNumber < totalLevel);
		}

		void processMovementDecision() {
			if (moveWho != 1) return;
			if (inOffice) { movementDeferred = true; return; }
			if (isMoving) { movementDeferred = true; return; }

			if (currentNode() == NDOOR) {
				if (office::closingLeft || office::openingLeft) { movementDeferred = true; return; }
				resolveDoor();
			} else {
				moveForward();
			}
		}

		static const int kStepVol[6] = { 10, 20, 10, 30, 40, 30 };
		void moveForward() {
			const int from = currentNode();
			int n = kNext[from][bonnieDirection - 1];

			position    = (float)kLegacy[n];
			atDoor      = (n == NDOOR);
			inOtherRoom = (n == NBACK);
			sprite::UI::office::bonnieCam1bClose = (rand() % 2 == 1);
			sfx::office::playSteps(kStepVol[from]);
			reloadPosition();
		}

		void resolveDoor() {
			if (jumpscaring) return;
			if (office::closingLeft || office::openingLeft) return;

			if (leftClosed) {
				blockAttack();
				return;
			}

			inOffice = true;
			lastPresenceTick = 0;
			reloadPosition();
		}

		void triggerJumpscare() {
			if (jumpscaring) return;
			jumpscaring = true;
			sprite::n_jumpscare::whichJumpscare = 2;
			sprite::n_jumpscare::loadJumpscare();
			unloadMain();
		}

		void blockAttack() {
			atDoor = false;
			inOffice = false;
			inOtherRoom = false;
			position = (float)kLegacy[N1B];
			sfx::office::playSteps(30);
			reloadPosition();
		}

		void reloadPosition() {
			sprite::UI::office::bonniePosition = position;
			setReload();
		}
	}

    namespace chika {
        int levelOnes = 0;
		int levelTenths = 0;
		float totalLevel = 0;
		int randomNumber = 0;

		bool inOtherRoom = false;
		float position = 0;
		float delay = 4.98f;

		bool atDoor = false;
		bool inOffice = false;
		static u64 lastPresenceTick = 0;

		void resetDirectionState() {
			sharedDirectionTimer = 0.0f;
			bonnieDirection = 1;
			chicaDirection = 1;
		}

		enum Node : int8_t { N1A, N1B, NREST, NKITCHEN, N4A, N4B, NDOOR };

		static const int8_t kNext[6][2] = {
			 { N1B,      N1B      },
			 { NREST,    NKITCHEN },
			 { NKITCHEN, N4A      },
			 { NREST,    N4A      },
			 { N1B,      N4B      },
			 { N4A,      NDOOR    },
		};

		static int currentNode() {
			switch ((int)position) {
				case 0: return N1A;
				case 1: return N1B;
				case 3: case 4: return N4A;
				case 5: return N4B;
				case 6: return NDOOR;
				case 7: case 8: return NREST;
				case 9: return NKITCHEN;
				default: return N1B;
			}
		}

		static int legacyFor(int node) {
			switch (node) {
				case N1A:      return 0;
				case N1B:      return 1;
				case NREST:    return 7 + (rand() & 1);
				case NKITCHEN: return 9;
				case N4A:      return 3 + (rand() & 1);
				case N4B:      return 5;
				default:       return 6;
			}
		}

		void wait() {
			if (inOffice) {
				officePresenceTick(lastPresenceTick);
			}

			delay -= deltaTime;
			if (delay <= 0.0f) {
				delay += 4.98f;
				generateRandom();
			}
		}

		void incrementDifficulty() {
			totalLevel += 1;
		}

		void generateRandom() {
			randomNumber = rand() % 20;
			if (shouldMoveOrAttack()) moveWho = 2;
		}

		bool shouldMoveOrAttack() {
			return (randomNumber < totalLevel);
		}

		void processMovementDecision() {
			if (moveWho != 2) return;
			if (inOffice) { movementDeferred = true; return; }
			if (isMoving) { movementDeferred = true; return; }

			if (currentNode() == NDOOR) {
				if (office::closingRight || office::openingRight) { movementDeferred = true; return; }
				resolveDoor();
			} else {
				moveForward();
			}
		}

		static const int kStepVol[6] = { 10, 10, 20, 10, 30, 40 };
		void moveForward() {
			const int from = currentNode();
			const int coin = chicaDirection - 1;
			int n = kNext[from][coin];

			position    = (float)legacyFor(n);
			atDoor      = (n == NDOOR);
			inOtherRoom = (n == NREST || n == NKITCHEN);
			sprite::UI::office::chicaD1 = (rand() % 2 == 0);

			int vol = kStepVol[from];
			if (from == NKITCHEN) vol = (coin == 0) ? 10 : 20;
			sfx::office::playSteps(vol);

			reloadPosition();
		}

		void resolveDoor() {
			if (jumpscaring) return;
			if (office::closingRight || office::openingRight) return;

			if (rightClosed) {
				blockAttack();
				return;
			}

			inOffice = true;
			lastPresenceTick = 0;
			reloadPosition();
		}

		void triggerJumpscare() {
			if (jumpscaring) return;
			jumpscaring = true;
			sprite::n_jumpscare::whichJumpscare = 3;
			sprite::n_jumpscare::loadJumpscare();
			unloadMain();
		}

		void blockAttack() {
			atDoor = false;
			inOffice = false;
			inOtherRoom = false;
			position = (float)legacyFor(N4A);
			sfx::office::playSteps(40);
			reloadPosition();
		}

		void reloadPosition() {
			sprite::UI::office::chicaPosition = position;
			setReload();
		}
	}

    namespace foxy {
        int levelOnes = 0;
		int levelTenths = 0;
		float totalLevel = 0;
		int randomNumber = 0;

		float position = 0;
		float delay = 5.01f;

		bool atDoor = false;

		static float stall      = 0.0f;
		static float stallRefreshTimer = 0.0f;
		static float stageTimer = 0.0f;
		static bool  running    = false;

		inline bool isMoving() { return animatronic::isMoving; }

		void resetState() {
			stall = 0.0f;
			stallRefreshTimer = 0.0f;
			stageTimer = 0.0f;
			running = false;
			atDoor = false;
			delay = 5.01f;
			sprite::UI::office::foxyRunFrame = -1;
			sprite::UI::office::foxyRunWanted = false;
		}

		void incrementDifficulty() { totalLevel += 1; }

		void reloadPosition() {
			sprite::UI::office::foxyPosition = position;
			setReload();
		}

		static void startRun() {
			if (isMoving()) return;
			running = true;
			stageTimer = 0.0f;
			position = 4;
			const bool wantRun = !mixerIsLowMem();
			sprite::UI::office::foxyRunWanted = wantRun;
			sprite::UI::office::foxyRunFrame = wantRun ? 0 : -1;
			reloadPosition();
			sfx::office::playRun();
		}

		static void becomeAttacker() {
			if (isMoving()) return;
			running = false;
			atDoor = true;
			position = 4;
			sprite::UI::office::foxyRunWanted = false;
			sprite::UI::office::foxyRunFrame = -1;
			reloadPosition();
		}

		void triggerJumpscare() {
			if (jumpscaring) return;
			jumpscaring = true;
			sprite::n_jumpscare::whichJumpscare = 4;
			sprite::n_jumpscare::loadJumpscare();
			unloadMain();
		}

		void blockAttack() {
			sfx::office::playKnock2();
			power::update::foxyKnock();
			atDoor = false;
			running = false;
			stageTimer = 0.0f;
			position = (float)(rand() % 2);
			reloadPosition();
		}

		static void resolveAttack() {
			if (jumpscaring) return;
			if (usingCams && !camera::closing) { camera::animation::forceClose(); return; }

			if (!leftClosed && !office::closingLeft)      triggerJumpscare();
			else if (leftClosed && !office::openingLeft)  blockAttack();
		}

		void generateRandomEvent() {
			randomNumber = rand() % 20;
			processRandomEvent();
		}

		void processRandomEvent() {
			const bool watchingCove = usingCams && camera::whichCamera == 2;
			if (randomNumber < totalLevel && !watchingCove && stall <= 0.0f && !isMoving()) {
				position += 1;
				if (position >= 3) stageTimer = 0.0f;
				reloadPosition();
			}
		}

		void wait() {
			stallRefreshTimer += deltaTime;
			while (stallRefreshTimer >= 0.1f) {
				stallRefreshTimer -= 0.1f;
				if (usingCams) stall = (50 + rand() % 1000) / 60.0f;
			}
			if (stall > 0.0f) {
				stall -= deltaTime;
				if (stall < 0.0f) stall = 0.0f;
			}

			const bool powerOn = !office::blackout::active;

			if (atDoor) { resolveAttack(); return; }

			if (running) {
				stageTimer += deltaTime;
				if (sprite::UI::office::foxyRunWanted) {
					int f = (int)(stageTimer * 15.0f);
					sprite::UI::office::foxyRunFrame = f > 13 ? 13 : f;
				}
				if (stageTimer >= 100.0f / 60.0f && powerOn) becomeAttacker();
				return;
			}

			if (position >= 3) {
				stageTimer += deltaTime;
				if (!mixerIsLowMem() && !sprite::UI::office::foxyRunLoaded && !sprite::UI::office::foxyRunWanted){
					sprite::UI::office::foxyRunWanted = true;
					setReload();
				}
				if (usingCams && camera::whichCamera == 3) startRun();
				else if (stageTimer >= 1500.0f / 60.0f && powerOn) becomeAttacker();
				return;
			}

			delay -= deltaTime;
			if (delay <= 0.0f) {
				delay += 5.01f;
				generateRandomEvent();
			}
		}

		static int lastPirateRoll = -1;
		static u64 lastPirateCheckTick = 0;
		static u64 pirateTickResolution = 0;

		void updateSong(){
			u64 nowTick;
			nowTick = g_frameTick;

			if (pirateTickResolution == 0) {
				pirateTickResolution = sceRtcGetTickResolution();
			}

			if (lastPirateCheckTick == 0) {
				lastPirateCheckTick = nowTick;
			}

			u64 fourSeconds = pirateTickResolution * 4;

			if (nowTick - lastPirateCheckTick >= fourSeconds) {
				lastPirateCheckTick = nowTick;

				lastPirateRoll = rand() % 30;

				if (position != 0) return;
				if (lastPirateRoll == 0 && !sfx::office::isPirateSongPlaying()) {
					sfx::office::playPirateSong((usingCams && camera::whichCamera == 2) ? 15 : 5);
				}
			}
		}
    }

    namespace goldenFreddy {
        bool visible = false;
        static bool spawned = false;
        static bool confirmed = false;
        static float stareTimer = 0.0f;
        static bool wasUsingCams = false;
        static float spawnTimer = 0.0f;

        static const float STARE_TIME = 5.0f;
        static const float SPAWN_INTERVAL = 1.0f;
        static const int SPAWN_CHANCE = 100000;

        void resetState(){
            visible = spawned = confirmed = wasUsingCams = false;
            stareTimer = spawnTimer = 0.0f;
            sprite::UI::office::goldenFreddyState = 0;
        }

        void update(){
            if (jumpscaring) return;

            sprite::UI::office::goldenFreddyState = spawned ? (confirmed ? 2 : 1) : 0;

            if (usingCams && !camera::closing){
                wasUsingCams = true;

                if (visible){ visible = false; spawned = false; confirmed = false; }

                if (spawned && !confirmed && camera::whichCamera == 4 &&
                    sprite::UI::office::bonniePosition != 5){
                    confirmed = true;
                    sfx::office::playGoldenFreddyLaugh();
                }
                return;
            }

            if (visible){
                stareTimer += deltaTime;
                if (stareTimer >= STARE_TIME) triggerJumpscare();
                if (jumpscaring) return;
            }

            if (wasUsingCams){
                wasUsingCams = false;
                if (confirmed && !visible){
                    visible = true;
                }
            }

            if (!visible && !spawned){
                spawnTimer += deltaTime;
                if (spawnTimer >= SPAWN_INTERVAL){
                    spawnTimer = 0.0f;
                    if (rand() % SPAWN_CHANCE == 0){
                        spawned = true;
                    }
                }
            }
        }

        void triggerJumpscare(){
            if (jumpscaring) return;
            jumpscaring = true;
            visible = false;
            sprite::n_jumpscare::whichJumpscare = 6;
            sprite::n_jumpscare::loadJumpscare();
            sfx::jumpscare::loadJumpscare2Sound();
            sfx::jumpscare::playJumpscare2Sound();
            unloadMain();
        }
    }

    static bool customAIValuesReady = false;
    static int customBonnieAI = 0;
    static int customChicaAI = 0;
    static int customFoxyAI = 0;
    static int customFreddyAI = 0;

    void setCustomAILevels(int bonnieAI, int chicaAI, int foxyAI, int freddyAI) {
        customBonnieAI = bonnieAI;
        customChicaAI = chicaAI;
        customFoxyAI = foxyAI;
        customFreddyAI = freddyAI;
        customAIValuesReady = true;
    }

	bool isMaxCustomNight() {
    return customAIValuesReady &&
           customBonnieAI == 20 && customChicaAI == 20 &&
           customFoxyAI == 20   && customFreddyAI == 20;
	}

    void setDefault() {
        static const int levels[6][4] = {
            {0, 0, 0, 0},
            {0, 3, 1, 1},
            {1, 0, 5, 2},
            {1, 2, 4, 6},
            {3, 5, 7, 5},
            {4, 10, 12, 6}
        };

        switch (save::whichNight) {
            case 1: case 2: case 3: case 4: case 5: case 6: {
                int nightIndex = save::whichNight - 1;

                freddy::totalLevel = levels[nightIndex][0];
                bonnie::totalLevel = levels[nightIndex][1];
                chika::totalLevel = levels[nightIndex][2];
                foxy::totalLevel = levels[nightIndex][3];

				if (save::whichNight == 4) freddy::totalLevel = 1 + rand() % 2;

                break;
            }
            case 7:
                if (!customAIValuesReady) {
                    LOG("Night 7: custom AI values were not supplied by the INI loader.\n");
                    break;
                }
                bonnie::totalLevel = customBonnieAI;
                chika::totalLevel = customChicaAI;
                foxy::totalLevel = customFoxyAI;
                freddy::totalLevel = customFreddyAI;
                break;
            default:
                LOG("Invalid night: %d. No levels set.\n", (int)save::whichNight);
                break;
        }
    }
}