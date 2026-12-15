#ifndef ANIMATRONIC_HPP
#define ANIMATRONIC_HPP

#include "global.hpp"
#include "image2.hpp"
#include "audio.hpp"
#include "save.hpp"
#include "state.hpp"
#include "jumpscare.hpp"
#include "office.hpp"
#include <psprtc.h>

namespace animatronic {
    extern bool isMoving;
    extern bool reloaded;
    extern bool usingCams;
    extern bool leftClosed;
    extern bool rightClosed;

    extern bool jumpscaring;

    extern bool locked;

    extern int ThreadIdR;
    extern int PspThreadStatus;

    extern bool unloaded;

    extern float waitBeforeForceReset;
	extern float deltaTime;

    void reset();
    void forceAnimatronicAiReset();
	void updateDeltaTime();
    int reloadCams(SceSize args, void* argp);
    void setReload();
    void runAiLoop();
    void runPoweroutFreddy();
    void unloadMain();
    void finishPendingUnload();
    void waitForCamReload();
    void initJumpscare();
	void checkDoorAttacksOnCamClose();

    namespace freddy {
		extern int levelOnes;
		extern int levelTenths;
		extern float totalLevel;
		extern float position;
		extern float delay;
		extern bool atDoor;
		extern bool inOffice;
		extern float officeAttackTimer;

		void resetState();
		void wait();
		void incrementDifficulty();
		void generateRandom();
		void evaluateMovement();
		void tryPendingMove();
		bool shouldMoveOrAttack();
		void decideNextMove();
		void attemptOfficeEntry();
		void checkOfficeAttack();
		void triggerJumpscare();
		void blockAttack();
		void moveForward();
		void reloadPosition();
	}

    namespace bonnie {
        extern int levelOnes;
        extern int levelTenths;
        extern float totalLevel;
        extern float position;
        extern float delay;
        extern bool atDoor;
        extern bool inOtherRoom;
		extern bool inOffice;

		void resetDirectionState();
        void wait();
        void incrementDifficulty();
        void generateRandom();
        void processMovementDecision();
        bool shouldMoveOrAttack();
        void resetToStart();
        void evaluateOpportunity();
        void moveToRoom(int targetRoom);
        void resolveDoor();
        void triggerJumpscare();
        void blockAttack();
        void moveForward();
        void reloadPosition();
    }

    namespace chika {
        extern int levelOnes;
        extern int levelTenths;
        extern float totalLevel;
        extern float position;
        extern float delay;
        extern bool atDoor;
        extern bool inOtherRoom;
		extern bool inOffice;

		void resetDirectionState();
        void wait();
        void incrementDifficulty();
        void generateRandom();
        void processMovementDecision();
        bool shouldMoveOrAttack();
        void resetToStart();
        void evaluateOpportunity();
        void moveToRoom(int targetRoom);
        void resolveDoor();
        void triggerJumpscare();
        void blockAttack();
        void moveForward();
        void reloadPosition();
    }

    namespace foxy {
        extern int levelOnes;
        extern int levelTenths;
        extern float totalLevel;
        extern float position;
        extern float delay;
        extern bool atDoor;

		void resetState();
        void wait();
        void incrementDifficulty();
        void generateRandomEvent();
        void processRandomEvent();
        bool shouldMoveOrAttack();
        void attemptMoveOrAttack();
        void handleAtDoor();
        void handleMovement();
        void triggerJumpscare();
        void blockAttack();
        void resetToIdle();
        void reloadPosition();
		void updateSong();
        bool isMoving();
    }

    namespace goldenFreddy {
        extern bool visible;
        void resetState();
        void update();
        void triggerJumpscare();
    }

	bool isMaxCustomNight();
	void setCustomAILevels(int bonnieAI, int chicaAI, int foxyAI, int freddyAI);
    void setDefault();
}

#endif