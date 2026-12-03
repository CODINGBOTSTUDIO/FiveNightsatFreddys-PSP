#include "global.hpp"
#include "audio.hpp"
#include "image2.hpp"
#include "state.hpp"

#include "dead.hpp"

namespace jumpscare{
    void reset();

    namespace render{
        void renderJumpscare();
    }
    namespace animate{
        void animateJumpscare();
        void initDeathScreen();
    }
}