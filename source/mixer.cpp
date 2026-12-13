#include "included/mixer.hpp"
#include <pspkernel.h>
#include <pspaudio.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

#define OUT_RATE       44100
#define BLOCK          512
#define MAX_ACTIVE     32
#define STREAM_FRAMES  32768
#define NAME_LEN       48

namespace {
struct DiskHeader { char magic[4]; uint32_t count, dataStart, reserved; };
struct Entry { char name[NAME_LEN]; uint32_t offset, frames, rate, channels; };
static_assert(sizeof(DiskHeader) == 16 && sizeof(Entry) == 64, "layout");

Entry*   g_entries = nullptr;
uint32_t g_count   = 0;
char     g_path[128];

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
    FILE*        fp;
    uint8_t*     buf;
    uint32_t     bufStart, bufFrames;
    uint32_t     frame, frac, step;
    int          vol;
	int 		 ch;
    bool         loop, paused, stream, active;
};

namespace {
Snd*          g_act[MAX_ACTIVE];
SceUID        g_sema = -1;
SceUID        g_thid = -1;
int           g_hw   = -1;
volatile int  g_quit = 0;
volatile int  g_muted = 0;

inline void lock()   { if (g_sema >= 0) sceKernelWaitSema(g_sema, 1, 0); }
inline void unlock() { if (g_sema >= 0) sceKernelSignalSema(g_sema, 1); }

inline int readSample(const Snd* s, uint32_t frame, uint32_t channel) {
    const Entry* e = s->e;
    uint32_t channels = entryChannels(e);

    if (channel >= channels)
        return 0;

    uint32_t index = frame * channels + channel;

    if (entry8Bit(e)) {
        return ((int)s->buf[index] - 128) << 8;
    }

    int16_t sample;

    memcpy(
        &sample,
        s->buf + index * 2,
        sizeof(sample)
    );

    return sample;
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

bool refill(Snd* s, uint32_t idx) {
    const Entry* e = s->e;

    uint32_t fb = frameBytes(e);
    uint32_t n = e->frames - idx;

    if (n > STREAM_FRAMES)
        n = STREAM_FRAMES;

    if (fseek(s->fp,
        (long)(e->offset + idx * fb),
        SEEK_SET) != 0)
        return false;

    size_t got = fread(s->buf, fb, n, s->fp);

    if (got == 0)
        return false;

    s->bufStart = idx;
    s->bufFrames = (uint32_t)got;

    return true;
}

void mixVoice(Snd* s, int* mix, int n) {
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
        uint32_t rel = frame - s->bufStart;
        if (rel >= s->bufFrames) {
            if (!s->stream || !refill(s, frame)) { deactivate(s); return; }
            rel = 0;
        }
        int l, r;
        if (st) {
			l = readSample(s, rel, 0);
			r = readSample(s, rel, 1);
		} else {
			l = r = readSample(s, rel, 0);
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

bool mixerInit(const char* archive) {
    if (g_hw >= 0) return true;
    snprintf(g_path, sizeof(g_path), "%s", archive);

    FILE* f = fopen(g_path, "rb");
    if (!f) return false;
    DiskHeader h;
    if (fread(&h, sizeof(h), 1, f) != 1 || memcmp(h.magic, "FPK2", 4) != 0 || h.count == 0) {
        fclose(f);
        return false;
    }
    g_entries = (Entry*)malloc(sizeof(Entry) * h.count);
    if (!g_entries || fread(g_entries, sizeof(Entry), h.count, f) != h.count) {
        free(g_entries); g_entries = nullptr;
        fclose(f);
        return false;
    }
    fclose(f);
    g_count = h.count;
    for (uint32_t i = 0; i < g_count; ++i) g_entries[i].name[NAME_LEN - 1] = 0;

    g_sema = sceKernelCreateSema("snd_lock", 0, 1, 1, 0);
    g_hw = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, BLOCK, PSP_AUDIO_FORMAT_STEREO);
    if (g_hw < 0) return false;

    g_quit = 0;
    g_thid = sceKernelCreateThread("snd_mix", mixerThread, 0x10, 0x10000, PSP_THREAD_ATTR_USER, 0);
    if (g_thid < 0) return false;
    sceKernelStartThread(g_thid, 0, 0);
    return true;
}

void mixerShutdown() {
    if (g_thid >= 0) {
        g_quit = 1;
        SceUInt timeout = 1000 * 1000;
        sceKernelWaitThreadEnd(g_thid, &timeout);
        sceKernelDeleteThread(g_thid);
        g_thid = -1;
    }
    if (g_hw >= 0) { sceAudioChRelease(g_hw); g_hw = -1; }
    if (g_sema >= 0) { sceKernelDeleteSema(g_sema); g_sema = -1; }
    free(g_entries); g_entries = nullptr; g_count = 0;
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

    FILE* fp = fopen(g_path, "rb");

    if (!fp) {
        free(s);
        return nullptr;
    }

    if (stream) {
        s->fp = fp;

        s->buf = (uint8_t*)malloc(STREAM_FRAMES * fb);

        if (!s->buf) {
            fclose(fp);
            free(s);
            return nullptr;
        }

        if (!refill(s, 0)) {
            fclose(fp);
            free(s->buf);
            free(s);
            return nullptr;
        }
    } else {
        s->ram = (uint8_t*)malloc((size_t)e->frames * fb);

        bool ok = s->ram && fseek(fp, (long)e->offset, SEEK_SET) == 0 && fread(s->ram, fb, e->frames, fp) == e->frames;

        fclose(fp);

        if (!ok) {
            free(s->ram);
            free(s);
            return nullptr;
        }

        s->buf = s->ram;
        s->bufFrames = e->frames;
        s->bufStart = 0;
    }

    return s;
}

void sndFree(Snd* s) {
    if (!s) return;
    lock();
    deactivate(s);
    unlock();
    if (s->fp) fclose(s->fp);
    free(s->stream ? s->buf : s->ram);
    free(s);
}

void sndPlay(Snd* s, int ch) {
    if (!s) return;
    lock();
    if (ch == 0) {
        for (int i = 0; i < MAX_ACTIVE; ++i)
            if (g_act[i] && g_act[i] != s && g_act[i]->ch == 0) deactivate(g_act[i]);
    }
    s->ch = ch;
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
void sndSetMuted(int muted) { lock(); g_muted = muted ? 1 : 0; unlock(); }
void sndSetLoop(Snd* s, int l) { if (s) s->loop = l != 0; }
void sndSetVolume(Snd* s, int percent) {
    if (!s) return;
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    s->vol = percent * 256 / 100;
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

#ifdef FORCE_LOWMEM
    g_lowMem = true;
#elif defined(FORCE_HIMEM)
    g_lowMem = false;
#else
    g_lowMem = (n < THRESHOLD_MB);
#endif

    printf("audio: dostepne bloki %d MB -> %s\n", n,
           g_lowMem ? "tryb 32 MB (audio_fat.bin)" : "tryb 64 MB (audio.bin)");
}

bool mixerInitAuto() {
    detectLowMem();

    if (g_lowMem)
        return mixerInit("romfs/audio_fat.bin");

    if (mixerInit("romfs/audio.bin")) return true;
    g_lowMem = true;
    return mixerInit("romfs/audio_fat.bin");
}