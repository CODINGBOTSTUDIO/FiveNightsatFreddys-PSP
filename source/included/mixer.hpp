#pragma once

struct Snd;

bool mixerInitAuto();
bool mixerIsLowMem();

bool mixerInit(const char* archive = "romfs/audio.bin");
void mixerShutdown();

Snd* sndLoad(const char* name, bool stream, bool loop);
void sndFree(Snd* s);
void sndPlay(Snd* s, int ch);
void sndStopAll();
void sndStop(Snd* s);
void sndPause(Snd* s, int paused);
void sndSetMuted(int muted);
void sndSetEnabled(bool enabled);
void sndSetLoop(Snd* s, int loop);
void sndSetVolume(Snd* s, int percent);
bool sndPlaying(Snd* s);