#include "included/options.hpp"
#include "included/perspective.hpp"
#include "included/mixer.hpp"

#include <cstdio>
#include <cstring>
#include <pspiofilemgr.h>

namespace options {
	int selected = 0;

	namespace {
		constexpr const char* DIR  = "saves";
		constexpr const char* PATH = "saves/options.txt";
		constexpr const char* TMP  = "saves/options.tmp";

		const char* const KEYS[COUNT] = {"perspective", "audio", "console_controls"};
		constexpr bool DEFAULTS[COUNT] = {true, true, false};
		bool values[COUNT] = {true, true, false};

		void apply() {
			perspective::enabled = values[0];
			sndSetEnabled(values[1]);
		}

		bool readFile(const char* path, int minFields) {
			FILE* f = fopen(path, "rb");
			if (!f) return false;

			bool read[COUNT];
			memcpy(read, DEFAULTS, sizeof(read));
			int found = 0;
			char line[64];

			while (fgets(line, sizeof(line), f)) {
				char key[24];
				int val;
				if (sscanf(line, " %23[a-zA-Z0-9_] = %d", key, &val) != 2) continue;

				for (int i = 0; i < COUNT; ++i) {
					if (!strcmp(key, KEYS[i])) { read[i] = val != 0; ++found; }
				}
			}
			fclose(f);

			if (found < minFields) return false;
			memcpy(values, read, sizeof(values));
			return true;
		}

		bool writeFile() {
			sceIoMkdir(DIR, 0777);

			FILE* f = fopen(TMP, "wb");
			if (!f) return false;

			bool ok = fprintf(f, "[options]\n") > 0;
			for (int i = 0; i < COUNT; ++i)
				ok = fprintf(f, "%s=%d\n", KEYS[i], values[i] ? 1 : 0) > 0 && ok;
			ok = (fclose(f) == 0) && ok;
			if (!ok) return false;

			sceIoRemove(PATH);
			return sceIoRename(TMP, PATH) >= 0;
		}

		void save() {
			if (!writeFile()) printf("UWAGA: nie mozna zapisac %s\n", PATH);
		}
	}

	void load() {
		memcpy(values, DEFAULTS, sizeof(values));

		if (!readFile(PATH, 1)) {
			readFile(TMP, COUNT);
			save();
		}
		apply();
	}

	bool isOn(int i) {
		return values[i];
	}

	void toggle(int i) {
		values[i] = !values[i];
		apply();
		save();
	}
}