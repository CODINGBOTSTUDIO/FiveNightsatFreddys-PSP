#include "global.hpp"
#include "mixer.hpp"
#include "save.hpp"

namespace music{
    namespace menu{
        void loadMenuMusic();
        void playMenuMusic();
        void unloadMenuMusic();
    }

    namespace n_ending{
        extern bool stopped;

        void loadEndingSong();
        void playEndingSong();
        void stopEndingSong();
        void unloadEndingSong();
    }
}

namespace ambience{
    namespace office{
        void loadAmbience();
        void playAmbience();
        void unloadAmbience();
		void powerDown();
		void stopAmbience2();
		void setEarieVolume(int percent);

        void loadFanSound();
        void playFanSound();
        void stopFanSound();
        void unloadFanSound();
		void setFanVolume(int percent);
    }
}

namespace call{
    extern bool stopped;

    void loadPhoneCalls();
    void playPhoneCalls();
    void unloadPhoneCalls();

	extern bool muteButtonVisible;
    void updateMuteButtonTimer();
	void resetMuteTimer();
	void pressMute();
}

namespace sfx{
	namespace menu{
        void loadMenuSfx();
        void unloadMenuSfx();
        void playMenuMove();

		void loadStaticSound();
        void unloadStaticSound();
		void playStaticSound();
    }
    namespace office{
        void loadSfx();
        void stopSfx();
		void stopRandomSfx();
        void unloadSfx();
		void unloadPoweroutSfx();

        void playLightOn();
        void playLightOff();
        void setLightVolume(int percent);

        void playDoor();

        void playCamOpen();
        void playCamClose();
        void playSwitch();
		void playGarble();

        void playFreddyMove(int laughPercent, int stepsPercent);
		void playGoldenFreddyLaugh();
        void playWalk();
		void playSteps(int percent);
		void stopWalk();
		void playKitchenHit(int percent);
		void setKitchenVolume(int percent);
		void stopKitchen();
		void playKitchenMusic();
		void setKitchenMusicVolume(int percent);
		void stopKitchenMusic();
		bool isKitchenMusicPlaying();
        void playScare();

        void playRun();
        void playKnock();
		void playKnock2();
		void playCircusOrgan(int percent);
		bool isCircusOrganPlaying();
		void playPirateSong(int percent);
		void setPirateVolume(int percent);
		bool isPirateSongPlaying();
		void playPowerout();
		void stopPowerout();
		void playError();
		void playHonk();
		void playRobotVoice();
		void setWhisper(int percent);
		void stopRobotVoice();
		void muteSteps();
		void playWhisper2();
		void stopWhisper2();
		void playBreath();
    }
    namespace sixam{
        void loadSixAm();
        void unloadSixAm();

        void playSixAm();
    }
    namespace jumpscare{
        void loadJumpscareSound();
        void playJumpscareSound();
        void unloadJumpscareSound();

        void loadJumpscare2Sound();
        void playJumpscare2Sound();
        void unloadJumpscare2Sound();

        void loadDeadSound();
        void playDeadSound();
        void unloadDeadSound();
    }
}