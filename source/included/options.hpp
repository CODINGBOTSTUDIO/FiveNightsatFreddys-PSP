#pragma once

namespace options {
	constexpr int COUNT = 2;

	extern int selected;

	void load();
	bool isOn(int i);
	void toggle(int i);
}
