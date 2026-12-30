#include "included/mixer.hpp"
#include <pspkernel.h>
#include <pspaudio.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

#define OUT_RATE			  44100
#define BLOCK				  512
#define MAX_ACTIVE			  32
#define MAX_ENTRIES           4096
#define STREAM_FRAMES_LOWMEM  8192
#define STREAM_FRAMES_HIMEM   16384
#define STREAM_CHUNK          2048
#define STREAM_MIN_FILL       2048
#define NAME_LEN			  48

namespace {
	struct DiskHeader { char magic[4]; uint32_t count, dataStart, reserved; };
	struct Entry { char name[NAME_LEN]; uint32_t offset, frames, rate, channels; };
	static_assert(sizeof(DiskHeader) == 16 && sizeof(Entry) == 64, "layout");

	Entry*   g_entries = nullptr;
	uint32_t g_count   = 0;
	char     g_path[128];
	FILE*    g_audioFile = nullptr;
	long     g_fileSize  = 0;
	SceUID   g_fileSema  = -1;

	#define AUDIO_8BIT_FLAG 0x80000000u

	inline uint32_t entryChannels(const Entry* e) {
		return e->channels & 0xFFu;
	}

	inline bool entry8Bit(const Entry* e) {
		return (e->channels & AUDIO_8BIT_FLAG) != 0;
	}

	inline uint32_t bytesPerSample(const Entry* e) {
		return entry8Bit(e) ? 1u : 2u;
	}

	inline uint32_t frameBytes(const Entry* e) {
		return entryChannels(e) * bytesPerSample(e);
	}
}

struct Snd {
const Entry* e;
    uint8_t*     ram;
    uint8_t*     buf;
    uint32_t     streamFrames;
    uint32_t     rbHead;
    uint32_t     rbCount;
    uint32_t     srcPos;
    uint32_t     gen;
    uint32_t     frame, frac, step;
    int          vol;
    int          ch;
    bool         loop, paused, active;
	bool         stream;
    bool         eof;
    bool         fromStart;
};

namespace {
	Snd*          g_act[MAX_ACTIVE];
	SceUID        g_sema = -1;
	SceUID        g_thid = -1;
	SceUID        g_loadThid = -1;
	Snd* volatile g_loading  = nullptr;
	int           g_hw   = -1;
	volatile int  g_quit = 0;
	volatile int  g_muted = 0;
	volatile bool g_enabled = true;

	inline void lock()   { if (g_sema >= 0) sceKernelWaitSema(g_sema, 1, 0); }
	inline void unlock() { if (g_sema >= 0) sceKernelSignalSema(g_sema, 1); }

	inline void flock()   { if (g_fileSema >= 0) sceKernelWaitSema(g_fileSema, 1, 0); }
	inline void funlock() { if (g_fileSema >= 0) sceKernelSignalSema(g_fileSema, 1); }

	static bool readArchive(void* dst, size_t size, long offset)
	{
		if (!g_audioFile || size == 0) return false;

		uint8_t* p = (uint8_t*)dst;

		while (size) {
			size_t chunk = size > 32768 ? 32768 : size;
			flock();
			bool ok = fseek(g_audioFile, offset, SEEK_SET) == 0 && fread(p, 1, chunk, g_audioFile) == chunk;
			funlock();
			if (!ok) return false;
			p += chunk;
			offset += (long)chunk;
			size -= chunk;
		}
		return true;
	}

	typedef int16_t __attribute__((may_alias)) AliasedI16;

	inline int readSample(const Snd* s, uint32_t frame, uint32_t channel) {
		const Entry* e = s->e;
		uint32_t channels = entryChannels(e);

		if (channel >= channels)
			return 0;

		uint32_t index = frame * channels + channel;

		if (entry8Bit(e)) {
			return ((int)s->buf[index] - 128) << 8;
		}

		return *(const AliasedI16*)(s->buf + index * 2);
	}

	const Entry* findEntry(const char* name) {
		for (uint32_t i = 0; i < g_count; ++i)
			if (strcmp(g_entries[i].name, name) == 0) return &g_entries[i];
		return nullptr;
	}

	void deactivate(Snd* s) {
		for (int i = 0; i < MAX_ACTIVE; ++i)
			if (g_act[i] == s) g_act[i] = nullptr;
		s->active = false;
		s->paused = false;
		s->frame = s->frac = 0;
	}

	void ringReset(Snd* s) {
		s->gen++;
		s->rbHead = 0;
		s->rbCount = 0;
		s->srcPos = 0;
		s->eof = false;
		s->fromStart = true;
	}

	bool primeStream(Snd* s) {
		const Entry* e = s->e;
		const uint32_t fb = frameBytes(e);
		uint32_t n = e->frames < s->streamFrames ? e->frames : s->streamFrames;

		if (!readArchive(s->buf, (size_t)n * fb, (long)e->offset)) return false;

		s->rbHead = 0;
		s->rbCount = n;
		s->srcPos = n;
		s->eof = (!s->loop && n >= e->frames);
		s->fromStart = true;
		return true;
	}
	
	int loaderThread(SceSize, void*) {
		while (!g_quit) {
			Snd* s = nullptr;
			uint32_t gen = 0, pos = 0, tail = 0, n = 0;

			lock();
			uint32_t bestCount = 0xFFFFFFFFu;
			for (int i = 0; i < MAX_ACTIVE; ++i) {
				Snd* c = g_act[i];
				if (!c || !c->stream || c->eof) continue;

				if (c->srcPos >= c->e->frames) {
					if (c->loop) c->srcPos = 0;
					else { c->eof = true; continue; }
				}
				if (c->streamFrames - c->rbCount < STREAM_MIN_FILL) continue;

				if (c->rbCount < bestCount) { bestCount = c->rbCount; s = c; }
			}
			if (s) {
				const uint32_t cap = s->streamFrames;
				gen  = s->gen;
				pos  = s->srcPos;
				tail = s->rbHead + s->rbCount;
				if (tail >= cap) tail -= cap;

				n = cap - s->rbCount;
				if (n > cap - tail) n = cap - tail;
				if (n > STREAM_CHUNK) n = STREAM_CHUNK;
				if (n > s->e->frames - pos) n = s->e->frames - pos;
				g_loading = s;
			}
			unlock();

			if (!s) { sceKernelDelayThread(3000); continue; }

			const Entry* e = s->e;
			const uint32_t fb = frameBytes(e);

			bool ok = readArchive(s->buf + (size_t)tail * fb, (size_t)n * fb, (long)(e->offset + pos * fb));

			lock();
			if (s->gen == gen) {
				if (ok) {
					s->rbCount += n;
					s->srcPos = pos + n;
					if (s->srcPos >= e->frames && !s->loop) s->eof = true;
				} else {
					s->eof = true;
				}
			}
			g_loading = nullptr;
			unlock();
		}
		return 0;
	}
	
	void mixStream(Snd* s, int* mix, int n) {
		const Entry* e = s->e;
		const bool st = (entryChannels(e) == 2);
		const uint32_t step = s->step;
		const uint32_t cap = s->streamFrames;
		const int vol = s->vol;
		uint32_t head = s->rbHead, count = s->rbCount, frac = s->frac;

		if (count) s->fromStart = false;

		for (int i = 0; i < n; ++i) {
			if (count == 0) break;

			uint32_t next = head + 1;
			if (next >= cap) next -= cap;
			const bool haveNext = count > 1;

			int l, r;
			if (st) {
				int l0 = readSample(s, head, 0);
				int r0 = readSample(s, head, 1);
				int l1 = haveNext ? readSample(s, next, 0) : l0;
				int r1 = haveNext ? readSample(s, next, 1) : r0;
				l = l0 + (int)(((int64_t)(l1 - l0) * frac) >> 16);
				r = r0 + (int)(((int64_t)(r1 - r0) * frac) >> 16);
			} else {
				int s0 = readSample(s, head, 0);
				int s1 = haveNext ? readSample(s, next, 0) : s0;
				l = r = s0 + (int)(((int64_t)(s1 - s0) * frac) >> 16);
			}
			mix[i * 2]     += (l * vol) >> 8;
			mix[i * 2 + 1] += (r * vol) >> 8;

			frac += step;
			uint32_t adv = frac >> 16;
			frac &= 0xFFFF;
			if (adv > count) adv = count;
			head += adv;
			if (head >= cap) head -= cap;
			count -= adv;
		}
		s->rbHead = head;
		s->rbCount = count;
		s->frac = frac;

		if (count == 0 && s->eof) deactivate(s);
	}

	void mixVoice(Snd* s, int* mix, int n) {
		if (s->stream) { mixStream(s, mix, n); return; }

		const Entry* e = s->e;
		const uint32_t frames = e->frames;
		const bool st = (entryChannels(e) == 2);
		const uint32_t step = s->step;
		const int vol = s->vol;
		uint32_t frame = s->frame, frac = s->frac;

		for (int i = 0; i < n; ++i) {
			while (frame >= frames) {
				if (!s->loop || frames == 0) { deactivate(s); return; }
				frame -= frames;
			}

			uint32_t next = frame + 1;
			if (next >= frames) next = s->loop ? 0 : frame;

			int l, r;
			if (st) {
				int l0 = readSample(s, frame, 0);
				int r0 = readSample(s, frame, 1);
				int l1 = readSample(s, next, 0);
				int r1 = readSample(s, next, 1);
				l = l0 + (int)(((int64_t)(l1 - l0) * frac) >> 16);
				r = r0 + (int)(((int64_t)(r1 - r0) * frac) >> 16);
			} else {
				int s0 = readSample(s, frame, 0);
				int s1 = readSample(s, next, 0);
				l = r = s0 + (int)(((int64_t)(s1 - s0) * frac) >> 16);
			}
			mix[i * 2]     += (l * vol) >> 8;
			mix[i * 2 + 1] += (r * vol) >> 8;

			frac += step;
			frame += frac >> 16;
			frac &= 0xFFFF;
		}
		s->frame = frame;
		s->frac = frac;
	}

	int mixerThread(SceSize, void*) {
		static int16_t __attribute__((aligned(64))) out[2][BLOCK * 2];
		static int mix[BLOCK * 2];
		int b = 0;

		while (!g_quit) {
			memset(mix, 0, sizeof(mix));

			lock();
			if (!g_muted) {
				for (int i = 0; i < MAX_ACTIVE; ++i) {
					Snd* s = g_act[i];
					if (s && !s->paused) mixVoice(s, mix, BLOCK);
				}
			}
			unlock();

			if (!g_enabled) memset(mix, 0, sizeof(mix));

			for (int i = 0; i < BLOCK * 2; ++i) {
				int v = mix[i];
				if (v > 32767) v = 32767;
				if (v < -32768) v = -32768;
				out[b][i] = (int16_t)v;
			}
			int r = sceAudioOutputPannedBlocking(g_hw, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, out[b]);
			if (r < 0) sceKernelDelayThread(10000);
			b ^= 1;
		}
		return 0;
	}
}

static void killThread(SceUID& id) {
    if (id < 0) return;
    SceUInt timeout = 1000 * 1000;
    if (sceKernelWaitThreadEnd(id, &timeout) < 0) sceKernelTerminateDeleteThread(id);
    else sceKernelDeleteThread(id);
    id = -1;
}

static void mixerAbort() {
    g_quit = 1;
    killThread(g_loadThid);
    killThread(g_thid);
    g_loading = nullptr;
    if (g_hw >= 0)       { sceAudioChRelease(g_hw); g_hw = -1; }
    if (g_sema >= 0)     { sceKernelDeleteSema(g_sema); g_sema = -1; }
    if (g_fileSema >= 0) { sceKernelDeleteSema(g_fileSema); g_fileSema = -1; }
    if (g_audioFile)     { fclose(g_audioFile); g_audioFile = nullptr; }
    free(g_entries); g_entries = nullptr; g_count = 0; g_fileSize = 0;
}

bool mixerInit(const char* archive) {
    if (g_hw >= 0) return true;
    snprintf(g_path, sizeof(g_path), "%s", archive);

    FILE* f = fopen(g_path, "rb");
    if (!f) return false;

    long fileSize = -1;
    if (fseek(f, 0, SEEK_END) == 0) {
        fileSize = ftell(f);
        if (fseek(f, 0, SEEK_SET) != 0) fileSize = -1;
    }
    if (fileSize < (long)sizeof(DiskHeader)) { fclose(f); return false; }

    DiskHeader h;
    if (fread(&h, sizeof(h), 1, f) != 1 || memcmp(h.magic, "FPK2", 4) != 0 ||
        h.count == 0 || h.count > MAX_ENTRIES) {
        fclose(f);
        return false;
    }

    if ((uint64_t)sizeof(DiskHeader) + (uint64_t)h.count * sizeof(Entry) > (uint64_t)fileSize) {
        fclose(f);
        return false;
    }

    g_entries = (Entry*)malloc(sizeof(Entry) * h.count);
    if (!g_entries || fread(g_entries, sizeof(Entry), h.count, f) != h.count) {
        free(g_entries); g_entries = nullptr;
        fclose(f);
        return false;
    }
    g_count = h.count;
    for (uint32_t i = 0; i < g_count; ++i) g_entries[i].name[NAME_LEN - 1] = 0;

    g_audioFile = f;
    g_fileSize  = fileSize;

    g_sema     = sceKernelCreateSema("snd_lock", 0, 1, 1, 0);
    g_fileSema = sceKernelCreateSema("snd_file", 0, 1, 1, 0);
    if (g_sema < 0 || g_fileSema < 0) { mixerAbort(); return false; }

    g_hw = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, BLOCK, PSP_AUDIO_FORMAT_STEREO);
    if (g_hw < 0) { mixerAbort(); return false; }

	g_quit = 0;
    g_thid = sceKernelCreateThread("snd_mix", mixerThread, 0x10, 0x10000, PSP_THREAD_ATTR_USER, 0);
    if (g_thid < 0) { mixerAbort(); return false; }
    g_loadThid = sceKernelCreateThread("snd_load", loaderThread, 0x18, 0x10000, PSP_THREAD_ATTR_USER, 0);
    if (g_loadThid < 0) { mixerAbort(); return false; }
    if (sceKernelStartThread(g_loadThid, 0, 0) < 0) { mixerAbort(); return false; }
    if (sceKernelStartThread(g_thid, 0, 0) < 0)     { mixerAbort(); return false; }
    return true;
}

void mixerShutdown() {
    g_quit = 1;
    killThread(g_loadThid);
    killThread(g_thid);
    g_loading = nullptr;

    for (int i = 0; i < MAX_ACTIVE; ++i)
        if (g_act[i]) { g_act[i]->active = false; g_act[i] = nullptr; }
    g_muted = 0;

    if (g_hw >= 0)   { sceAudioChRelease(g_hw); g_hw = -1; }
    if (g_sema >= 0) { sceKernelDeleteSema(g_sema); g_sema = -1; }
    free(g_entries); g_entries = nullptr; g_count = 0; g_fileSize = 0;

    if (g_audioFile)     { fclose(g_audioFile); g_audioFile = nullptr; }
    if (g_fileSema >= 0) { sceKernelDeleteSema(g_fileSema); g_fileSema = -1; }
}

Snd* sndLoad(const char* name, bool stream, bool loop) {
    if (!name || g_hw < 0)
        return nullptr;

    const Entry* e = findEntry(name);

    if (!e || e->frames == 0 || e->rate == 0) {
        printf("sndLoad: brak w archiwum: %s\n", name);
        return nullptr;
    }

    uint32_t channels = entryChannels(e);

    if (channels != 1 && channels != 2) {
        printf("sndLoad: niepoprawna liczba kanalow: %s\n", name);
        return nullptr;
    }

    if (e->rate != 11025 &&
        e->rate != 16000 &&
        e->rate != 22050 &&
		e->rate != 44100) {
        printf("sndLoad: nieobslugiwana czestotliwosc: %s\n", name);
        return nullptr;
    }
	
	{
        const uint64_t bytes = (uint64_t)e->frames * frameBytes(e);

        if ((uint64_t)e->offset + bytes > (uint64_t)g_fileSize) {
            printf("sndLoad: dane poza plikiem archiwum: %s\n", name);
            return nullptr;
        }
    }

    Snd* s = (Snd*)calloc(1, sizeof(Snd));

    if (!s)
        return nullptr;

    s->e = e;
    s->loop = loop;
    s->stream = stream;
    s->vol = 256;
    s->step = (uint32_t)(((uint64_t)e->rate << 16) / OUT_RATE);
    s->ch = -1;

    const uint32_t fb = frameBytes(e);

    if (stream) {
        s->streamFrames = mixerIsLowMem() ? STREAM_FRAMES_LOWMEM : STREAM_FRAMES_HIMEM;
        s->buf = (uint8_t*)malloc((size_t)s->streamFrames * fb);

        if (!s->buf || !primeStream(s)) {
            free(s->buf);
            free(s);
            return nullptr;
        }
    } else {
        s->ram = (uint8_t*)malloc((size_t)e->frames * fb);

        bool ok = s->ram && readArchive(s->ram, (size_t)e->frames * fb, (long)e->offset);
        if (!ok) {
            free(s->ram);
            free(s);
            return nullptr;
        }
        s->buf = s->ram;
    }

    return s;
}

void sndFree(Snd* s) {
	if (!s) return;
    lock();
    deactivate(s);
    unlock();

    for (;;) {
        lock();
        bool busy = (g_loading == s);
        unlock();
        if (!busy) break;
        sceKernelDelayThread(1000);
    }
    free(s->stream ? s->buf : s->ram);
    free(s);
}

void sndPlay(Snd* s, int ch) {
    if (!s) return;
    lock();
    for (int i = 0; i < MAX_ACTIVE; ++i)
        if (g_act[i] && g_act[i] != s && g_act[i]->ch == ch) deactivate(g_act[i]);
    s->ch = ch;
    if (s->stream && !s->fromStart) ringReset(s);
    if (!s->active) {
        int slot = -1;
        for (int i = 0; i < MAX_ACTIVE; ++i) if (!g_act[i]) { slot = i; break; }
        if (slot >= 0) { g_act[slot] = s; s->active = true; }
    }
    if (s->active) { s->frame = 0; s->frac = 0; s->paused = false; }
    unlock();
}

void sndStopAll() {
    lock();
    for (int i = 0; i < MAX_ACTIVE; ++i)
        if (g_act[i]) deactivate(g_act[i]);
    unlock();
}

void sndStop(Snd* s)  { if (!s) return; lock(); deactivate(s); unlock(); }
void sndPause(Snd* s, int p) { if (!s) return; lock(); if (s->active) s->paused = p != 0; unlock(); }
void sndSetEnabled(bool enabled) { g_enabled = enabled; }
void sndSetMuted(int muted) { lock(); g_muted = muted ? 1 : 0; unlock(); }
void sndSetLoop(Snd* s, int l) {
    if (!s) return;
    lock();
    s->loop = l != 0;
    if (s->loop && s->stream && s->eof) {
        s->eof = false;
        s->srcPos = 0;
    }
    unlock();
}

void sndSetVolume(Snd* s, int percent) {
    if (!s) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    lock();
    s->vol = percent * 256 / 100;
    unlock();
}
bool sndPlaying(Snd* s) { return s && s->active; }

static bool g_lowMem = false;

bool mixerIsLowMem() { return g_lowMem; }

static void detectLowMem() {
    enum { MAX_MB = 64, THRESHOLD_MB = 32 };

    void* head = nullptr;
    int n = 0;

    while (n < MAX_MB) {
        void** p = (void**)malloc(1024 * 1024);
        if (!p) break;
        *p = head;
        head = p;
        ++n;
    }

    while (head) {
        void* next = *(void**)head;
        free(head);
        head = next;
    }

    const int stillFreeMB = (int)(sceKernelTotalFreeMemSize() / (1024u * 1024u));

#ifdef FORCE_LOWMEM
    g_lowMem = true;
#elif defined(FORCE_HIMEM)
    g_lowMem = false;
#else
    g_lowMem = (n < THRESHOLD_MB) || ((n + stillFreeMB) < THRESHOLD_MB);
#endif

    printf("audio: bloki %d MB + wolne %d MB -> %s\n", n, stillFreeMB, g_lowMem ? "tryb 32 MB (audio_fat.bin)" : "tryb 64 MB (audio.bin)");
}

bool mixerInitAuto() {
    detectLowMem();

    if (g_lowMem)
        return mixerInit("romfs/audio_fat.bin");

    if (mixerInit("romfs/audio.bin")) return true;
    g_lowMem = true;
    return mixerInit("romfs/audio_fat.bin");
}