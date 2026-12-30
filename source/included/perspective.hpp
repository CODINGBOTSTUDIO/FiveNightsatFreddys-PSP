#pragma once

namespace perspective {
	extern bool enabled;

	void load();
	void unload();

	void begin();
	void end(void* screen);
	void rebind();
}