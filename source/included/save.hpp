#include "global.hpp"

namespace save{
    extern int  whichNight;
    extern int  mode1Unlocked;
    extern int  mode2Unlocked;
    extern int  starAmount;
    extern bool loadedData;

    void file();
    void readData();
    void saveData();
    void newGame();
    void clearData();

}