#include "global.hpp"
#include "image2.hpp"
#include "audio.hpp"
#include "office.hpp"
#include <psprtc.h>
#include <math.h>

namespace camera{
    extern int whichCamera;
    extern bool isUsing;

    extern bool opening;
    extern bool closing;

    extern office::ButtonState buttonState;

    void reset();

	namespace pan{
        void update();
        void draw();
    }

	namespace flicker2a {
		extern bool off;
		void reset();
		void update();
	}

    namespace render{
        void renderCamFlip();
        void renderCamera();
        void renderUi();
    }

	namespace recording {
        extern bool visible;
        void update();
		void resetBlink();
    }
	namespace buttonBlink{
        extern bool showSelected;
        void update();
        void reset();
    }
	namespace iconBlink{
        extern bool showSelected;
        void update();
        void reset();
    }

    namespace n_static{
        void renderStatic();
        void animateStatic();
    }

	namespace n_static2{
        void trigger();
        void render();
        void animate();
    }

    namespace interference {
        void reset();
        void update();
        bool feedHidden();
        void renderFeed();
        bool bonnieOnCamera();
        bool chicaOnCamera();
    }

    namespace animation{
        void camera();
        void openCams();
        void closeCams();
		void forceClose();
    }

    namespace system{
        void left();
        void right();
        void up();
        void down();

        void setReticle();
    }
}