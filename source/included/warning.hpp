#include "global.hpp"
#include "image2.hpp"
#include "state.hpp"

namespace warning{
    extern float countdown;
    extern bool deactivated;

    void reset();

    namespace render{
        void renderWarning();
    }
    namespace next{
        void initMenu(bool skipDown);
    }
}