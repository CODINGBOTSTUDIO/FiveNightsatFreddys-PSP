#include "included/audio.hpp"
#include <psprtc.h>

#define CH_MUSIC        	0
#define CH_FAN          	1
#define CH_AMBIENCE    		2
#define CH_BUZZ         	3
#define CH_DOOR         	4
#define CH_GARBLE       	5
#define CH_CAM_CLOSE   		6
#define CH_CAM_OPEN   	 	7
#define CH_STEPS        	8
#define CH_SCREECH    	 	9
#define CH_KITCHEN        	10
#define CH_ERROR        	12
#define CH_PIRATE     	 	13
#define CH_BREATH       	14
#define CH_CIRCUS      		15
#define CH_FREDDY      		16
#define CH_EARIE       		18
#define CH_PHONE       		19
#define CH_KNOCK       		20	
#define CH_ROBOT       		21
#define CH_MUSICBOX    		22
#define CH_FREDDY_STEPS 	24
#define CH_WHISPER     		25
#define CH_HONK        		26
#define CH_MENU_MOVE   		28
#define CH_MENU_STATIC 		29

static Snd* loadWav(const char* path, bool stream = false, bool loop = false){ return sndLoad(path, stream, loop); }
static void playOn(Snd* s, int ch){ sndPlay(s, ch); }
static void freeSound(Snd*& s){ if (s) { sndFree(s); s = nullptr; } }
static void setVolumePercent(Snd* s, int percent){ sndSetVolume(s, percent); }

namespace music{
    namespace menu{
		static Snd* menuMusic = nullptr;

        void loadMenuMusic(){
			if (menuMusic) return;
            menuMusic = loadWav("romfs/music/menu/music.wav", true, true);
        }
        void playMenuMusic(){
            if (!menuMusic) return;

			sndSetLoop(menuMusic, 1);
			playOn(menuMusic, CH_MUSIC);
		}
        void unloadMenuMusic(){
            freeSound(menuMusic);
        }
    }

    namespace n_ending{
		static Snd* endingSong = nullptr;
        bool stopped = false;

        void loadEndingSong(){
			if (endingSong) return;
            endingSong = loadWav("romfs/music/ending/music.wav", true, true);
        }
        void playEndingSong(){
			if (!endingSong) return;
            playOn(endingSong, CH_MUSIC);
        }
        void stopEndingSong(){
			if (!endingSong) return;
            unloadEndingSong();
        }
        void unloadEndingSong(){
            freeSound(endingSong);
        }
    }
}

namespace ambience{
    namespace office{
		static Snd* coldPresc = nullptr;
		static Snd* ambience2 = nullptr;
		static Snd* earie = nullptr;
		static Snd* fan = nullptr;

        void loadAmbience(){
			if (!coldPresc) coldPresc = loadWav("romfs/ambience/office/coldPresc.wav", true, true);
			if (!ambience2) ambience2 = loadWav("romfs/ambience/office/ambience2.wav", true, true);
			if (!earie)     earie     = loadWav("romfs/ambience/office/earie.wav",     true, true);
		}
        void playAmbience(){
			if (coldPresc){
				sndSetLoop(coldPresc, 1);
				setVolumePercent(coldPresc, 50);
				playOn(coldPresc, CH_AMBIENCE);
			}
			if (earie){
				sndSetLoop(earie, 1);
				setVolumePercent(earie, 0);
				playOn(earie, CH_EARIE);
			}
        }
        void unloadAmbience(){
			freeSound(coldPresc);
			freeSound(ambience2);
			freeSound(earie);
        }

		void powerDown(){
			if (coldPresc) sndStop(coldPresc);
			if (earie)     sndStop(earie);
			if (fan)       sndStop(fan);
			if (ambience2){
				sndSetLoop(ambience2, 1);
				setVolumePercent(ambience2, 50);
				playOn(ambience2, CH_AMBIENCE);
			}
		}

		void stopAmbience2(){
			if (ambience2) sndStop(ambience2);
		}

		void setEarieVolume(int percent){
			if (earie) setVolumePercent(earie, percent);
		}

        void loadFanSound(){
			if (fan) return;
            fan = loadWav("romfs/ambience/office/fan.wav", false, true);
        }
        void playFanSound(){
			if (!fan) return;
			sndSetLoop(fan, 1);
			setVolumePercent(fan, 25);
			playOn(fan, CH_FAN);
		}
		void stopFanSound(){
			if (fan) sndStop(fan);
		}
        void unloadFanSound(){
            freeSound(fan);
        }

		void setFanVolume(int percent) {
            if (!fan) return;
			sndSetVolume(fan, percent);
		}
    }
}

namespace call {
    static Snd* phoneCalls[5] = { nullptr, nullptr, nullptr, nullptr, nullptr };
    bool stopped = false;

    bool muteButtonVisible = false;
    static u64 phoneCallLastTick = 0;
    static u64 phoneCallElapsed = 0;
    static bool userMuted = false;
    static const u64 MUTE_BUTTON_SHOW_MICROS = 20000000ULL;
    static const u64 MUTE_BUTTON_HIDE_MICROS = 40000000ULL;
    static const u64 MAX_FRAME_MICROS = 100000ULL;

    void loadPhoneCalls() {
        int nightIndex = save::whichNight - 1;
        if (nightIndex >= 0 && nightIndex < 5) {
            std::string filePath = "romfs/ambience/office/call/call" + toString(nightIndex + 1) + ".wav";
            if (!phoneCalls[nightIndex])
				phoneCalls[nightIndex] = sndLoad(filePath.c_str(), true, false);
        }
    }
    void playPhoneCalls() {
        int nightIndex = save::whichNight - 1;
        if (nightIndex >= 0 && nightIndex < 5 && phoneCalls[nightIndex] != nullptr) {
            playOn(phoneCalls[nightIndex], CH_PHONE);

            if (phoneCallLastTick == 0) {
                phoneCallLastTick = g_frameTick;
                userMuted = false;
            }
        }
    }
    void unloadPhoneCalls() {
		for (int i = 0; i < 5; ++i) freeSound(phoneCalls[i]);
		stopped = true;
		muteButtonVisible = false;
	}

    void updateMuteButtonTimer(){
		if (stopped || phoneCallLastTick == 0) return;

		int nightIndex = save::whichNight - 1;
		if (nightIndex < 0 || nightIndex >= 5) return;

		if (phoneCalls[nightIndex] && !sndPlaying(phoneCalls[nightIndex])){
			unloadPhoneCalls();
			return;
		}

		const u64 step = g_frameTick - phoneCallLastTick;
		phoneCallLastTick = g_frameTick;
		phoneCallElapsed += step < MAX_FRAME_MICROS ? step : MAX_FRAME_MICROS;

		muteButtonVisible = !userMuted &&
			phoneCallElapsed >= MUTE_BUTTON_SHOW_MICROS &&
			phoneCallElapsed < MUTE_BUTTON_HIDE_MICROS;
	}
	void resetMuteTimer(){
		phoneCallLastTick = 0;
		phoneCallElapsed = 0;
		muteButtonVisible = false;
		userMuted = false;
		stopped = false;
	}
	void pressMute(){
		userMuted = true;
		muteButtonVisible = false;
		unloadPhoneCalls();
	}
}

namespace sfx{
	namespace menu {
		static Snd* menuMove = nullptr;
		static Snd* staticSound = nullptr;

		void loadMenuSfx() {
			if (menuMove) return;
			menuMove = loadWav("romfs/sfx/office/switch.wav", false, false);
		}

		void unloadMenuSfx() {
			freeSound(menuMove);
		}

		void playMenuMove() {
			if (!menuMove) return;
			playOn(menuMove, CH_MENU_MOVE);
		}

		void loadStaticSound() {
			if (staticSound) return;
			staticSound = loadWav("romfs/sfx/jumpscare/dead.wav", false, false);
		}

		void playStaticSound() {
			if (!staticSound) return;
			playOn(staticSound, CH_MENU_STATIC);
		}

		void unloadStaticSound() {
			freeSound(staticSound);
		}
	}
    namespace office{
        static Snd* buzz = nullptr;
		static Snd* door = nullptr;
		static Snd* scare = nullptr;
		static Snd* switchCam = nullptr;
		static Snd* freddySteps = nullptr;
		static Snd* walk = nullptr;
		static Snd* kitchenHit[4] = {nullptr, nullptr, nullptr, nullptr};
		static Snd* kitchenMusic = nullptr;
		static Snd* run = nullptr;
		static Snd* knock = nullptr;
		static Snd* knock2 = nullptr;
		static Snd* circusOrgan = nullptr;
		static Snd* pirateSong = nullptr;
		static Snd* powerout = nullptr;
		static Snd* error = nullptr;
		static Snd* honk = nullptr;
		static Snd* robotVoice = nullptr;
		static Snd* whisper2 = nullptr;

		static Snd* laugh[4] = {nullptr, nullptr, nullptr, nullptr};
		static Snd* garble[3] = {nullptr, nullptr, nullptr};
		static Snd* breath[3] = {nullptr, nullptr, nullptr};
		static Snd* camera[2] = {nullptr, nullptr};

		struct SfxDef { Snd** snd; const char* path; bool stream; bool loop; };

		static bool whisperOwns = false;
		static bool breathPlayed[3] = {false, false, false};

        void loadSfx() {
			static const SfxDef defs[] = {
				{&buzz,        "romfs/sfx/office/buzz.wav",        false, true},
				{&door,        "romfs/sfx/office/door.wav",        false, false},
				{&scare,       "romfs/sfx/office/scare.wav",       false, false},
				{&switchCam,   "romfs/sfx/office/switch.wav",      false, false},
				{&laugh[0],    "romfs/sfx/office/laugh.wav",       false, false},
				{&laugh[1],    "romfs/sfx/office/laugh2.wav",      false, false},
				{&laugh[2],    "romfs/sfx/office/laugh3.wav",      false, false},
				{&laugh[3],    "romfs/sfx/office/laugh4.wav",      false, false},
				{&freddySteps, "romfs/sfx/office/freddysteps.wav", false, false},
				{&garble[0],  "romfs/sfx/office/garble1.wav",      false, false},
				{&garble[1],  "romfs/sfx/office/garble2.wav",      false, false},
				{&garble[2],  "romfs/sfx/office/garble3.wav",      false, false},
				{&walk,        "romfs/sfx/office/walk.wav",        false, false},
				{&kitchenHit[0], "romfs/sfx/office/kitchen1.wav",  false, false},
				{&kitchenHit[1], "romfs/sfx/office/kitchen2.wav",  false, false},
				{&kitchenHit[2], "romfs/sfx/office/kitchen3.wav",  false, false},
				{&kitchenHit[3], "romfs/sfx/office/kitchen4.wav",  false, false},
				{&kitchenMusic,"romfs/music/ending/music.wav",     true,  false},
				{&run,         "romfs/sfx/office/run.wav",         false, false},
				{&knock,       "romfs/sfx/office/knock.wav",       false, false},
				{&knock2,      "romfs/sfx/office/knock2.wav",      false, false},
				{&circusOrgan, "romfs/sfx/office/circus.wav",      true, false},
				{&pirateSong,  "romfs/sfx/office/pirateSong.wav",  true, false},
				{&powerout,    "romfs/sfx/office/powerdown.wav",   false, false},
				{&error,       "romfs/sfx/office/error.wav",       false, false},
				{&honk,        "romfs/sfx/office/honk.wav",        false, false},
				{&robotVoice,  "romfs/sfx/office/robotVoice.wav",  false, false},
				{&whisper2,    "romfs/sfx/office/whispering2.wav", false, false},
				{&breath[0],   "romfs/sfx/office/breath1.wav",     false, false},
				{&breath[1],   "romfs/sfx/office/breath2.wav",     false, false},
				{&breath[2],   "romfs/sfx/office/breath3.wav",     false, false},
				{&camera[0],   "romfs/sfx/office/openCam.wav",     false, false},
				{&camera[1],   "romfs/sfx/office/closeCam.wav",    false, false},
			};

			const bool lowMem = mixerIsLowMem();
			for (const SfxDef& d : defs) {
				if (*d.snd) continue;
				if (lowMem && (d.snd == &laugh[1] || d.snd == &laugh[2] ||
				               d.snd == &garble[1] || d.snd == &garble[2] ||
				               d.snd == &breath[1] || d.snd == &breath[2] ||
				               d.snd == &kitchenHit[1] || d.snd == &kitchenHit[2] || d.snd == &kitchenHit[3]))
					continue;
				*d.snd = loadWav(d.path, d.stream, d.loop);
			}
		}
        void stopSfx(){
            unloadSfx();
        }
		void stopRandomSfx(){
			if (circusOrgan) sndStop(circusOrgan);
			if (pirateSong)  sndStop(pirateSong);
			if (robotVoice)  sndStop(robotVoice);
			if (whisper2)    sndStop(whisper2);
			if (kitchenMusic) sndStop(kitchenMusic);
		}
        void unloadSfx(){
            Snd** all[] = {&buzz,&door,&scare,&switchCam,&laugh[0],&laugh[1],&laugh[2],&laugh[3],&freddySteps,&garble[0],&garble[1],&garble[2],&walk,&kitchenHit[0],&kitchenHit[1],&kitchenHit[2],&kitchenHit[3],&kitchenMusic,&run,&knock,&knock2,&circusOrgan,&pirateSong,&powerout,&error,&honk,&robotVoice,&whisper2,&breath[0],&breath[1],&breath[2],&camera[0],&camera[1]};
			for (Snd** p : all) freeSound(*p);

			whisperOwns = false;
			for (bool& played : breathPlayed) played = false;
		}
		void unloadPoweroutSfx(){
			Snd** all[] = {&buzz,&scare,&switchCam,&laugh[0],&laugh[1],&laugh[2],&laugh[3],&freddySteps,&garble[0],&garble[1],&garble[2],&kitchenHit[0],&kitchenHit[1],&kitchenHit[2],&kitchenHit[3],&kitchenMusic,&run,&knock,&knock2,&circusOrgan,&pirateSong,&error,&honk,&robotVoice,&whisper2,&breath[0],&breath[1],&breath[2],&camera[0],&camera[1]};
			for (Snd** p : all) sndStop(*p);

			whisperOwns = false;
		}

        void playLightOn(){
            if (!buzz) return;
			if (!sndPlaying(buzz)){
				sndSetLoop(buzz, 1);
				playOn(buzz, CH_BUZZ);
			} else {
				sndPause(buzz, 0);
			}
		}
		void playLightOff(){
			if (buzz)
			sndPause(buzz, 1);
		}

		void setLightVolume(int percent){
			if (buzz) setVolumePercent(buzz, percent);
		}

        void playDoor(){
			if (!door) return;
            playOn(door, CH_DOOR);
        }

        void playCamOpen(){
			if (!camera[0]) return;
            playOn(camera[0], CH_CAM_OPEN);
        }
        void playCamClose(){
			if (!camera[1]) return;
            playOn(camera[1], CH_CAM_CLOSE);
        }
        void playSwitch(){
			if (!switchCam) return;
            playOn(switchCam, CH_CAM_CLOSE);
        }
		void playGarble(){
			Snd* g = garble[mixerIsLowMem() ? 0 : rand() % 3];
			if (g) playOn(g, CH_GARBLE);
		}

        void playFreddyMove(int laughPercent, int stepsPercent){
			static const int pickFull[] = {0, 1, 2};
			static const int pickLow[]  = {0};
			const bool lowMem = mixerIsLowMem();
			const int* pick = lowMem ? pickLow : pickFull;
			const int n = lowMem ? 1 : 3;

			Snd* l = laugh[pick[rand() % n]];
			if (l && !sndPlaying(l)){
				setVolumePercent(l, laughPercent);
				playOn(l, CH_FREDDY);
			}
			if (freddySteps){
				setVolumePercent(freddySteps, stepsPercent);
				playOn(freddySteps, CH_FREDDY_STEPS);
			}
		}
		void playGoldenFreddyLaugh(){
			if (!laugh[3]) return;
			playOn(laugh[3], CH_FREDDY);
		}
        void playWalk(){
			if (!walk) return;
            playOn(walk, CH_STEPS);
        }
		void playSteps(int percent){
			if (!walk) return;
			setVolumePercent(walk, percent);
			playOn(walk, CH_STEPS);
		}
		void muteSteps(){
			if (walk) setVolumePercent(walk, 0);
		}
		void stopWalk(){
			if (!walk) return;
			sndStop(walk);
		}
		void setKitchenVolume(int percent){
			for (int i = 0; i < 4; i++)
				if (kitchenHit[i]) setVolumePercent(kitchenHit[i], percent);
		}
		void stopKitchen(){
			for (int i = 0; i < 4; i++)
				if (kitchenHit[i] && sndPlaying(kitchenHit[i])) sndStop(kitchenHit[i]);
		}
		void playKitchenHit(int percent){
			static const int pick[5] = {0, 1, 2, 2, 3};
			int d = rand() % 10;
			if (d >= 5) return;
			int i = mixerIsLowMem() ? 0 : pick[d];
			Snd* s = kitchenHit[i];
			if (!s) s = kitchenHit[0];
			if (!s) return;
			setVolumePercent(s, percent);
			sndSetLoop(s, 0);
			playOn(s, CH_KITCHEN);
		}
		void playKitchenMusic(){
			if (!kitchenMusic) return;
			playOn(kitchenMusic, CH_MUSICBOX);
		}
		void setKitchenMusicVolume(int percent){
			if (kitchenMusic) setVolumePercent(kitchenMusic, percent);
		}
		void stopKitchenMusic(){
			if (kitchenMusic) sndStop(kitchenMusic);
		}
		bool isKitchenMusicPlaying(){
			return kitchenMusic && sndPlaying(kitchenMusic);
		}
        void playScare(){
			if (!scare) return;
            playOn(scare, CH_SCREECH);
        }

        void playRun(){
			if (!run) return;
            playOn(run, CH_FREDDY);
        }
        void playKnock(){
			if (!knock) return;
			setVolumePercent(knock, 10 + rand() % 40);
			playOn(knock, CH_KNOCK);
		}
		void playKnock2(){
			if (!knock2) return;
            playOn(knock2, CH_SCREECH);
        }

		void playCircusOrgan(int percent){
			if (!circusOrgan) return;
			sndSetVolume(circusOrgan, percent);
			playOn(circusOrgan, CH_CIRCUS);
		}
		bool isCircusOrganPlaying() {
			return circusOrgan && sndPlaying(circusOrgan);
		}
		void playPirateSong(int percent){
            if (!pirateSong) return;
			sndSetVolume(pirateSong, percent);
			playOn(pirateSong, CH_PIRATE);
		}
		void setPirateVolume(int percent){
			if (pirateSong) setVolumePercent(pirateSong, percent);
		}
		bool isPirateSongPlaying() {
			return pirateSong && sndPlaying(pirateSong);
		}

		void playPowerout(){
			if (!powerout) return;
			playOn(powerout, CH_FAN);
		}

		void stopPowerout(){
			if (!powerout) return;
			sndStop(powerout);
		}

		void playError(){
			if (!error) return;
            playOn(error, CH_ERROR);
        }
		void playHonk(){
			if (!honk) return;
			playOn(honk, CH_HONK);
		}

		void playRobotVoice(){
			if (!robotVoice) return;
			whisperOwns = false;
			setVolumePercent(robotVoice, 100);
			sndPause(robotVoice, 0);
			sndPlay(robotVoice, CH_ROBOT);
			sndSetLoop(robotVoice, 1);
		}

		void setWhisper(int percent){
			if (!robotVoice) return;

			if (percent <= 0){
				if (whisperOwns){
					sndStop(robotVoice);
					whisperOwns = false;
				}
				return;
			}
			if (percent > 100) percent = 100;
			setVolumePercent(robotVoice, percent);

			if (!whisperOwns || !sndPlaying(robotVoice)){
				sndSetLoop(robotVoice, 1);
				sndPause(robotVoice, 0);
				playOn(robotVoice, CH_ROBOT);
				whisperOwns = true;
			}
		}
		void stopRobotVoice(){
			if (!robotVoice) return;
			sndPause(robotVoice, 1);
			whisperOwns = false;
		}
		void playWhisper2(){
			if (!whisper2) return;
			playOn(whisper2, CH_WHISPER);
		}
		void stopWhisper2(){
			if (whisper2) sndStop(whisper2);
		}
		void playBreath(){
			if (mixerIsLowMem()){
				if (breath[0]){
					setVolumePercent(breath[0], 50);
					playOn(breath[0], CH_BREATH);
				}
				return;
			}
			const int i = rand() % 3;
			if (!breath[i] || breathPlayed[i]) return;
			breathPlayed[i] = true;
			setVolumePercent(breath[i], 50);
			playOn(breath[i], CH_BREATH);
		}
    }
    namespace sixam{
		static Snd* chimes = nullptr;

        void loadSixAm(){
			if (chimes) return;
            chimes = loadWav("romfs/sfx/sixam/chimes.wav", true, false);
        }
        void unloadSixAm(){
            freeSound(chimes);
        }

        void playSixAm(){
			if (!chimes) return;
            playOn(chimes, CH_MUSIC);
        }
    }

    namespace jumpscare{
		static Snd* jumpscare = nullptr;
		static Snd* jumpscare2 = nullptr;
		static Snd* dead = nullptr;

        void loadJumpscareSound(){
			if (jumpscare) return;
            jumpscare = loadWav("romfs/sfx/jumpscare/jumpscare.wav", true, false);
        }
        void playJumpscareSound(){
			if (!jumpscare) return;
            playOn(jumpscare, CH_MUSIC);
        }
        void unloadJumpscareSound(){
            freeSound(jumpscare);
        }

        void loadJumpscare2Sound(){
			if (jumpscare2) return;
            jumpscare2 = loadWav("romfs/sfx/jumpscare/jumpscare2.wav", true, false);
        }
        void playJumpscare2Sound(){
			if (!jumpscare2) return;
            playOn(jumpscare2, CH_MUSIC);
        }
        void unloadJumpscare2Sound(){
            freeSound(jumpscare2);
        }

        void loadDeadSound(){
			if (dead) return;
            dead = loadWav("romfs/sfx/jumpscare/dead.wav", true, false);
        }
        void playDeadSound(){
			if (!dead) return;
            playOn(dead, CH_MUSIC);
        }
        void unloadDeadSound(){
            freeSound(dead);
        }
    }
}