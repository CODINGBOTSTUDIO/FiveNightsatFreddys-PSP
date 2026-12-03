#pragma once
#include "global.hpp"

namespace state{
    enum class Id : unsigned char {
        None, Warning, Menu, Newspaper, Nightinfo, Nightload, Office,
        CustomNight, SixAm, PowerOut, Dead, Ending, Jumpscare, Rare
    };

    extern Id current;

    struct Flag {
        Id id;
        constexpr explicit Flag(Id i) : id(i) {}

        operator bool() const { return current == id; }

        Flag& operator=(bool on){
            if (on)                current = id;
            else if (current == id) current = Id::None;
            return *this;
        }
    };

    extern Flag isWarning, isMenu, isNewspaper, isNightinfo, isNightload, isOffice,
                isCustomNight, isSixAm, isPowerOut, isDead, isEnding, isJumpscare, isRare;
}