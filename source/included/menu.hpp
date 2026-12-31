#ifndef MENU_HPP
#define MENU_HPP

#include "global.hpp"
#include "image2.hpp"
#include "save.hpp"
#include "state.hpp"
#include "audio.hpp"
#include <psprtc.h>

namespace menu{
	void loadMenuResources(bool loadNightText = false);

    namespace render{
        void renderBackground();
        void animateBackground();
		void animateBackgroundAlpha();
        void renderCopyright();
        void renderLogo();
        void renderStars();
        void renderTip();
    }

    namespace n_static{
        void renderStatic();
        void animateStatic();
    }

	namespace n_static2{
        void reset();
        void animate();
		void render();
    }

    namespace menuCursor{
        extern int cursorPos;

        void renderCursor();
        void moveCursor();
        void select();

        void startNewGame();
        void initNewspaper();
        void initNightinfo();
        void initCustomNight();
        void initUnlocks();
        void initOptions();

        extern bool unlocksMode;
        extern bool onUnlocks;
        extern bool optionsMode;
        extern bool onOptions;
        extern bool warningMode;
        extern int warnSel;
        extern int newGameFrames;
    }

    namespace cheats{
        extern bool cheat1, cheat2, cheat3;
        extern int selected;

        bool isOn(int i);
        void toggle(int i);
    }

    namespace plush{
        extern int selected;
        extern bool chosen[4];
    }

    namespace rare{
        void toMenu(bool loadNightText);
        void update();
        void render();
    }
}

#endif