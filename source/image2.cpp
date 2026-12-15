#include "included/image2.hpp"
#include "included/mixer.hpp"
#include <map>

#ifdef FNAF_DEBUG
    #define LOG(...) printf(__VA_ARGS__)
#else
    #define LOG(...) ((void)0)
#endif

namespace image{
	namespace warning{
		Image *warning = nullptr;

		void loadWarning(){
			if (warning) return;
            warning = loadPngT4("romfs/gfx/menu/warning.png");
			if (!warning) LOG("WARNING: failed to load warning.png\n");
        }
        void unloadWarning(){
            freeImage(warning);
			warning = nullptr;
        }
	}

    namespace menu{
        Image *menuBackground[4] = {nullptr};
		Image *static2Frames[8] = {nullptr};
		Image *rareScreen[2];
        Image *selectionText[5] = {nullptr};
		Image *selectionText2[3] = {nullptr};
        Image *selectionCursor = nullptr;
		Image *selectionCursor2 = nullptr;
		Image *cheatOn = nullptr;
		Image *cheatOff = nullptr;
		Image *plushIcons = nullptr;
		Image *plushCursor = nullptr;
		Image *plushSelected = nullptr;

        Image *logo = nullptr;
        Image *copyright= nullptr;
        Image *tip= nullptr;
        Image *warning= nullptr;
        Image *warnYes= nullptr;
        Image *warnNo= nullptr;

        void loadMenuBackground(){
            static const char* menuBgPaths[] = {
				"romfs/gfx/menu/frame_1.png",
				"romfs/gfx/menu/frame_2.png",
				"romfs/gfx/menu/frame_3.png",
				"romfs/gfx/menu/frame_4.png"
			};
			for (int i = 0; i < 4; i++) {
				if (menuBackground[i]) continue;
				menuBackground[i] = loadPng5650(menuBgPaths[i]);
				if (!menuBackground[i]) {
					LOG("WARNING: failed to load %s\n", menuBgPaths[i]);
				}
			}
        }
        void unloadMenuBackground(){
            for (int i = 0; i < 4; i++) {
				freeImage(menuBackground[i]);
				menuBackground[i] = nullptr;
			}
		}

        void loadStatic2(){
			static const char* static2Paths[] = {
				"romfs/gfx/menu/static/image1.png",
				"romfs/gfx/menu/static/image2.png",
				"romfs/gfx/menu/static/image3.png",
				"romfs/gfx/menu/static/image4.png",
				"romfs/gfx/menu/static/image5.png",
				"romfs/gfx/menu/static/image6.png",
				"romfs/gfx/menu/static/image7.png",
				"romfs/gfx/menu/static/image8.png"
			};
			for (int i = 0; i < 8; i++) {
				if (static2Frames[i]) continue;
				static2Frames[i] = loadPngT8(static2Paths[i]);
				if (!static2Frames[i]) {
					LOG("WARNING: failed to load %s\n", static2Paths[i]);
				}
			}
        }
        void unloadStatic2(){
            for (int i = 0; i < 8; i++) {
                freeImage(static2Frames[i]);
                static2Frames[i] = nullptr;
			}
		}

		void loadRareScreen(){
            rareScreen[0] = loadPng5650("romfs/gfx/menu/bonnie1.png");
			if (!rareScreen[0]) LOG("WARNING: failed to load bonnie1.png\n");

            rareScreen[1] = loadPng5650("romfs/gfx/menu/bonnie2.png");
			if (!rareScreen[1]) LOG("WARNING: failed to load bonnie2.png\n");
        }
        void unloadRareScreen(){
            for (int i = 0; i < 2; i++) {
                freeImage(rareScreen[i]);
                rareScreen[i] = nullptr;
            }
        }

        void loadLogo(){
			if (logo) return;
            logo = loadPngT4("romfs/gfx/menu/logo.png");
			if (!logo) LOG("WARNING: failed to load logo.png\n");
        }
        void unloadLogo(){
            freeImage(logo);
			logo = nullptr;
        }

        void loadCopyright(){
			if (copyright) return;
            copyright = loadPngT4("romfs/gfx/menu/copyright.png");
			if (!copyright) LOG("WARNING: failed to load copyright.png\n");

			if (tip) return;
            tip = loadPngT8("romfs/gfx/menu/tip.png");
			if (!tip) LOG("WARNING: failed to load tip.png\n");
        }
        void unloadCopyright(){
            freeImage(copyright);
			copyright = nullptr;
            freeImage(tip);
			tip = nullptr;
        }

        void loadTextAndCursor(){
			static const char* selectionTextPaths[] = {
				"romfs/gfx/menu/selection/continue.png",
				"romfs/gfx/menu/selection/newGame.png",
				"romfs/gfx/menu/selection/6thNight.png",
				"romfs/gfx/menu/selection/customNight.png",
				"romfs/gfx/menu/selection/unlocks.png"
			};
			for (int i = 0; i < 5; i++) {
				if (selectionText[i]) continue;
				selectionText[i] = loadPngT8(selectionTextPaths[i]);
				if (!selectionText[i]) {
					LOG("WARNING: failed to load %s\n", selectionTextPaths[i]);
				}
			}

			if (selectionCursor) return;
            selectionCursor = loadPngT4("romfs/gfx/menu/selection/arrow.png");
			if (!selectionCursor) LOG("WARNING: failed to load arrow.png\n");

			static const char* selectionText2Paths[] = {
				"romfs/gfx/menu/selection/cheat1.png",
				"romfs/gfx/menu/selection/cheat2.png",
				"romfs/gfx/menu/selection/cheat3.png",
			};
			for (int i = 0; i < 3; i++) {
				if (selectionText2[i]) continue;
				selectionText2[i] = loadPng4444(selectionText2Paths[i]);
				if (!selectionText2[i]) {
					LOG("WARNING: failed to load %s\n", selectionText2Paths[i]);
				}
			}

			if (selectionCursor2) return;
			selectionCursor2 = loadPngT4("romfs/gfx/menu/selection/arrow2.png");
			if (!selectionCursor2) LOG("WARNING: failed to load arrow2.png\n");

			if (cheatOn) return;
			cheatOn  = loadPngT8("romfs/gfx/menu/selection/on.png");
			if (!cheatOn)  LOG("WARNING: failed to load on.png\n");

			if (cheatOff) return;
			cheatOff = loadPngT8("romfs/gfx/menu/selection/off.png");
			if (!cheatOff) LOG("WARNING: failed to load off.png\n");

			if (plushIcons) return;
			plushIcons = loadPng4444("romfs/gfx/menu/selection/plushIcons.png");
			if (!plushIcons) LOG("WARNING: failed to load plushIcons.png\n");

			if (plushCursor) return;
			plushCursor = loadPngT8("romfs/gfx/menu/selection/arrow3.png");
			if (!plushCursor) LOG("WARNING: failed to load arrow3.png\n");

			if (plushSelected) return;
			plushSelected = loadPngT8("romfs/gfx/menu/selection/selected.png");
			if (!plushSelected) LOG("WARNING: failed to load selected.png\n");

			if (warning) return;
			warning = loadPngT8("romfs/gfx/menu/selection/warning.png");
			if (!warning) LOG("WARNING: failed to load warning.png\n");

			if (warnYes) return;
			warnYes = loadPngT8("romfs/gfx/menu/selection/yes.png");
			if (!warnYes) LOG("WARNING: failed to load yes.png\n");

			if (warnNo) return;
			warnNo = loadPngT8("romfs/gfx/menu/selection/no.png");
			if (!warnNo) LOG("WARNING: failed to load no.png\n");
        }
        void unloadTextAndCursor(){
            for (int i = 0; i < 5; i++) {
                freeImage(selectionText[i]);
                selectionText[i] = nullptr;
            }

            freeImage(selectionCursor);
			selectionCursor = nullptr;

			for (int i = 0; i < 3; i++) {
                freeImage(selectionText2[i]);
                selectionText2[i] = nullptr;
            }

            freeImage(selectionCursor2);
			selectionCursor2 = nullptr;

            freeImage(cheatOn);
			cheatOn = nullptr;
			freeImage(cheatOff);
			cheatOff = nullptr;

			freeImage(plushIcons);
			plushIcons = nullptr;
			freeImage(plushCursor);
			plushCursor = nullptr;
			freeImage(plushSelected);
			plushSelected = nullptr;

			freeImage(warning);
			warning = nullptr;
			freeImage(warnYes);
			warnYes = nullptr;
			freeImage(warnNo);
			warnNo = nullptr;
        }
    }

    namespace global{
        namespace n_static{
            Image *staticFrames[8] = {nullptr};

            void loadStatic(){
				static const char* staticPaths[] = {
					"romfs/gfx/global/static/image1.png",
					"romfs/gfx/global/static/image2.png",
					"romfs/gfx/global/static/image3.png",
					"romfs/gfx/global/static/image4.png",
					"romfs/gfx/global/static/image5.png",
					"romfs/gfx/global/static/image6.png",
					"romfs/gfx/global/static/image7.png",
					"romfs/gfx/global/static/image8.png"
				};
				for (int i = 0; i < 8; i++) {
					if (staticFrames[i]) continue;
					staticFrames[i] = loadPngT8(staticPaths[i]);
					if (!staticFrames[i]) {
						LOG("WARNING: failed to load %s\n", staticPaths[i]);
					}
				}
            }
            void unloadStatic(){
                for (int i = 0; i < 8; i++) {
                    freeImage(staticFrames[i]);
                    staticFrames[i] = nullptr;
                }
            }
        }
		namespace n_static2{
            Image *static2Frames[11] = {nullptr};

            void loadStatic2(){
				static const char* static2Paths[] = {
					"romfs/gfx/global/static2/image1.png",
					"romfs/gfx/global/static2/image2.png",
					"romfs/gfx/global/static2/image3.png",
					"romfs/gfx/global/static2/image4.png",
					"romfs/gfx/global/static2/image5.png",
					"romfs/gfx/global/static2/image6.png",
					"romfs/gfx/global/static2/image7.png",
					"romfs/gfx/global/static2/image8.png",
					"romfs/gfx/global/static2/image9.png",
					"romfs/gfx/global/static2/image10.png",
					"romfs/gfx/global/static2/image11.png"
				};
				for (int i = 0; i < 11; i++) {
					if (static2Frames[i]) continue;
					static2Frames[i] = loadPngT8(static2Paths[i]);
					if (!static2Frames[i]) {
						LOG("WARNING: failed to load %s\n", static2Paths[i]);
					}
				}
            }
            void unloadStatic2(){
                for (int i = 0; i < 11; i++) {
                    freeImage(static2Frames[i]);
                    static2Frames[i] = nullptr;
                }
            }
        }
    }

    namespace n_newspaper{
        Image *newspaper = nullptr;

        void loadNewsPaper(){
			if (newspaper) return;
            newspaper = loadPng5650("romfs/gfx/newspaper/paper.png");
			if (!newspaper) LOG("WARNING: failed to load newspaper.png\n");
        }
        void unloadNewsPaper(){
            freeImage(newspaper);
			newspaper = nullptr;
        }
    }

	namespace n_sixam{
        Image *layout = nullptr;

        void loadLayout(){
			if (layout) return;
            layout = loadPngT8("romfs/gfx/sixam/layer.png");
			if (!layout) LOG("WARNING: failed to load layer.png\n");
        }
        void unloadLayout(){
            freeImage(layout);
			layout = nullptr;
        }
    }

    namespace n_ending{
        Image *ending;
		Image *gameOver = nullptr;
		Image *goldFreddy = nullptr;

        void loadEnding(){
			const char* path = nullptr;
			switch (save::whichNight){
				case 5: path = "romfs/gfx/ending/ending1.png"; break;
				case 6: path = "romfs/gfx/ending/ending2.png"; break;
				case 7: path = "romfs/gfx/ending/ending3.png";  break;
				default: return;
			}

			ending = loadPng5650(path);
			if (!ending && save::whichNight == 6)
				ending = loadPng5650("romfs/gfx/ending/ending2.png");
			if (!ending) LOG("WARNING: failed to load ending image for night %d\n", save::whichNight);
        }
		void loadGameOver(){
			if (gameOver) return;
            gameOver = loadPng5650("romfs/gfx/ending/gameover.png");
			if (!gameOver) LOG("WARNING: failed to load gameover.png\n");
        }
		void loadGoldenFreddy(){
			if (goldFreddy) return;
            goldFreddy = loadPng5650("romfs/gfx/jumpscare/gold.png");
			if (!goldFreddy) LOG("WARNING: failed to load gold.png\n");
        }
        void unloadEnding(){
            freeImage(ending);
			ending = nullptr;
        }
		void unloadGameOver(){
            freeImage(gameOver);
			gameOver = nullptr;
        }
		void unloadGoldenFreddy(){
            freeImage(goldFreddy);
			goldFreddy = nullptr;
        }
    }

    namespace n_noPower{
        Image *noPower[2] = {nullptr};
		Image *noPowerRight[2] = {nullptr};

		void loadNoPower(){
			if (!noPower[0]) {
				noPower[0] = loadPng5650("romfs/gfx/powerout/freddy1.png");
				if (!noPower[0]) LOG("WARNING: failed to load freddy1.png\n");
			}

			if (!noPower[1]) {
				noPower[1] = loadPng5650("romfs/gfx/powerout/freddy2.png");
				if (!noPower[1]) LOG("WARNING: failed to load freddy2.png\n");
			}

			if (!noPowerRight[0]) {
				noPowerRight[0] = loadPng5650("romfs/gfx/powerout/freddy-r.png");
				if (!noPowerRight[0]) LOG("WARNING: failed to load freddy-r.png\n");

				noPowerRight[1] = noPowerRight[0];
			}
		}

		void unloadNoPower(){
			if (noPower[0]) {
				freeImage(noPower[0]);
				noPower[0] = nullptr;
			}
			if (noPower[1]) {
				freeImage(noPower[1]);
				noPower[1] = nullptr;
			}
			if (noPowerRight[0]) {
				freeImage(noPowerRight[0]);
				noPowerRight[0] = nullptr;
			}
			noPowerRight[1] = nullptr;
		}
    }
}

namespace sprite{
    namespace menu{
        Image *star = nullptr;

        void loadStar(){
			if (star) return;
            star = loadPngT4("romfs/gfx/menu/star.png");
			if (!star) LOG("WARNING: failed to load star.png\n");
        }
        void unloadStar(){
            freeImage(star);
			star = nullptr;
        }
    }
    namespace nightinfo{
        Image *info = nullptr;
		Image *clock = nullptr;

        void loadNightInfoSprite(){
            if (info == nullptr) {
                info = loadPngT8("romfs/gfx/nightinfo/info.png");
                if (!info) LOG("WARNING: failed to load info.png\n");
            }
			if (clock == nullptr) {
                clock = loadPngT8("romfs/gfx/nightinfo/clock.png");
                if (!clock) LOG("WARNING: failed to load clock.png\n");
            }
        }
        void unloadNightInfoSprite(){
            freeImage(info);
			info = nullptr;
			freeImage(clock);
			clock = nullptr;
        }
    }

    namespace office{
        Image *buttonsLeft[4] = {nullptr};
        Image *buttonsRight[4] = {nullptr};

        void loadButtons(){
			static const char* buttonsLPaths[] = {
				"romfs/gfx/office/buttons/left/left_0.png",
				"romfs/gfx/office/buttons/left/left_1.png",
				"romfs/gfx/office/buttons/left/left_2.png",
				"romfs/gfx/office/buttons/left/left_3.png"
			};
			for (int i = 0; i < 4; i++) {
				if (buttonsLeft[i]) continue;
				buttonsLeft[i] = loadPng4444(buttonsLPaths[i]);
				if (!buttonsLeft[i]) {
					LOG("WARNING: failed to load %s\n", buttonsLPaths[i]);
				}
			}


			static const char* buttonsRPaths[] = {
				"romfs/gfx/office/buttons/right/right_0.png",
				"romfs/gfx/office/buttons/right/right_1.png",
				"romfs/gfx/office/buttons/right/right_2.png",
				"romfs/gfx/office/buttons/right/right_3.png"
			};
			for (int i = 0; i < 4; i++) {
				if (buttonsRight[i]) continue;
				buttonsRight[i] = loadPng4444(buttonsRPaths[i]);
				if (!buttonsRight[i]) {
					LOG("WARNING: failed to load %s\n", buttonsRPaths[i]);
				}
			}
        }
        void unloadButtons(){
			for (int i = 0; i < 4; i++) {
                freeImage(buttonsLeft[i]);
                buttonsLeft[i] = nullptr;
            }

            for (int i = 0; i < 4; i++) {
                freeImage(buttonsRight[i]);
                buttonsRight[i] = nullptr;
            }
        }

        Image *doorLeft[14] = {nullptr};
        Image *doorRight[14] = {nullptr};

        void loadDoors(){
			const bool lowMem = mixerIsLowMem();
			static const char* doorLPaths[] = {
				"romfs/gfx/office/doors/left/door_0.png",
				"romfs/gfx/office/doors/left/door_1.png",
				"romfs/gfx/office/doors/left/door_2.png",
				"romfs/gfx/office/doors/left/door_3.png",
				"romfs/gfx/office/doors/left/door_4.png",
				"romfs/gfx/office/doors/left/door_5.png",
				"romfs/gfx/office/doors/left/door_6.png",
				"romfs/gfx/office/doors/left/door_7.png",
				"romfs/gfx/office/doors/left/door_8.png",
				"romfs/gfx/office/doors/left/door_9.png",
				"romfs/gfx/office/doors/left/door_10.png",
				"romfs/gfx/office/doors/left/door_11.png",
				"romfs/gfx/office/doors/left/door_12.png",
				"romfs/gfx/office/doors/left/door_13.png"
			};
			for (int i = 0; i < 14; i++) {
				if (doorLeft[i]) continue;
				if (lowMem && (i & 1)) continue;
				doorLeft[i] = loadPng4444(doorLPaths[i]);
				if (!doorLeft[i]) {
					LOG("WARNING: failed to load %s\n", doorLPaths[i]);
				}
			}


			static const char* doorRPaths[] = {
				"romfs/gfx/office/doors/right/door_0.png",
				"romfs/gfx/office/doors/right/door_1.png",
				"romfs/gfx/office/doors/right/door_2.png",
				"romfs/gfx/office/doors/right/door_3.png",
				"romfs/gfx/office/doors/right/door_4.png",
				"romfs/gfx/office/doors/right/door_5.png",
				"romfs/gfx/office/doors/right/door_6.png",
				"romfs/gfx/office/doors/right/door_7.png",
				"romfs/gfx/office/doors/right/door_8.png",
				"romfs/gfx/office/doors/right/door_9.png",
				"romfs/gfx/office/doors/right/door_10.png",
				"romfs/gfx/office/doors/right/door_11.png",
				"romfs/gfx/office/doors/right/door_12.png",
				"romfs/gfx/office/doors/right/door_13.png"
			};
			for (int i = 0; i < 14; i++) {
				if (doorRight[i]) continue;
				if (lowMem && (i & 1)) continue;
				doorRight[i] = loadPng4444(doorRPaths[i]);
				if (!doorRight[i]) {
					LOG("WARNING: failed to load %s\n", doorRPaths[i]);
				}
			}
        }
        void unloadDoors(){
			for (int i = 0; i < 14; i++) {
				freeImage(doorLeft[i]);
				doorLeft[i] = nullptr;

				freeImage(doorRight[i]);
				doorRight[i] = nullptr;
			}
        }

		Image *hallucinations[4] = {nullptr};

		void loadHallucinations(){
			static const char* hallucinationsPaths[] = {
				"romfs/gfx/office/hallucinations/ditto1.png",
				"romfs/gfx/office/hallucinations/ditto2.png",
				"romfs/gfx/office/hallucinations/bonnie.png",
				"romfs/gfx/office/hallucinations/freddy.png"
			};
			for (int i = 0; i < 4; i++) {
				if (hallucinations[i]) continue;
				hallucinations[i] = loadPng5650(hallucinationsPaths[i]);
				if (!hallucinations[i]) {
					LOG("WARNING: failed to load %s\n", hallucinationsPaths[i]);
				}
			}
        }
        void unloadHallucinations(){
			for (int i = 0; i < 4; i++) {
				freeImage(hallucinations[i]);
				hallucinations[i] = nullptr;
			}
        }
    }

    namespace UI{
        namespace office{
            Image *powerBar[4] = {nullptr};
            Image *usageFrame = nullptr;;
            Image *powerLeft = nullptr;;

            void loadPowerInfo(){
				static const char* powerBarPaths[] = {
					"romfs/gfx/office/ui/bar_1.png",
					"romfs/gfx/office/ui/bar_2.png",
					"romfs/gfx/office/ui/bar_3.png",
					"romfs/gfx/office/ui/bar_4.png"
				};
				for (int i = 0; i < 4; i++) {
					if (powerBar[i]) continue;
					powerBar[i] = loadPngT8(powerBarPaths[i]);
					if (!powerBar[i]) {
						LOG("WARNING: failed to load %s\n", powerBarPaths[i]);
					}
				}


				if (usageFrame) return;
                usageFrame = loadPngT4("romfs/gfx/office/ui/usage.png");
				if (!usageFrame) LOG("WARNING: failed to load usage.png\n");

				if (powerLeft) return;
                powerLeft = loadPngT4("romfs/gfx/office/ui/powerLeft.png");
				if (!powerLeft) LOG("WARNING: failed to load powerLeft.png\n");
            }
            void unloadPowerInfo(){
                for (int i = 0; i < 4; i++) {
                    freeImage(powerBar[i]);
                    powerBar[i] = nullptr;
                }

                freeImage(usageFrame);
				usageFrame = nullptr;
                freeImage(powerLeft);
				powerLeft = nullptr;
            }

            Image *AM = nullptr;
            Image *Night = nullptr;

            void loadTimeInfo(){
				if (AM) return;
                AM = loadPngT8("romfs/gfx/office/ui/AM.png");
				if (!AM) LOG("WARNING: failed to load AM.png\n");

				if (Night) return;
                Night = loadPngT8("romfs/gfx/office/ui/Night.png");
				if (!Night) LOG("WARNING: failed to load Night.png\n");
            }
            void unloadTimeInfo(){
                freeImage(AM);
				AM = nullptr;
                freeImage(Night);
				Night = nullptr;
            }

			Image *muteCall = nullptr;

			void loadMuteCall(){
				if (muteCall) return;
                muteCall = loadPngT8("romfs/gfx/office/ui/mute_call.png");
				if (!muteCall) LOG("WARNING: failed to load mute_call.png\n");
            }
            void unloadMuteCall(){
                freeImage(muteCall);
				muteCall = nullptr;
            }

            Image *camFlip[11] = {nullptr};

            void loadCamFlip(){
				static const char* camFlipPaths[] = {
					"romfs/gfx/office/camera/animation/flip_0.png",
					"romfs/gfx/office/camera/animation/flip_1.png",
					"romfs/gfx/office/camera/animation/flip_2.png",
					"romfs/gfx/office/camera/animation/flip_3.png",
					"romfs/gfx/office/camera/animation/flip_4.png",
					"romfs/gfx/office/camera/animation/flip_5.png",
					"romfs/gfx/office/camera/animation/flip_6.png",
					"romfs/gfx/office/camera/animation/flip_7.png",
					"romfs/gfx/office/camera/animation/flip_8.png",
					"romfs/gfx/office/camera/animation/flip_9.png",
					"romfs/gfx/office/camera/animation/flip_10.png"
				};
				const bool lowMem = mixerIsLowMem();
				for (int i = 0; i < 11; i++) {
					if (camFlip[i]) continue;
					if (lowMem && (i & 1)) continue;
					camFlip[i] = loadPng4444(camFlipPaths[i]);
					if (!camFlip[i]) {
						LOG("WARNING: failed to load %s\n", camFlipPaths[i]);
					}
				}
            }
            void unloadCamFlip(){
                for (int i = 0; i < 11; i++) {
                    freeImage(camFlip[i]);
                    camFlip[i] = nullptr;
                }
            }

            Image *foxyRun[14] = {nullptr};
            bool foxyRunLoaded = false;
            int foxyRunFrame = -1;
            bool foxyRunWanted = false;

            void loadFoxyRun(){
                if (foxyRunLoaded) return;
				static const char* foxyRunPaths[] = {
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/0.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/1.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/2.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/3.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/4.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/5.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/6.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/7.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/8.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/9.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/10.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/11.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/12.png",
					"romfs/gfx/office/camera/animatronic/cam2a/foxyrun/13.png"
				};
				for (int i = 0; i < 14; i++) {
					if (foxyRun[i]) continue;
					foxyRun[i] = loadPng5650(foxyRunPaths[i]);
					if (!foxyRun[i]) {
						LOG("WARNING: failed to load %s\n", foxyRunPaths[i]);
					}
				}
				foxyRunLoaded = true;
            }

            void unloadFoxyRun(){
                for (int i = 0; i < 14; i++) {
                    freeImage(foxyRun[i]);
                    foxyRun[i] = nullptr;
                }
				foxyRunLoaded = false;
				foxyRunFrame = -1;
				foxyRunWanted = false;
            }

            Image *cams[11];
            Image *camsRight[11];
			Image *cam2aFlicker = nullptr;

			static std::string camPath[11];
			static std::string camRightPath[11];
			static std::string cam2aPath;

			static std::map<std::string, Image*> camCache;
			static size_t camPreloadIndex = 0;
			static const char* camPreloadPaths[] = {
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-empty",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-empty-r",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddy",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddy&bonnie",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddy&bonnie-r",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddy&chica",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddy&chica-r",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddy-r",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddyStare",
                "romfs/gfx/office/camera/animatronic/cam1a/cam1a-freddyStare-r",
                "romfs/gfx/office/camera/animatronic/cam1b/cam1b-bonnie",
                "romfs/gfx/office/camera/animatronic/cam1b/cam1b-bonnieclose",
                "romfs/gfx/office/camera/animatronic/cam1b/cam1b-chica",
                "romfs/gfx/office/camera/animatronic/cam1b/cam1b-chicaclose",
                "romfs/gfx/office/camera/animatronic/cam1b/cam1b-freddy",
                "romfs/gfx/office/camera/animatronic/cam1c/cam1c-foxy1",
                "romfs/gfx/office/camera/animatronic/cam1c/cam1c-foxy2",
                "romfs/gfx/office/camera/animatronic/cam1c/cam1c-foxy3",
                "romfs/gfx/office/camera/animatronic/cam1c/cam1c-foxy4",
                "romfs/gfx/office/camera/animatronic/cam2a/cam2a-bonnie",
                "romfs/gfx/office/camera/animatronic/cam2b/cam2b-bonnie",
                "romfs/gfx/office/camera/animatronic/cam2b/cam2b-bonnieScare",
                "romfs/gfx/office/camera/animatronic/cam3/cam3-bonnie",
                "romfs/gfx/office/camera/animatronic/cam4a/cam4a-chica",
                "romfs/gfx/office/camera/animatronic/cam4a/cam4a-chicaclose",
                "romfs/gfx/office/camera/animatronic/cam4a/cam4a-chicaclose-r",
                "romfs/gfx/office/camera/animatronic/cam4a/cam4a-freddy",
                "romfs/gfx/office/camera/animatronic/cam4b/cam4b-chica",
                "romfs/gfx/office/camera/animatronic/cam4b/cam4b-chicaScare",
                "romfs/gfx/office/camera/animatronic/cam4b/cam4b-freddy",
                "romfs/gfx/office/camera/animatronic/cam4b/cam4b-freddy-r",
                "romfs/gfx/office/camera/animatronic/cam5/cam5-bonnie",
                "romfs/gfx/office/camera/animatronic/cam5/cam5-bonnie-r",
                "romfs/gfx/office/camera/animatronic/cam5/cam5-bonnieclose",
                "romfs/gfx/office/camera/animatronic/cam5/cam5-bonnieclose-r",
                "romfs/gfx/office/camera/animatronic/cam7/cam7-chica",
                "romfs/gfx/office/camera/animatronic/cam7/cam7-chica-r",
                "romfs/gfx/office/camera/animatronic/cam7/cam7-chicaclose",
                "romfs/gfx/office/camera/animatronic/cam7/cam7-chicaclose-r",
                "romfs/gfx/office/camera/animatronic/cam7/cam7-freddy",
                "romfs/gfx/office/camera/animatronic/cam7/cam7-freddy-r",
                "romfs/gfx/office/camera/main/cam1a",
                "romfs/gfx/office/camera/main/cam1a-r",
                "romfs/gfx/office/camera/main/cam1b",
                "romfs/gfx/office/camera/main/cam1b-r",
                "romfs/gfx/office/camera/main/cam1c",
                "romfs/gfx/office/camera/main/cam1c-r",
                "romfs/gfx/office/camera/main/cam2a",
                "romfs/gfx/office/camera/main/cam2a-l",
                "romfs/gfx/office/camera/main/cam2a-r",
                "romfs/gfx/office/camera/main/cam2b",
                "romfs/gfx/office/camera/main/cam2b-egg1",
                "romfs/gfx/office/camera/main/cam2b-egg1-r",
                "romfs/gfx/office/camera/main/cam2b-egg2",
                "romfs/gfx/office/camera/main/cam2b-egg2-r",
                "romfs/gfx/office/camera/main/cam2b-r",
                "romfs/gfx/office/camera/main/cam3",
                "romfs/gfx/office/camera/main/cam4a",
                "romfs/gfx/office/camera/main/cam4a-egg1",
                "romfs/gfx/office/camera/main/cam4a-egg1-r",
                "romfs/gfx/office/camera/main/cam4a-egg2",
                "romfs/gfx/office/camera/main/cam4a-egg2-r",
                "romfs/gfx/office/camera/main/cam4a-r",
                "romfs/gfx/office/camera/main/cam4b",
                "romfs/gfx/office/camera/main/cam4b-r",
                "romfs/gfx/office/camera/main/cam5",
                "romfs/gfx/office/camera/main/cam5-egg",
                "romfs/gfx/office/camera/main/cam5-egg-r",
                "romfs/gfx/office/camera/main/cam5-r",
                "romfs/gfx/office/camera/main/cam6",
                "romfs/gfx/office/camera/main/cam7",
                "romfs/gfx/office/camera/main/cam7-r"
			};
			static const size_t camPreloadCount = sizeof(camPreloadPaths) / sizeof(camPreloadPaths[0]);
			static const size_t camPreloadMainStart = 41;
			static bool camBaseOnly = false;
			static bool camsOwned[11] = {};
			static bool camsRightOwned[11] = {};

			static Image* camCacheGet(const std::string& path){
				auto it = camCache.find(path);
				if (it != camCache.end()) return it->second;
				Image* img = loadPng5650((path + ".png").c_str());
				if (img) camCache[path] = img;
				return img;
			}

			static void camCacheClear(){
				for (auto& kv : camCache) freeImage(kv.second);
				camCache.clear();
			}

			void setCamCacheMode(bool baseOnly){
				camBaseOnly = baseOnly;
				camPreloadIndex = baseOnly ? camPreloadMainStart : 0;
			}

			static bool useCacheForPath(const std::string& path){
				return !camBaseOnly || path.find("/animatronic/") == std::string::npos;
			}

			static Image* camPendingFree[512];
			static volatile int camPendingFreeCount = 0;

			static void camDeferFree(Image* img){
				if (!img) return;
				int i = camPendingFreeCount;
				if (i < 512) {
					camPendingFree[i] = img;
					camPendingFreeCount = i + 1;
				} else {
					freeImage(img);
				}
			}

			void drainCamPendingFrees(){
				int n = camPendingFreeCount;
				camPendingFreeCount = 0;
				for (int i = 0; i < n; i++) freeImage(camPendingFree[i]);
			}

			static void camSlotSet(int i, bool right, const std::string& path){
				Image** slot = right ? &camsRight[i] : &cams[i];
				bool* owned = right ? &camsRightOwned[i] : &camsOwned[i];
				std::string* cur = right ? &camRightPath[i] : &camPath[i];

				if (*cur == path && *slot != nullptr) return;

				Image* img = nullptr;
				bool own = false;
				if (useCacheForPath(path)){
					img = camCacheGet(path);
				} else {
					img = loadPng5650((path + ".png").c_str());
					own = true;
				}

				Image* old = *slot;
				bool oldOwned = *owned;
				*slot = img;
				*owned = own;
				*cur = path;

				if (oldOwned && old) camDeferFree(old);
			}

			bool preloadCamsStep(int maxImages){
				int n = 0;
				while (camPreloadIndex < camPreloadCount && n < maxImages){
					camCacheGet(camPreloadPaths[camPreloadIndex]);
					camPreloadIndex++;
					n++;
				}
				return camPreloadIndex >= camPreloadCount;
			}

			bool camsPreloaded(){
				return camPreloadIndex >= camPreloadCount;
			}

            float freddyPosition = 0;
            float bonniePosition = 0;
            float chicaPosition = 0;
            float foxyPosition = 0;
            bool bonnieCam1bClose = false;
            bool chicaD1          = false;
			int goldenFreddyState = 0;
			int camScareRoll = 0;

            bool loaded = false;

			int picRoll = 50;
			void rerollPic(){ picRoll = rand() % 100 + 1; }
			int getPicRoll(){ return picRoll; }

            static void loadCamTo(int i, const std::string& path, const std::string& rightPath = ""){
				const bool rightNeeded = (i != 5 && i != 9);
				const std::string rp = rightNeeded
					? (rightPath.empty() ? path + "-r" : rightPath)
					: std::string();

				camSlotSet(i, false, path);
				if (rightNeeded) {
					camSlotSet(i, true, rp);
				} else {
					camsRight[i] = nullptr;
					camsRightOwned[i] = false;
					camRightPath[i].clear();
				}
			}

            void loadCams(int viewCam) {
				(void)viewCam;

                auto getPath = [](const std::string& basePath, const std::string& suffix) -> std::string {
                    return "romfs/gfx/office/camera/" + basePath + suffix;
                };

                if (freddyPosition == 0 && bonniePosition == 0 && chicaPosition == 0) {
                    loadCamTo(0, getPath("main/", "cam1a"));
                } else if (freddyPosition == 0 && bonniePosition > 0 && chicaPosition == 0) {
                    loadCamTo(0, getPath("animatronic/cam1a/", "cam1a-freddy&chica"));
                } else if (freddyPosition == 0 && bonniePosition == 0 && chicaPosition > 0) {
                    loadCamTo(0, getPath("animatronic/cam1a/", "cam1a-freddy&bonnie"));
                } else if (freddyPosition == 0 && bonniePosition > 0 && chicaPosition > 0) {
					loadCamTo(0, (picRoll <= 10)
									? getPath("animatronic/cam1a/", "cam1a-freddyStare")
									: getPath("animatronic/cam1a/", "cam1a-freddy"));
                } else {
                    loadCamTo(0, getPath("animatronic/cam1a/", "cam1a-empty"));
                }

                const std::string cam1bRight = getPath("main/", "cam1b-r");
                if (chicaPosition == 1) {
                    loadCamTo(1, getPath("animatronic/cam1b/", chicaD1 ? "cam1b-chicaclose" : "cam1b-chica"), cam1bRight);
                } else if (bonniePosition == 1) {
                    loadCamTo(1, getPath("animatronic/cam1b/", bonnieCam1bClose ? "cam1b-bonnieclose" : "cam1b-bonnie"), cam1bRight);
                } else if (freddyPosition == 1) {
                    loadCamTo(1, getPath("animatronic/cam1b/", "cam1b-freddy"), cam1bRight);
                } else {
                    loadCamTo(1, getPath("main/", "cam1b"), cam1bRight);
                }

                int foxyPosInt = static_cast<int>(foxyPosition);
                const std::string cam1cRight = getPath("main/", "cam1c-r");
                switch (foxyPosInt) {
                    case 0:
                        loadCamTo(2, getPath("main/", "cam1c"), cam1cRight);
                        break;
                    case 1:
                        loadCamTo(2, getPath("animatronic/cam1c/", "cam1c-foxy1"), cam1cRight);
                        break;
                    case 2:
                        loadCamTo(2, getPath("animatronic/cam1c/", "cam1c-foxy2"), cam1cRight);
                        break;
                    case 3:
                        loadCamTo(2, getPath("animatronic/cam1c/",
                            (picRoll <= 10) ? "cam1c-foxy4" : "cam1c-foxy3"), cam1cRight);
                        break;
                    default:
                        loadCamTo(2, getPath("animatronic/cam1c/", "cam1c-foxy3"), cam1cRight);
                        break;
                }

				loadCamTo(3, (bonniePosition == 3)
								? getPath("animatronic/cam2a/", "cam2a-bonnie")
								: getPath("main/", "cam2a"),
								getPath("main/", "cam2a-r"));

				std::string flickerPath = (bonniePosition == 3)
									? getPath("main/", "cam2a")
									: getPath("main/", "cam2a-l");
				if (cam2aPath != flickerPath || cam2aFlicker == nullptr) {
					cam2aPath = flickerPath;
					cam2aFlicker = camCacheGet(flickerPath);
				}

                loadCamTo(4, (bonniePosition == 5)
                ? ((save::whichNight >= 4 && camScareRoll >= 29)
                        ? getPath("animatronic/cam2b/", "cam2b-bonnieScare")
                        : getPath("animatronic/cam2b/", "cam2b-bonnie"))
								: (goldenFreddyState >= 1 ? getPath("main/", "cam2b-egg2")
												: (picRoll == 1 ? getPath("main/", "cam2b-egg1")
																: getPath("main/", "cam2b"))),
				(bonniePosition == 5) ? getPath("main/", "cam2b-r") : "");

                loadCamTo(5, (bonniePosition == 4)
                                ? getPath("animatronic/cam3/", "cam3-bonnie")
                                : getPath("main/", "cam3"));

                const std::string cam4aRight = getPath("main/", "cam4a-r");
                if (chicaPosition == 3 || chicaPosition == 4) {
                    if (chicaD1) loadCamTo(6, getPath("animatronic/cam4a/", "cam4a-chicaclose"));
                    else        loadCamTo(6, getPath("animatronic/cam4a/", "cam4a-chica"), cam4aRight);
                } else if (freddyPosition == 4) {
                    loadCamTo(6, getPath("animatronic/cam4a/", "cam4a-freddy"), cam4aRight);
                } else {
                    if (picRoll == 99) {
                        loadCamTo(6, getPath("main/", "cam4a-egg1"));
                    } else if (picRoll == 100) {
                        loadCamTo(6, getPath("main/", "cam4a-egg2"));
                    } else {
                        loadCamTo(6, getPath("main/", "cam4a"), cam4aRight);
                    }
                }

                const std::string cam4bRight = getPath("main/", "cam4b-r");
                if (chicaPosition == 5) {
                    loadCamTo(7, (save::whichNight >= 4 && camScareRoll >= 29)
                        ? getPath("animatronic/cam4b/", "cam4b-chicaScare")
                        : getPath("animatronic/cam4b/", "cam4b-chica"), cam4bRight);
                } else if (freddyPosition == 5) {
                    loadCamTo(7, getPath("animatronic/cam4b/", "cam4b-freddy"));
                } else {
                    loadCamTo(7, getPath("main/", "cam4b"), cam4bRight);
                }

                loadCamTo(8, (bonniePosition == 7)
							? ((picRoll <= 10)
									? getPath("animatronic/cam5/", "cam5-bonnieclose")
									: getPath("animatronic/cam5/", "cam5-bonnie"))
							: ((picRoll <= 5)
									? getPath("main/", "cam5-egg")
									: getPath("main/", "cam5")));

                loadCamTo(9, getPath("main/", "cam6"));

                if (chicaPosition == 7 || chicaPosition == 8) {
                    loadCamTo(10, getPath("animatronic/cam7/", chicaD1 ? "cam7-chicaclose" : "cam7-chica"));
                } else if (freddyPosition == 2) {
                    loadCamTo(10, getPath("animatronic/cam7/", "cam7-freddy"));
                } else {
                    loadCamTo(10, getPath("main/", "cam7"));
                }

				if (foxyRunWanted && !foxyRunLoaded) loadFoxyRun();

                loaded = true;
            }

            void unloadCams(){
				drainCamPendingFrees();
				for (int i = 0; i < 11; i++) {
					if (camsOwned[i] && cams[i]) freeImage(cams[i]);
					if (camsRightOwned[i] && camsRight[i]) freeImage(camsRight[i]);
					cams[i] = nullptr;
					camsRight[i] = nullptr;
					camsOwned[i] = false;
					camsRightOwned[i] = false;
					camPath[i].clear();
					camRightPath[i].clear();
				}
				cam2aFlicker = nullptr;
				cam2aPath.clear();
				camCacheClear();
				camPreloadIndex = 0;
				loaded = false;
			}

            Image *camNames[11] = {nullptr};
            Image *camButtons[11] = {nullptr};
            Image *camButtonsSelected[11] = {nullptr};
            Image *camBorder = nullptr;
            Image *recording = nullptr;
            Image *camMap = nullptr;
            Image *camMap2 = nullptr;
            Image *monitorButton = nullptr;
            Image *mapIcons = nullptr;
            Image *pause = nullptr;
            Image *pauseContinue = nullptr;
            Image *pauseMenu = nullptr;

            void loadCamUi(){
				if (camBorder) return;
                camBorder = loadPngT4("romfs/gfx/office/ui/camera_border.png");
				if (!camBorder) LOG("WARNING: failed to load camera_border.png\n");

				if (camMap) return;
                camMap = loadPngT4("romfs/gfx/office/ui/camera-map.png");
				if (!camMap) LOG("WARNING: failed to load camMap.png\n");
				camMap2 = loadPngT4("romfs/gfx/office/ui/camera-map2.png");
				if (!camMap2) LOG("WARNING: failed to load camera-map2.png\n");

				if (!monitorButton) {
					monitorButton = loadPngT8("romfs/gfx/office/ui/monitor_button.png");
					if (!monitorButton) LOG("WARNING: failed to load monitor_button.png\n");
				}

				if (mapIcons) return;
                mapIcons = loadPng5650("romfs/gfx/office/ui/mapIcons.png");
				if (!mapIcons) LOG("WARNING: failed to load mapIcons.png\n");

				if (pause) return;
                pause = loadPngT8("romfs/gfx/office/ui/pause.png");
				if (!pause) LOG("WARNING: failed to load pause.png\n");

				if (pauseContinue) return;
                pauseContinue = loadPngT8("romfs/gfx/office/ui/continue.png");
				if (!pauseContinue) LOG("WARNING: failed to load continue.png\n");

				if (pauseMenu) return;
                pauseMenu = loadPngT8("romfs/gfx/office/ui/menu.png");
				if (!pauseMenu) LOG("WARNING: failed to load menu.png\n");

				if (recording) return;
                recording = loadPngT8("romfs/gfx/office/ui/recording.png");
				if (!recording) LOG("WARNING: failed to load recording.png\n");

				static const char* camNamesPaths[] = {
					"romfs/gfx/office/ui/cam-names/ShowStage.png",
					"romfs/gfx/office/ui/cam-names/DiningArea.png",
					"romfs/gfx/office/ui/cam-names/PirateCove.png",
					"romfs/gfx/office/ui/cam-names/W-Hall.png",
					"romfs/gfx/office/ui/cam-names/W-Hall-corner.png",
					"romfs/gfx/office/ui/cam-names/SupplyCloset.png",
					"romfs/gfx/office/ui/cam-names/E-Hall.png",
					"romfs/gfx/office/ui/cam-names/E-Hall-corner.png",
					"romfs/gfx/office/ui/cam-names/Backstage.png",
					"romfs/gfx/office/ui/cam-names/Kitchen.png",
					"romfs/gfx/office/ui/cam-names/Restrooms.png"
				};
				for (int i = 0; i < 11; i++) {
					if (camNames[i]) continue;
					camNames[i] = loadPngT4(camNamesPaths[i]);
					if (!camNames[i]) {
						LOG("WARNING: failed to load %s\n", camNamesPaths[i]);
					}
				}


				int oldSwizzleToVRam = swizzleToVRam;
				swizzleToVRam = 0;

				static const char* camButtonsPaths[] = {
					"romfs/gfx/office/camera/main/buttons/cam1a.png",
					"romfs/gfx/office/camera/main/buttons/cam1b.png",
					"romfs/gfx/office/camera/main/buttons/cam1c.png",
					"romfs/gfx/office/camera/main/buttons/cam2a.png",
					"romfs/gfx/office/camera/main/buttons/cam2b.png",
					"romfs/gfx/office/camera/main/buttons/cam3.png",
					"romfs/gfx/office/camera/main/buttons/cam4a.png",
					"romfs/gfx/office/camera/main/buttons/cam4b.png",
					"romfs/gfx/office/camera/main/buttons/cam5.png",
					"romfs/gfx/office/camera/main/buttons/cam6.png",
					"romfs/gfx/office/camera/main/buttons/cam7.png"
				};
				for (int i = 0; i < 11; i++) {
					if (camButtons[i]) continue;
					camButtons[i] = loadPngT8(camButtonsPaths[i]);
					if (!camButtons[i]) {
						LOG("WARNING: failed to load %s\n", camButtonsPaths[i]);
					}
				}

				static const char* camButtonsSelectedPaths[] = {
					"romfs/gfx/office/camera/main/buttons/cam1a-s.png",
					"romfs/gfx/office/camera/main/buttons/cam1b-s.png",
					"romfs/gfx/office/camera/main/buttons/cam1c-s.png",
					"romfs/gfx/office/camera/main/buttons/cam2a-s.png",
					"romfs/gfx/office/camera/main/buttons/cam2b-s.png",
					"romfs/gfx/office/camera/main/buttons/cam3-s.png",
					"romfs/gfx/office/camera/main/buttons/cam4a-s.png",
					"romfs/gfx/office/camera/main/buttons/cam4b-s.png",
					"romfs/gfx/office/camera/main/buttons/cam5-s.png",
					"romfs/gfx/office/camera/main/buttons/cam6-s.png",
					"romfs/gfx/office/camera/main/buttons/cam7-s.png"
				};
				for (int i = 0; i < 11; i++) {
					if (camButtonsSelected[i]) continue;
					camButtonsSelected[i] = loadPngT8(camButtonsSelectedPaths[i]);
					if (!camButtonsSelected[i]) {
						LOG("WARNING: failed to load %s\n", camButtonsSelectedPaths[i]);
					}
				}

				swizzleToVRam = oldSwizzleToVRam;
            }
            void unloadCamUi(){
                freeImage(camBorder);
				camBorder = nullptr;
                freeImage(camMap);
				camMap = nullptr;
                freeImage(camMap2);
				camMap2 = nullptr;
                freeImage(monitorButton);
				monitorButton = nullptr;
                freeImage(mapIcons);
				mapIcons = nullptr;
                freeImage(pause);
				pause = nullptr;
                freeImage(pauseContinue);
				pauseContinue = nullptr;
                freeImage(pauseMenu);
				pauseMenu = nullptr;
                freeImage(recording);
				recording = nullptr;

				for (int i = 0; i < 11; i++) {
					freeImage(camNames[i]);
					camNames[i] = nullptr;

					freeImage(camButtons[i]);
					camButtons[i] = nullptr;

					freeImage(camButtonsSelected[i]);
					camButtonsSelected[i] = nullptr;
				}

				unloadFoxyRun();
            }
        }

        namespace customnight{
            Image *icons[4] = {nullptr};
            Image *reticle = nullptr;
            Image *instructions[2] = {nullptr};
            Image *title = nullptr;
            Image *arrows[2] = {nullptr};
            Image *levelDesc = nullptr;
            Image *difficulty = nullptr;
            Image *names[4] = {nullptr};
            Image *create = nullptr;
            Image *exit = nullptr;
            Image *goldFreddy = nullptr;

            void loadIcons(){
				static const char* iconsPaths[] = {
					"romfs/gfx/customnight/icons/freddy.png",
					"romfs/gfx/customnight/icons/bonnie.png",
					"romfs/gfx/customnight/icons/chika.png",
					"romfs/gfx/customnight/icons/foxy.png"
				};
				for (int i = 0; i < 4; i++) {
					if (icons[i]) continue;
					icons[i] = loadPng5650(iconsPaths[i]);
					if (!icons[i]) {
						LOG("WARNING: failed to load %s\n", iconsPaths[i]);
					}
				}
			}
            void unloadIcons(){
                for (int i = 0; i < 4; i++) {
                    freeImage(icons[i]);
                    icons[i] = nullptr;
                }
            }

            void loadReticle(){
				if (reticle) return;
                reticle = loadPngT8("romfs/gfx/customnight/icons/reticle.png");
				if (!reticle) LOG("WARNING: failed to load reticle.png\n");
            }
            void unloadReticle(){
                freeImage(reticle);
				reticle = nullptr;
            }

            void loadInstructions(){
                instructions[0] = loadPngT8("romfs/gfx/customnight/ui/L.png");
				if (!instructions[0]) LOG("WARNING: failed to load L.png\n");

                instructions[1] = loadPngT8("romfs/gfx/customnight/ui/R.png");
				if (!instructions[1]) LOG("WARNING: failed to load R.png\n");
            }
            void unloadInstructions(){
                for (int i = 0; i < 2; i++) {
                    freeImage(instructions[i]);
                    instructions[i] = nullptr;
                }
            }

            void loadTitle(){
				if (title) return;
                title = loadPngT8("romfs/gfx/customnight/ui/title.png");
				if (!title) LOG("WARNING: failed to load title.png\n");
            }
            void unloadTitle(){
                freeImage(title);
				title = nullptr;
            }

            void loadArrows(){
                arrows[0] = loadPngT8("romfs/gfx/customnight/ui/left.png");
				if (!arrows[0]) LOG("WARNING: failed to load left.png\n");

                arrows[1] = loadPngT8("romfs/gfx/customnight/ui/right.png");
				if (!arrows[1]) LOG("WARNING: failed to load right.png\n");
            }
            void unloadArrows(){
                for (int i = 0; i < 2; i++) {
                    freeImage(arrows[i]);
                    arrows[i] = nullptr;
                }
            }

            void loadText(){
				if (levelDesc) return;
                levelDesc = loadPngT8("romfs/gfx/customnight/ui/AI.png");
				if (!levelDesc) LOG("WARNING: failed to load AI.png\n");

				if (difficulty) return;
                difficulty = loadPngT8("romfs/gfx/customnight/ui/difficulty.png");
				if (!difficulty) LOG("WARNING: failed to load difficulty.png\n");
            }
            void unloadText(){
                freeImage(levelDesc);
				levelDesc = nullptr;
                freeImage(difficulty);
				difficulty = nullptr;
            }

            void loadNames(){
				static const char* namesPaths[] = {
					"romfs/gfx/customnight/ui/freddy.png",
					"romfs/gfx/customnight/ui/bonnie.png",
					"romfs/gfx/customnight/ui/chika.png",
					"romfs/gfx/customnight/ui/foxy.png"
				};
				for (int i = 0; i < 4; i++) {
					if (names[i]) continue;
					names[i] = loadPngT8(namesPaths[i]);
					if (!names[i]) {
						LOG("WARNING: failed to load %s\n", namesPaths[i]);
					}
				}
            }
            void unloadNames(){
                for (int i = 0; i < 4; i++) {
                    freeImage(names[i]);
                    names[i] = nullptr;
                }
            }

            void loadActions(){
				if (create) return;
                create = loadPng5650("romfs/gfx/customnight/ui/create.png");
				if (!create) LOG("WARNING: failed to load create.png\n");

				if (exit) return;
                exit = loadPng5650("romfs/gfx/customnight/ui/exit.png");
				if (!exit) LOG("WARNING: failed to load exit.png\n");
            }
            void unloadActions(){
                freeImage(create);
				create = nullptr;
                freeImage(exit);
				exit = nullptr;
            }

            void loadGoldenFreddy(){
				if (goldFreddy) return;
                goldFreddy = loadPng5650("romfs/gfx/jumpscare/gold.png");
				if (!goldFreddy) LOG("WARNING: failed to load gold.png\n");
            }
            void unloadGoldenFreddy(){
                freeImage(goldFreddy);
				goldFreddy = nullptr;
            }
        }
    }

    namespace n_jumpscare{
        Image *jumpscareAnim[11];
		Image *jumpscareAnim2[14];
        float whichJumpscare;

        bool loaded = false;

        void loadFreddy(){
			static const char* jumpscareAnimPaths[] = {
				"romfs/gfx/jumpscare/freddy/0.png",
				"romfs/gfx/jumpscare/freddy/1.png",
				"romfs/gfx/jumpscare/freddy/2.png",
				"romfs/gfx/jumpscare/freddy/3.png",
				"romfs/gfx/jumpscare/freddy/4.png",
				"romfs/gfx/jumpscare/freddy/5.png",
				"romfs/gfx/jumpscare/freddy/6.png",
				"romfs/gfx/jumpscare/freddy/7.png",
				"romfs/gfx/jumpscare/freddy/8.png",
				"romfs/gfx/jumpscare/freddy/9.png",
				"romfs/gfx/jumpscare/freddy/10.png"
			};
			for (int i = 0; i < 11; i++) {
				jumpscareAnim[i] = loadPng5650(jumpscareAnimPaths[i]);
				if (!jumpscareAnim[i]) {
					LOG("WARNING: failed to load %s\n", jumpscareAnimPaths[i]);
				}
			}

			loaded = true;
		}

		void loadFreddy2(){
			static const char* jumpscareAnim2Paths[] = {
				"romfs/gfx/jumpscare/freddy2/0.png",
				"romfs/gfx/jumpscare/freddy2/1.png",
				"romfs/gfx/jumpscare/freddy2/2.png",
				"romfs/gfx/jumpscare/freddy2/3.png",
				"romfs/gfx/jumpscare/freddy2/4.png",
				"romfs/gfx/jumpscare/freddy2/5.png",
				"romfs/gfx/jumpscare/freddy2/6.png",
				"romfs/gfx/jumpscare/freddy2/7.png",
				"romfs/gfx/jumpscare/freddy2/8.png",
				"romfs/gfx/jumpscare/freddy2/9.png",
				"romfs/gfx/jumpscare/freddy2/10.png",
				"romfs/gfx/jumpscare/freddy2/11.png",
				"romfs/gfx/jumpscare/freddy2/12.png",
				"romfs/gfx/jumpscare/freddy2/13.png"
			};
			for (int i = 0; i < 14; i++) {
				jumpscareAnim2[i] = loadPng5650(jumpscareAnim2Paths[i]);
				if (!jumpscareAnim2[i]) {
					LOG("WARNING: failed to load %s\n", jumpscareAnim2Paths[i]);
				}
			}

			loaded = true;
		}

        void loadBonnie(){
			static const char* jumpscareAnimPaths[] = {
				"romfs/gfx/jumpscare/bonnie/0.png",
				"romfs/gfx/jumpscare/bonnie/1.png",
				"romfs/gfx/jumpscare/bonnie/2.png",
				"romfs/gfx/jumpscare/bonnie/3.png",
				"romfs/gfx/jumpscare/bonnie/4.png",
				"romfs/gfx/jumpscare/bonnie/5.png",
				"romfs/gfx/jumpscare/bonnie/6.png",
				"romfs/gfx/jumpscare/bonnie/7.png",
				"romfs/gfx/jumpscare/bonnie/8.png",
				"romfs/gfx/jumpscare/bonnie/9.png",
				"romfs/gfx/jumpscare/bonnie/10.png"
			};
			for (int i = 0; i < 11; i++) {
				jumpscareAnim[i] = loadPng5650(jumpscareAnimPaths[i]);
				if (!jumpscareAnim[i]) {
					LOG("WARNING: failed to load %s\n", jumpscareAnimPaths[i]);
				}
			}

			loaded = true;
		}

		void loadChica(){
			static const char* jumpscareAnimPaths[] = {
				"romfs/gfx/jumpscare/chica/0.png",
				"romfs/gfx/jumpscare/chica/1.png",
				"romfs/gfx/jumpscare/chica/2.png",
				"romfs/gfx/jumpscare/chica/3.png",
				"romfs/gfx/jumpscare/chica/4.png",
				"romfs/gfx/jumpscare/chica/5.png",
				"romfs/gfx/jumpscare/chica/6.png",
				"romfs/gfx/jumpscare/chica/7.png",
				"romfs/gfx/jumpscare/chica/8.png",
				"romfs/gfx/jumpscare/chica/9.png",
				"romfs/gfx/jumpscare/chica/10.png"
			};
			for (int i = 0; i < 11; i++) {
				jumpscareAnim[i] = loadPng5650(jumpscareAnimPaths[i]);
				if (!jumpscareAnim[i]) {
					LOG("WARNING: failed to load %s\n", jumpscareAnimPaths[i]);
				}
			}

			loaded = true;
		}

		void loadFoxy(){
			static const char* jumpscareAnimPaths[] = {
				"romfs/gfx/jumpscare/foxy/0.png",
				"romfs/gfx/jumpscare/foxy/1.png",
				"romfs/gfx/jumpscare/foxy/2.png",
				"romfs/gfx/jumpscare/foxy/3.png",
				"romfs/gfx/jumpscare/foxy/4.png",
				"romfs/gfx/jumpscare/foxy/5.png",
				"romfs/gfx/jumpscare/foxy/6.png",
				"romfs/gfx/jumpscare/foxy/7.png",
				"romfs/gfx/jumpscare/foxy/8.png",
				"romfs/gfx/jumpscare/foxy/9.png",
				"romfs/gfx/jumpscare/foxy/10.png"
			};
			for (int i = 0; i < 11; i++) {
				jumpscareAnim[i] = loadPng5650(jumpscareAnimPaths[i]);
				if (!jumpscareAnim[i]) {
					LOG("WARNING: failed to load %s\n", jumpscareAnimPaths[i]);
				}
			}

			loaded = true;
		}

		void loadGoldenFreddy(){
			jumpscareAnim[0] = loadPng5650("romfs/gfx/jumpscare/gold.png");
			if (!jumpscareAnim[0]) {
				LOG("WARNING: failed to load %s\n", "romfs/gfx/jumpscare/gold.png");
			}

			loaded = true;
		}

        void loadJumpscare(){
			if (loaded) return;
            if (whichJumpscare == 1){
                loadFreddy();
            }
            else if (whichJumpscare == 2){
                loadBonnie();
            }
            else if (whichJumpscare == 3){
                loadChica();
            }
            else if (whichJumpscare == 4){
                loadFoxy();
            }
			else if (whichJumpscare == 5){
                loadFreddy2();
            }
			else if (whichJumpscare == 6){
                loadGoldenFreddy();
            }
        }
        void unloadJumpscare(){
			if (!loaded) return;
			for (int i = 0; i < 11; i++) {
				freeImage(jumpscareAnim[i]);
				jumpscareAnim[i] = nullptr;
			}
			for (int i = 0; i < 14; i++) {
				freeImage(jumpscareAnim2[i]);
				jumpscareAnim2[i] = nullptr;
			}
			loaded = false;
        }
    }
}

namespace officeImage{
    Image *office1Sprites[5];
    Image *office2Sprites[5];
	Image *fanSprites[3];
	Image *casidy = nullptr;
	Image *plush = nullptr;

    void loadOffice1Sprites(){
		static const char* office1SpritesPaths[] = {
			"romfs/gfx/office/chuncks/nothing/office_1.png",
			"romfs/gfx/office/chuncks/left-empty/office_1.png",
			"romfs/gfx/office/chuncks/right-empty/office_1.png",
			"romfs/gfx/office/chuncks/left-bonnie/office_1.png",
			"romfs/gfx/office/chuncks/right-chika/office_1.png"
		};
		for (int i = 0; i < 5; i++) {
			office1Sprites[i] = loadPng5650(office1SpritesPaths[i]);
			if (!office1Sprites[i]) {
				LOG("WARNING: failed to load %s\n", office1SpritesPaths[i]);
			}
		}
    }
    void unloadOffice1Sprites(){
        for (int i = 0; i < 5; i++) {
            freeImage(office1Sprites[i]);
            office1Sprites[i] = nullptr;
        }
    }

    void loadOffice2Sprites(){
		static const char* uniquePaths[] = {
			"romfs/gfx/office/chuncks/nothing/office_2.png",
			"romfs/gfx/office/chuncks/left-empty/office_2.png",
		};
		office2Sprites[0] = loadPng5650(uniquePaths[0]);
		if (!office2Sprites[0]) LOG("WARNING: failed to load %s\n", uniquePaths[0]);
		office2Sprites[1] = loadPng5650(uniquePaths[1]);
		if (!office2Sprites[1]) LOG("WARNING: failed to load %s\n", uniquePaths[1]);

		office2Sprites[2] = office2Sprites[0];
		office2Sprites[3] = office2Sprites[0];
		office2Sprites[4] = office2Sprites[1];
    }
    void unloadOffice2Sprites(){
        freeImage(office2Sprites[0]); office2Sprites[0] = nullptr;
        freeImage(office2Sprites[1]); office2Sprites[1] = nullptr;
		office2Sprites[2] = office2Sprites[3] = office2Sprites[4] = nullptr;
    }

	void loadFanSprites(){
		static const char* fanSpritesPaths[] = {
			"romfs/gfx/office/chuncks/fan/fan1.png",
			"romfs/gfx/office/chuncks/fan/fan2.png",
			"romfs/gfx/office/chuncks/fan/fan3.png"
		};
		for (int i = 0; i < 3; i++) {
			fanSprites[i] = loadPng5650(fanSpritesPaths[i]);
			if (!fanSprites[i]) LOG("WARNING: failed to load %s\n", fanSpritesPaths[i]);
		}
    }
    void unloadFanSprites(){
        for (int i = 0; i < 3; i++) {
            freeImage(fanSprites[i]);
            fanSprites[i] = nullptr;
        }
    }

	void loadGoldenFreddySprites(){
		if (casidy) return;
		casidy = loadPng4444("romfs/gfx/office/chuncks/goldenFreddy.png");
		if (!casidy) LOG("WARNING: failed to load goldenFreddy.png\n");
    }
    void unloadGoldenFreddySprites(){
        freeImage(casidy);
		casidy = nullptr;
    }
	
	void loadPlushSprites(){
		if (plush) return;
	    plush = loadPng4444("romfs/gfx/office/ui/plush.png");
		if (!plush) LOG("WARNING: failed to load plush.png\n");
	}
	
	void unloadPlushSprites(){
		freeImage(plush);
		plush = nullptr;
	}
}

namespace text{
    namespace global{
        Image *nightNumbersNormal[10];
        Image *nightNumbersPixel[10];
		Image *Night = nullptr;
        Image *symbols = nullptr;
		Image *symbols2[4];

        void loadNightText(){
			if (nightNumbersNormal[0] != nullptr) return;

			int oldSwizzleToVRam = swizzleToVRam;
			swizzleToVRam = 1;

			static const char* nightNumbersNormalPaths[] = {
				"romfs/gfx/global/numbers/normal/0.png",
				"romfs/gfx/global/numbers/normal/1.png",
				"romfs/gfx/global/numbers/normal/2.png",
				"romfs/gfx/global/numbers/normal/3.png",
				"romfs/gfx/global/numbers/normal/4.png",
				"romfs/gfx/global/numbers/normal/5.png",
				"romfs/gfx/global/numbers/normal/6.png",
				"romfs/gfx/global/numbers/normal/7.png",
				"romfs/gfx/global/numbers/normal/8.png",
				"romfs/gfx/global/numbers/normal/9.png"
			};
			for (int i = 0; i < 10; i++) {
				nightNumbersNormal[i] = loadPngT8(nightNumbersNormalPaths[i]);
				if (!nightNumbersNormal[i]) {
					LOG("WARNING: failed to load %s\n", nightNumbersNormalPaths[i]);
				}
			}


			static const char* nightNumbersPixelPaths[] = {
				"romfs/gfx/global/numbers/pixel/0.png",
				"romfs/gfx/global/numbers/pixel/1.png",
				"romfs/gfx/global/numbers/pixel/2.png",
				"romfs/gfx/global/numbers/pixel/3.png",
				"romfs/gfx/global/numbers/pixel/4.png",
				"romfs/gfx/global/numbers/pixel/5.png",
				"romfs/gfx/global/numbers/pixel/6.png",
				"romfs/gfx/global/numbers/pixel/7.png",
				"romfs/gfx/global/numbers/pixel/8.png",
				"romfs/gfx/global/numbers/pixel/9.png"
			};
			for (int i = 0; i < 10; i++) {
				nightNumbersPixel[i] = loadPngT8(nightNumbersPixelPaths[i]);
				if (!nightNumbersPixel[i]) {
					LOG("WARNING: failed to load %s\n", nightNumbersPixelPaths[i]);
				}
			}


			if (Night){
				swizzleToVRam = oldSwizzleToVRam;
				return;
			}
            Night = loadPngT8("romfs/gfx/global/numbers/symbols/night.png");
			if (!Night) LOG("WARNING: failed to load night.png\n");

			if (symbols){
				swizzleToVRam = oldSwizzleToVRam;
				return;
			}
			symbols = loadPngT8("romfs/gfx/global/numbers/symbols/%.png");
			if (!symbols) LOG("WARNING: failed to load symbols/%.png\n");


			static const char* symbols2Paths[] = {
				"romfs/gfx/global/numbers/symbols/st.png",
				"romfs/gfx/global/numbers/symbols/nd.png",
				"romfs/gfx/global/numbers/symbols/rd.png",
				"romfs/gfx/global/numbers/symbols/th.png"
			};
			for (int i = 0; i < 4; i++) {
				symbols2[i] = loadPngT8(symbols2Paths[i]);
				if (!symbols2[i]) {
					LOG("WARNING: failed to load %s\n", symbols2Paths[i]);
				}
			}

			swizzleToVRam = oldSwizzleToVRam;
		}
        void unloadNightText(){
			for (int i = 0; i < 10; i++) {
				freeImage(nightNumbersNormal[i]);
				nightNumbersNormal[i] = nullptr;

				freeImage(nightNumbersPixel[i]);
				nightNumbersPixel[i] = nullptr;
			}

            freeImage(symbols);
			symbols = nullptr;

			freeImage(Night);
			Night = nullptr;

			for (int i = 0; i < 4; i++) {
				freeImage(symbols2[i]);
				symbols2[i] = nullptr;
			}
        }
    }
}