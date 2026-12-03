#include "global.hpp"
#include "audio.hpp"
#include "image2.hpp"
#include "save.hpp"
#include "state.hpp"
#include "office.hpp"
#include "power.hpp"
#include "animatronic.hpp"

namespace nightinfo{
    void reset();

	namespace n_static2{
        void begin();
        void render();
        void animate();
    }

    namespace render{
        void renderNightinfo();
    }
    namespace next{
		void loadNightload();
        void initNightload();
    }
}