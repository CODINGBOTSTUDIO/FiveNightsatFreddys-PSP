#include "global.hpp"
#include "image2.hpp"
#include "audio.hpp"
#include "save.hpp"
#include "menu.hpp"
#include "state.hpp"

namespace dead{
	extern float gameOverWaitFrames;
    extern bool showingGameOver;

    void reset();

	void setStaticFrames(float frames);

    namespace n_static{
        void renderStatic();
        void animateStatic();
    }

	namespace n_gameOver{
        void render();
    }

	namespace n_goldenEgg {
        extern bool triggered;
        extern float crashDelay;
        void render();
        void update();
    }

    namespace wait{
        void waitForFrames();
		void triggerGoldenEgg();
        void initMenu();
    }
}