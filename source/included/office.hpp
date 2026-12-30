#pragma once

#include "global.hpp"
#include "audio.hpp"
#include "image2.hpp"
#include "animatronic.hpp"

namespace office{
    extern int wichOfficeFrame;
    extern std::string state;

    enum class Direction  : uint8_t { None, Left, Right };
    enum class ButtonState : uint8_t { Up, Down, Held };

    extern Direction   dir;
    extern ButtonState buttonState;
    extern ButtonState doorButtonState;
    extern ButtonState lightButtonState;

    extern int clickCooldown;

    extern float usageCountdown;
    extern bool leftEdge;
    extern bool rightEdge;

    extern bool leftOn;
    extern bool rightOn;
    extern bool leftClosed;
    extern bool rightClosed;

    extern bool closingLeft;
    extern bool openingLeft;
    extern bool closingRight;
    extern bool openingRight;

    namespace plush{
        extern float posX[4];
        extern float posY[4];
    }

    void loadOfficeResources();
    void unloadOfficeResources();

    void reset();

    namespace render{
        void renderOffice();
        void renderButtons();
        void renderDoors();
		void renderFan();
		void animateFan();
		void renderPumpkin();
		void renderHalloweenLights();
		void renderGoldenFreddy();
		void renderPlush();
    }

    namespace buttons{
        void setButtonFrame();
    }

    namespace main{
        void setX();
        void moveOffice();
    }

    namespace lights{
        void lights();
        void updateAttackers();
        void resetAttackers();
        void click();
    }

    namespace doors{
        void doors();
        void closeLeft();
        void openLeft();
        void closeRight();
        void openRight();
    }

	namespace blackout {
		extern bool active;
		void start();
		void update();
		void render();
		void reset();
		void cancel();
		bool allowsFreddyMovement();
	}

	namespace easterEgg {
        extern bool inHonkZone;
        void update();
        void reset();
    }

	namespace hallucination {
        extern bool active;
        void update();
        void render();
        void reset();
    }

}