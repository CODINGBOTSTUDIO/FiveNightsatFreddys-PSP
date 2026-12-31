#include "global.hpp"
#include "image2.hpp"
#include "audio.hpp"
#include "state.hpp"

namespace newspaper{
    void reset();
    void captureMenu(void* screen);

    namespace render{
        void renderNewspaper();
    }
    namespace next{
        void initNightinfo(bool skipDown);
    }
}