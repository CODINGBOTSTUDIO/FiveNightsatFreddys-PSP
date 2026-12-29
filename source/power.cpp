#include "included/power.hpp"
#include "included/office.hpp"
#include "included/menu.hpp"

namespace power{
    int usage = 0;
    float total = 99.99f;
    int drainTime = 600;

    int lightUsage = 0;
    int doorUsage = 0;
    int camUsage = 0;

    int tenths = 9;
    int ones = 9;

    int foxyKnocks = 0;
    static u64 drainLastTick = 0;

    static void updateDigits(){
        int shown = (int)total;
        if (shown > 99) shown = 99;
        if (shown < 0) shown = 0;
        tenths = shown / 10;
        ones = shown % 10;
    }

    static float nightExtraPerSec(){
        switch (save::whichNight){
            case 2:  return 0.1f / 6.0f;
            case 3:  return 0.1f / 5.0f;
            case 4:  return 0.1f / 4.0f;
            case 5: case 6: case 7: return 0.1f / 3.0f;
            default: return 0.0f;
        }
    }

    void reset(){
        usage = 0;
        total = 99.99f;
        lightUsage = 0;
        doorUsage = 0;
        camUsage = 0;
        foxyKnocks = 0;
        drainLastTick = 0;
        updateDigits();
    }

    namespace render{
        void renderPowerLeft(){
            drawSpriteAlphaScaled(0, 0, 72, 14, sprite::UI::office::usageFrame, 20, 251, 0, 0.5f);
			drawSpriteAlpha(0, 0, 35, 12, sprite::UI::office::powerBar[usage > 3 ? 3 : usage], 60, 249, 0);
			drawSpriteAlphaScaled(0, 0, 137, 14, sprite::UI::office::powerLeft, 20, 238, 0, 0.5f);

			if (tenths > 0)
				drawSpriteAlphaScaled(0, 0, 12, 16, text::global::nightNumbersPixel[tenths], 94, 233, 0, 0.7f);

			drawSpriteAlphaScaled(0, 0, 12, 16, text::global::nightNumbersPixel[ones], 104, 233, 0, 0.7f);
			drawSpriteAlphaScaled(0, 0, 16, 16, text::global::symbols, 112, 236, 0, 0.55f);
		}
	}

    namespace update{
        static bool attackOnPowerOut(){
			if (!animatronic::bonnie::inOffice && !animatronic::chika::inOffice) return false;
			if (!camera::isUsing && !camera::opening) return false;

			camera::isUsing = camera::opening = camera::closing = false;
			animatronic::usingCams = false;
			if (!call::stopped) call::unloadPhoneCalls();
			ambience::office::powerDown();
			sfx::office::playPowerout();

			animatronic::checkDoorAttacksOnCamClose();
			return true;
		}

        void checkDrain(){
            lightUsage = (office::leftOn ? 1 : 0) + (office::rightOn ? 1 : 0);
			doorUsage  = (office::leftClosed ? 1 : 0) + (office::rightClosed ? 1 : 0);
			camUsage   = camera::isUsing ? 1 : 0;

			usage = lightUsage + doorUsage + camUsage;

			if (menu::cheats::cheat1){
				total = 99.99f;
				updateDigits();
			}

			if (total <= 0.0f && !office::blackout::active){
				if (!attackOnPowerOut()) initPowerOut();
				total = 0;
			}
		}

        void drainConstant(){
            u64 now;
            now = g_frameTick;
            if (drainLastTick == 0){ drainLastTick = now; return; }

            float dt = (float)(now - drainLastTick) / 1000000.0f;
            drainLastTick = now;
            if (menu::cheats::cheat1) return;
            if (dt > 0.1f) dt = 0.1f;

            float perSec = 0.1f * (usage + 1) + nightExtraPerSec();
            total -= perSec * dt;
            if (total < 0.0f) total = 0.0f;
            updateDigits();
        }


		void foxyKnock(){
			total -= (10.0f + 50.0f * foxyKnocks) / 10.0f;
			++foxyKnocks;
			if (total < 0.0f) total = 0.0f;
			updateDigits();
		}

        void setDrainTime(){
            drainLastTick = 0;
        }

        void initPowerOut(){
			animatronic::waitForReload();

            sprite::UI::office::unloadCamFlip();
			sprite::UI::office::unloadCams();

			ambience::office::powerDown();

			office::blackout::start();
			sfx::office::unloadPoweroutSfx();
		}
    }
}