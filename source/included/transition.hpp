#pragma once

namespace transition {
	void begin(int frames);
	bool active();
	void render();
	void darken(int alpha);
}