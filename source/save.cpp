#include "included/save.hpp"
#include "included/animatronic.hpp"
#include <cstdio>
#include <cstring>
#include <pspiofilemgr.h>

namespace save {

    int  whichNight     = 1;
    int  mode1Unlocked  = 0;
    int  mode2Unlocked  = 0;
    int  starAmount     = 0;
    bool loadedData     = false;

    namespace {
        constexpr const char* SAVE_DIR  = "saves";
        constexpr const char* SAVE_PATH = "saves/freddy.txt";
        constexpr const char* SAVE_TMP  = "saves/freddy.tmp";

        struct SaveData {
            int night;
            int mode1;
            int mode2;
            int stars;
        };

        SaveData cur = { 1, 0, 0, 0 };

        int clampi(int v, int lo, int hi) {
            return v < lo ? lo : (v > hi ? hi : v);
        }

        void sanitize(SaveData& d) {
            d.night = clampi(d.night, 1, 5);
            d.mode1 = d.mode1 ? 1 : 0;
            d.mode2 = d.mode2 ? 1 : 0;
            d.stars = clampi(d.stars, 0, 3);
        }

        void setDefaults() {
            cur = { 1, 0, 0, 0 };
        }

        bool writeFile() {
            sanitize(cur);
            sceIoMkdir(SAVE_DIR, 0777);

            FILE* f = fopen(SAVE_TMP, "wb");
            if (!f) return false;

            bool ok = fprintf(f,
                "[freddy]\n"
                "night=%d\n"
                "mode1=%d\n"
                "mode2=%d\n"
                "stars=%d\n",
                cur.night, cur.mode1, cur.mode2, cur.stars) > 0;
            ok = (fclose(f) == 0) && ok;
            if (!ok) return false;

            sceIoRemove(SAVE_PATH);
            return sceIoRename(SAVE_TMP, SAVE_PATH) >= 0;
        }

        bool readFile(const char* path, int minFields) {
            FILE* f = fopen(path, "rb");
            if (!f) return false;

            SaveData d = { 1, 0, 0, 0 };
            int found = 0;
            char line[64];

            while (fgets(line, sizeof(line), f)) {
                if (line[0] == '#' || line[0] == ';') continue;

                char key[16];
                int  val;
                if (sscanf(line, " %15[a-zA-Z0-9_] = %d", key, &val) != 2) continue;

                if      (!strcmp(key, "night")) { d.night = val; ++found; }
                else if (!strcmp(key, "mode1")) { d.mode1 = val; ++found; }
                else if (!strcmp(key, "mode2")) { d.mode2 = val; ++found; }
                else if (!strcmp(key, "stars")) { d.stars = val; ++found; }
            }
            fclose(f);

            if (found < minFields) return false;
            sanitize(d);
            cur = d;
            return true;
        }

        bool recoverFromTmp() {
            if (!readFile(SAVE_TMP, 4)) return false;
            sceIoRemove(SAVE_PATH);
            if (sceIoRename(SAVE_TMP, SAVE_PATH) < 0)
                printf("UWAGA: nie mozna przywrocic %s\n", SAVE_PATH);
            return true;
        }
    }

    void file() {
        if (!readFile(SAVE_PATH, 1) && !recoverFromTmp()) {
            setDefaults();
            if (!writeFile()) {
                printf("UWAGA: nie mozna zapisac %s\n", SAVE_PATH);
            }
        }
        if (whichNight != 7) {
            readData();
        }
    }

    void readData() {
        whichNight    = cur.night;
        mode1Unlocked = cur.mode1;
        mode2Unlocked = cur.mode2;
        starAmount    = cur.stars;
        loadedData    = true;
    }

    void saveData() {
        auto up = [](int& v, int nv) { if (nv > v) v = nv; };

        if (whichNight >= 1 && whichNight <= 4) {
            up(cur.night, whichNight + 1);
        } else if (whichNight == 5) {
            cur.mode1 = 1;
            up(cur.stars, 1);
        } else if (whichNight == 6) {
            cur.mode2 = 1;
            up(cur.stars, 2);
        } else if (whichNight == 7) {
            if (!animatronic::isMaxCustomNight()) return;
            up(cur.stars, 3);
        } else {
            return;
        }
        writeFile();
    }

    void newGame() {
        cur.night = 1;
        writeFile();
        readData();
    }

    void clearData() {
        setDefaults();
        writeFile();
    }
}