#include "global.hpp"
#include "image2.hpp"
#include "audio.hpp"
#include "state.hpp"

namespace nightload{
    extern bool loaded;
	extern bool firstFrameShown;

    void reset();

    namespace render{ void renderClock(); }
    namespace next{
        void loadOffice();
        void initOffice();
    }
}