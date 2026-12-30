#include "global.hpp"
#include "save.hpp"
#include "state.hpp"

#include <stdio.h>

namespace image{
	namespace warning{
        extern Image *warning;

        void loadWarning();
        void unloadWarning();
    }

    namespace menu{
        extern Image *menuBackground[4];
		extern Image *static2Frames[8];
		extern Image *rareScreen[2];
        extern Image *selectionText[5];
		extern Image *selectionText2[3];
		extern Image *optionsButton;
		extern Image *optionText[2];
        extern Image *selectionCursor;
		extern Image *selectionCursor2;
		extern Image *cheatOn;
		extern Image *cheatOff;
		extern Image *plushIcons;
		extern Image *plushCursor;
		extern Image *plushSelected;

        extern Image *logo;
        extern Image *copyright;
        extern Image *tip;
        extern Image *warning;
        extern Image *warnYes;
        extern Image *warnNo;

        void loadMenuBackground();
        void unloadMenuBackground();

		void loadStatic2();
        void unloadStatic2();

		void loadRareScreen();
        void unloadRareScreen();

        void loadLogo();
        void unloadLogo();

        void loadCopyright();
        void unloadCopyright();

        void loadTextAndCursor();
        void unloadTextAndCursor();
    }

    namespace global{
        namespace n_static{
            extern Image *staticFrames[8];

            void loadStatic();
            void unloadStatic();
        }
		namespace n_static2{
            extern Image *static2Frames[11];

            void loadStatic2();
            void unloadStatic2();
        }
    }

    namespace n_newspaper{
        extern Image *newspaper;

        void loadNewsPaper();
        void unloadNewsPaper();
    }

	namespace n_sixam{
        extern Image *layout;

        void loadLayout();
        void unloadLayout();
    }

    namespace n_ending{
        extern Image *ending;
		extern Image *gameOver;
		extern Image *goldFreddy;

        void loadEnding();
        void unloadEnding();

		void loadGameOver();
        void unloadGameOver();

		void loadGoldenFreddy();
        void unloadGoldenFreddy();
    }

    namespace n_noPower{
        extern Image *noPower[2];
		extern Image *noPowerRight[2];

        void loadNoPower();
        void unloadNoPower();
    }
}

namespace sprite{
    namespace menu{
        extern Image *star;

        void loadStar();
        void unloadStar();
    }

    namespace nightinfo{
        extern Image *info;
		extern Image *clock;

        void loadNightInfoSprite();
        void unloadNightInfoSprite();
    }

    namespace office{
        extern Image *buttonsLeft[4];
        extern Image *buttonsRight[4];

        void loadButtons();
        void unloadButtons();

        extern Image *doorLeft[14];
        extern Image *doorRight[14];

        void loadDoors();
        void unloadDoors();

		extern Image *hallucinations[4];

		void loadHallucinations();
        void unloadHallucinations();
    }

    namespace UI{
        namespace office{
            extern Image *powerBar[4];
            extern Image *usageFrame;
            extern Image *powerLeft;

            void loadPowerInfo();
            void unloadPowerInfo();

            extern Image *AM;
            extern Image *Night;

            void loadTimeInfo();
            void unloadTimeInfo();

			extern Image *muteCall;

            void loadMuteCall();
            void unloadMuteCall();

            extern Image *camFlip[11];

            void loadCamFlip();
            void unloadCamFlip();

            extern Image *foxyRun[14];
            extern Image *foxyRunRight[14];
            extern int foxyRunFrame;
            extern bool foxyRunWanted;
            extern bool foxyRunLoaded;
            void loadFoxyRun();
            void unloadFoxyRun();

            extern Image *cams[11];
			extern Image *camsRight[11];
			extern Image *cam2aFlicker;
            extern int whichCamera;
            extern Image *camNames[11];
            extern Image *camButtons[11];
            extern Image *camButtonsSelected[11];
            extern Image *camBorder;
            extern Image *recording;
            extern Image *camMap;
            extern Image *camMap2;
            extern Image *monitorButton;
            extern Image *mapIcons;
            extern Image *pause;
            extern Image *pauseContinue;
            extern Image *pauseMenu;
            extern Image *plush;

            extern float freddyPosition;
            extern float bonniePosition;
            extern float chicaPosition;
            extern float foxyPosition;
            extern bool bonnieCam1bClose;
            extern bool chicaD1;
			extern int goldenFreddyState;
			extern int camScareRoll;
			Image* camTwitchImage(int camera);

            extern bool loaded;


            void loadCams(int viewCam);
            void unloadCams();
			bool preloadCamsStep(int maxImages);
			bool camsPreloaded();
			void flushRetiredImages();
			void setCamCacheMode(bool baseOnly);
			void rerollPic();
			int getPicRoll();


            void loadCamUi();
            void unloadCamUi();
        }

        namespace customnight{
            extern Image *icons[4];
            extern Image *reticle;
            extern Image *instructions[2];
            extern Image *title;
            extern Image *arrows[2];
            extern Image *levelDesc;
            extern Image *difficulty;
            extern Image *names[4];
            extern Image *create;
            extern Image *exit;
            extern Image *goldFreddy;

            void loadIcons();
            void unloadIcons();

            void loadReticle();
            void unloadReticle();

            void loadInstructions();
            void unloadInstructions();

            void loadTitle();
            void unloadTitle();

            void loadArrows();
            void unloadArrows();

            void loadText();
            void unloadText();

            void loadNames();
            void unloadNames();

            void loadActions();
            void unloadActions();

            void loadGoldenFreddy();
            void unloadGoldenFreddy();
        }
    }

    namespace n_jumpscare{
        extern Image *jumpscareAnim[11];
		extern Image *jumpscareAnim2[14];
        extern float whichJumpscare;

        extern bool loaded;

        void loadJumpscare();
        void unloadJumpscare();
    }
}

namespace officeImage{
    extern Image *office1Sprites[5];
    extern Image *office2Sprites[5];
	extern Image *fanSprites[3];
	extern Image *casidy;
	extern Image *halloween;
	extern Image *plush;

    void loadOffice1Sprites();
    void unloadOffice1Sprites();
	void loadFanSprites();
	void loadGoldenFreddySprites();
	void loadPlushSprites();
	void loadHalloweenSprites();

    void loadOffice2Sprites();
    void unloadOffice2Sprites();
	void unloadFanSprites();
	void unloadGoldenFreddySprites();
	void unloadPlushSprites();
	void unloadHalloweenSprites();
}

namespace text{
    namespace global{
        extern Image *nightNumbersNormal[10];
        extern Image *nightNumbersPixel[10];
		extern Image *Night;
        extern Image *symbols;
		extern Image *symbols2[4];

        void loadNightText();
        void unloadNightText();
    }
}