#include "included/state.hpp"

namespace state{
    Id current = Id::Warning;

    Flag isWarning(Id::Warning);
    Flag isMenu(Id::Menu);
    Flag isNewspaper(Id::Newspaper);
    Flag isNightinfo(Id::Nightinfo);
    Flag isNightload(Id::Nightload);
    Flag isOffice(Id::Office);
    Flag isCustomNight(Id::CustomNight);
    Flag isSixAm(Id::SixAm);
    Flag isPowerOut(Id::PowerOut);
    Flag isDead(Id::Dead);
    Flag isEnding(Id::Ending);
    Flag isJumpscare(Id::Jumpscare);
    Flag isRare(Id::Rare);
}