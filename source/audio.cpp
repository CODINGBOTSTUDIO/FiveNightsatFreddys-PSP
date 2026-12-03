#include "included/audio.hpp"
#include <psprtc.h>

#define CH_LOOP_MUSIC   	0
#define CH_PHONE        	1
#define CH_FAN          	2
#define CH_POWEROUT 		2
#define CH_BUZZ         	3
#define CH_KITCHEN         	4
#define CH_CAMERA       	5
#define CH_ANIMATRONIC 	 	6
#define CH_CIRCUS      	 	7
#define CH_FOXYSONG      	7
#define CH_ERROR        	3
#define CH_BREATH         	6
#define CH_HALLUCINATION	7
#define CH_AMBIENCE    		8
#define CH_AMBIENCE2   		9
#define CH_EERIE      		10

static Snd* loadWav(const char* path, bool stream = false, bool loop = false){ return sndLoad(path, stream, loop); }
static void playOn(Snd* s, int ch){ sndPlay(s, ch); }
static void freeSound(Snd*& s){ if (s) { sndFree(s); s = nullptr; } }
static void setVolumePercent(Snd* s, int percent){ sndSetVolume(s, percent); }

namespace music{
    namespace menu{
		static Snd* menuMusic = nullptr;

        void loadMenuMusic(){
			if (menuMusic) return;
            menuMusic = loadWav("romfs/music/menu/music.wav", false, true);
        }
        void playMenuMusic(){
            if (!menuMusic) return;

			sndSetLoop(menuMusic, 1);
			playOn(menuMusic, 0);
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
            playOn(endingSong, 0);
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
		static Snd* eerie = nullptr;
		static Snd* fan = nullptr;

        void loadAmbience(){
			if (coldPresc) return;
			coldPresc = loadWav("romfs/ambience/office/coldPresc.wav", true, true);
			ambience2  = loadWav("romfs/ambience/office/ambience2.wav", true, true);
			eerie      = loadWav("romfs/ambience/office/eerie.wav", true, true);
		}
        void playAmbience(){
			if (coldPresc){
				sndSetLoop(coldPresc, 1);
				setVolumePercent(coldPresc, 50);
				playOn(coldPresc, CH_AMBIENCE);
			}
			if (eerie){
				sndSetLoop(eerie, 1);
				setVolumePercent(eerie, 0);
				playOn(eerie, CH_EERIE);
			}
        }
        void unloadAmbience(){
			freeSound(coldPresc);
			freeSound(ambience2);
			freeSound(eerie);
        }

		void powerDown(){
			if (coldPresc) sndStop(coldPresc);
			if (eerie)     sndStop(eerie);
			if (ambience2){
				sndSetLoop(ambience2, 1);
				setVolumePercent(ambience2, 50);
				playOn(ambience2, CH_AMBIENCE2);
			}
		}

		void setEerieVolume(int percent){
			if (eerie) setVolumePercent(eerie, percent);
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
    static u64 phoneCallStartTick = 0;
    static const u64 MUTE_BUTTON_DELAY_MICROS = 20000000ULL;
	static const u64 MUTE_BUTTON_WINDOW_MICROS = 20000000ULL;
	static bool muteWindowClosed = false;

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
            playOn(phoneCalls[nightIndex], 1);

            if (phoneCallStartTick == 0) {
                sceRtcGetCurrentTick(&phoneCallStartTick);
            }
        }
    }
    void unloadPhoneCalls() {
        int nightIndex = save::whichNight - 1;
        if (nightIndex >= 0 && nightIndex < 5 && phoneCalls[nightIndex] != nullptr) {
            freeSound(phoneCalls[nightIndex]);
        }
        stopped = true;
        muteButtonVisible = false;
    }

    void updateMuteButtonTimer(){
		if (stopped || phoneCallStartTick == 0) return;

		int nightIndex = save::whichNight - 1;
		if (nightIndex < 0 || nightIndex >= 5) return;

		if (phoneCalls[nightIndex] && !sndPlaying(phoneCalls[nightIndex])){
			unloadPhoneCalls();
			return;
		}

		u64 now;
		sceRtcGetCurrentTick(&now);
		u64 elapsed = now - phoneCallStartTick;

		if (elapsed >= MUTE_BUTTON_DELAY_MICROS + MUTE_BUTTON_WINDOW_MICROS){
			muteButtonVisible = false;
			muteWindowClosed = true;
		}
		else if (elapsed >= MUTE_BUTTON_DELAY_MICROS && !muteWindowClosed){
			muteButtonVisible = true;
		}
	}
	void resetMuteTimer(){
		phoneCallStartTick = 0;
		muteButtonVisible = false;
		muteWindowClosed = false;
		stopped = false;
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
			playOn(menuMove, 2);
		}

		void loadStaticSound() {
			if (staticSound) return;
			staticSound = loadWav("romfs/sfx/jumpscare/dead.wav", false, false);
		}

		void playStaticSound() {
			if (!staticSound) return;
			playOn(staticSound, 3);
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
		static Snd* kitchen = nullptr;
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

		static Snd* laugh[4] = {nullptr, nullptr, nullptr, nullptr};
		static Snd* garble[3] = {nullptr, nullptr, nullptr};
		static Snd* breath[3] = {nullptr, nullptr, nullptr};
		static Snd* camera[2] = {nullptr, nullptr};

		struct SfxDef { Snd** snd; const char* path; bool stream; bool loop; };

		static bool whisperOwns = false;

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
				{&garble[0],  "romfs/sfx/office/garble1.wav",     false, false},
				{&garble[1],  "romfs/sfx/office/garble2.wav",     false, false},
				{&garble[2],  "romfs/sfx/office/garble3.wav",     false, false},
				{&walk,        "romfs/sfx/office/walk.wav",        false, false},
				{&kitchen,     "romfs/sfx/office/kitchen.wav",     false, true},
				{&kitchenMusic,"romfs/music/ending/music.wav",     true,  true},
				{&run,         "romfs/sfx/office/run.wav",         false, false},
				{&knock,       "romfs/sfx/office/knock.wav",       false, false},
				{&knock2,      "romfs/sfx/office/knock2.wav",      false, false},
				{&circusOrgan, "romfs/sfx/office/circus.wav",      true, false},
				{&pirateSong,  "romfs/sfx/office/pirateSong.wav",  true, false},
				{&powerout,    "romfs/sfx/office/powerdown.wav",   false, false},
				{&error,       "romfs/sfx/office/error.wav",       false, false},
				{&honk,        "romfs/sfx/office/honk.wav",        false, false},
				{&robotVoice,  "romfs/sfx/office/robotVoice.wav",  false, false},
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
				               d.snd == &breath[1] || d.snd == &breath[2]))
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
			if (kitchenMusic) sndStop(kitchenMusic);
		}
        void unloadSfx(){
            Snd** all[] = {&buzz,&door,&scare,&switchCam,&laugh[0],&laugh[1],&laugh[2],&laugh[3],&freddySteps,&garble[0],&garble[1],&garble[2],&walk,&kitchen,&kitchenMusic,&run,&knock,&knock2,&circusOrgan,&pirateSong,&powerout,&error,&honk,&robotVoice,&breath[0],&breath[1],&breath[2],&camera[0],&camera[1]};
			for (Snd** p : all) freeSound(*p);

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

        void playDoor(){
			if (!door) return;
            playOn(door, CH_BUZZ);
        }

        void playCamOpen(){
			if (!camera[0]) return;
            playOn(camera[0], CH_CAMERA);
        }
        void playCamClose(){
			if (!camera[1]) return;
            playOn(camera[1], CH_CAMERA);
        }
        void playSwitch(){
			if (!switchCam) return;
            playOn(switchCam, CH_BUZZ);
        }
		void playGarble(){
			Snd* g = garble[mixerIsLowMem() ? 0 : rand() % 3];
			if (g) playOn(g, CH_CAMERA);
		}

        void playFreddyMove(int laughPercent, int stepsPercent){
			static const int pickFull[] = {0, 1, 2};
			static const int pickLow[]  = {0, 3};
			const bool lowMem = mixerIsLowMem();
			const int* pick = lowMem ? pickLow : pickFull;
			const int n = lowMem ? 2 : 3;

			Snd* l = laugh[pick[rand() % n]];
			if (l && !sndPlaying(l)){
				setVolumePercent(l, laughPercent);
				playOn(l, CH_ANIMATRONIC);
			}
			if (freddySteps){
				setVolumePercent(freddySteps, stepsPercent);
				playOn(freddySteps, CH_ANIMATRONIC);
			}
		}
		void playGoldenFreddyLaugh(){
			if (!laugh[3]) return;
			playOn(laugh[3], CH_ANIMATRONIC);
		}
        void playWalk(){
			if (!walk) return;
            playOn(walk, CH_ANIMATRONIC);
        }
		void playSteps(int percent){
			if (!walk) return;
			setVolumePercent(walk, percent);
			playOn(walk, CH_ANIMATRONIC);
		}
		void stopWalk(){
			if (!walk) return;
			sndStop(walk);
		}
        void playKitchen(){
			if (!kitchen) return;
			sndSetLoop(kitchen, 1);
			sndPlay(kitchen, CH_KITCHEN);
        }
		void setKitchenVolume(int percent){
			if (!kitchen) return;
			if (percent <= 0){
				if (sndPlaying(kitchen)) sndStop(kitchen);
				return;
			}
			setVolumePercent(kitchen, percent);
			if (!sndPlaying(kitchen)){
				sndSetLoop(kitchen, 1);
				playOn(kitchen, CH_KITCHEN);
			}
		}
		void stopKitchen(){
			if (!kitchen) return;
			sndSetLoop(kitchen, 0);
			sndStop(kitchen);
		}
		void playKitchenHit(int percent){
			if (!kitchen) return;
			sndSetLoop(kitchen, 0);
			setVolumePercent(kitchen, percent);
			playOn(kitchen, CH_KITCHEN);
		}
		void playKitchenMusic(){
			if (!kitchenMusic) return;
			sndSetLoop(kitchenMusic, 1);
			playOn(kitchenMusic, CH_KITCHEN);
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
            playOn(scare, CH_ANIMATRONIC);
        }

        void playRun(){
			if (!run) return;
            playOn(run, CH_ANIMATRONIC);
        }
        void playKnock(){
			if (!knock) return;
			setVolumePercent(knock, 10 + rand() % 40);
			playOn(knock, CH_ANIMATRONIC);
		}
		void playKnock2(){
			if (!knock2) return;
            playOn(knock2, CH_ANIMATRONIC);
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
			playOn(pirateSong, CH_FOXYSONG);
		}
		void setPirateVolume(int percent){
			if (pirateSong) setVolumePercent(pirateSong, percent);
		}
		bool isPirateSongPlaying() {
			return pirateSong && sndPlaying(pirateSong);
		}

		void playPowerout(){
			if (!powerout) return;
			playOn(powerout, CH_POWEROUT);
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
			playOn(honk, CH_BUZZ);
		}

		void playRobotVoice(){
			if (!robotVoice) return;
			whisperOwns = false;
			setVolumePercent(robotVoice, 100);
			sndPause(robotVoice, 0);
			sndPlay(robotVoice, CH_HALLUCINATION);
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
				playOn(robotVoice, CH_HALLUCINATION);
				whisperOwns = true;
			}
		}
		void stopRobotVoice(){
			if (!robotVoice) return;
			sndPause(robotVoice, 1);
			whisperOwns = false;
		}
		void playBreath(){
			if (mixerIsLowMem()){
				if (breath[0]){
					setVolumePercent(breath[0], 50);
					playOn(breath[0], CH_BREATH);
				}
				return;
			}
			static int last = -1;
			int i = rand() % 3;
			if (i == last) i = (i + 1 + rand() % 2) % 3;
			last = i;

			if (!breath[i]) return;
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
            playOn(chimes, 0);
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
            playOn(jumpscare, 0);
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
            playOn(jumpscare2, 0);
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
            playOn(dead, 0);
        }
        void unloadDeadSound(){
            freeSound(dead);
        }
    }
}