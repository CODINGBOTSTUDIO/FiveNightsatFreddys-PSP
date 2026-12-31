#pragma once

namespace options {
	constexpr int COUNT = 3;
	constexpr int CONSOLE_CONTROLS = 2;

	extern int selected;

	void load();
	bool isOn(int i);
	void toggle(int i);
}