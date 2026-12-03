
#ifdef PSP
    #include <pspthreadman.h>
    #include <pspaudio.h>
#endif

#include "oslib.h"
#include "audio.h"

int osl_audioDefaultNumSamples = 512;

static int audio_ready = 0;
int osl_suspendNumber = 0;
int osl_audioStandBy = 0;

OSL_AUDIO_VOICE osl_audioVoices[OSL_NUM_AUDIO_CHANNELS];
static osl_audio_channelinfo AudioStatus[OSL_NUM_AUDIO_CHANNELS];
volatile int osl_audioActive[OSL_NUM_AUDIO_CHANNELS];
static u32 *audio_sndbuf[OSL_NUM_AUDIO_CHANNELS];
long osl_filesave[OSL_NUM_AUDIO_CHANNELS];

int (*osl_audioOldPowerCallback)(int, int, void*) = NULL;

void oslAudioChannelThreadCallback(int channel, void *buf, unsigned int reqn) {
	if (channel < 0 || channel >= OSL_NUM_AUDIO_CHANNELS || AudioStatus[channel].callback == NULL) {
		return;
	}

	void (*callback)(unsigned int, void*, unsigned int) = AudioStatus[channel].callback;
	callback(channel, buf, reqn);
}

void oslAudioSetChannelCallback(int channel, void* callback) {
	if (channel < 0 || channel >= OSL_NUM_AUDIO_CHANNELS) {
		return;
	}
	AudioStatus[channel].callback = (void (*)(unsigned int, void*, unsigned int)) callback;
}

int oslAudioOutBlocking(unsigned int channel, unsigned int vol1, unsigned int vol2, void *buf) {
	if (!audio_ready) return -1;
	if (vol1 > OSL_VOLUME_MAX) vol1 = OSL_VOLUME_MAX;
	if (vol2 > OSL_VOLUME_MAX) vol2 = OSL_VOLUME_MAX;

	return sceAudioOutputPannedBlocking(AudioStatus[channel].handle, vol1, vol2, buf);
}

static int oslAudioChannelThread(int args, void *argp) {
	int channel = *(int*)argp;
	int bufferIndex = 0;
	int is_mono = (osl_audioVoices[channel].mono == 0x10);
	int bytes_per_sample = is_mono ? 2 : 4;
	int buffer_size = osl_audioVoices[channel].numSamples * bytes_per_sample * 2;

	audio_sndbuf[channel] = (u32*)calloc(1, buffer_size);
	if (!audio_sndbuf[channel]) {
		return -1;
	}

	memset(audio_sndbuf[channel], 0, buffer_size);

	while (osl_audioActive[channel] > 0) {
		void* bufptr = (u8*)audio_sndbuf[channel] + bufferIndex * osl_audioVoices[channel].numSamples * bytes_per_sample;
		void (*callback)(unsigned int channel, void *buf, unsigned int reqn) = AudioStatus[channel].callback;

		AudioStatus[channel].inProgress = 1;
		if (callback && osl_audioActive[channel] == 1) {
			callback(channel, bufptr, osl_audioVoices[channel].numSamples);
		} else {
			memset(bufptr, 0, osl_audioVoices[channel].numSamples * bytes_per_sample);
		}
		AudioStatus[channel].inProgress = 0;

		oslAudioOutBlocking(channel, osl_audioVoices[channel].sound->volumeLeft, osl_audioVoices[channel].sound->volumeRight, bufptr);
		bufferIndex = (bufferIndex ? 0 : 1);
	}

	osl_audioActive[channel] = -2;
	free(audio_sndbuf[channel]);
	audio_sndbuf[channel] = NULL;

	AudioStatus[channel].threadhandle = -1;
	AudioStatus[channel].callback = NULL;
	if (AudioStatus[channel].handle != -1) {
		sceAudioChRelease(AudioStatus[channel].handle);
		AudioStatus[channel].handle = -1;
	}

	osl_audioVoices[channel].sound = NULL;
	osl_audioActive[channel] = 0;

	sceKernelExitDeleteThread(0);
	return 0;
}

void oslAudioDeleteChannel(int i) {
	osl_audioActive[i]=-1;
}

static void setChannelSound(int voice, OSL_SOUND *s) {
	if (s == NULL) {
		return;
	}

	osl_audioVoices[voice].numSamples = (s->numSamples == 0) ? osl_audioDefaultNumSamples : s->numSamples;

	osl_audioVoices[voice].data = s->data;
	osl_audioVoices[voice].format = s->format;
	osl_audioVoices[voice].size = s->size;
	osl_audioVoices[voice].divider = s->divider;
	osl_audioVoices[voice].mono = s->mono;
	osl_audioVoices[voice].dataplus = s->dataplus;
	osl_audioVoices[voice].isStreamed = s->isStreamed;

	osl_audioVoices[voice].sound = s;
}

int oslAudioCreateChannel(int i, int format, int numSamples, OSL_SOUND *s) {
	char threadName[32];
	int ret;

	AudioStatus[i].handle = -1;
	AudioStatus[i].threadhandle = -1;
	AudioStatus[i].callback = NULL;

	setChannelSound(i, s);

	AudioStatus[i].handle = sceAudioChReserve(i, osl_audioVoices[i].numSamples, format);
	if (AudioStatus[i].handle < 0) {
		return -1;
	}

	audio_ready = 1;
	osl_audioActive[i] = 1;

	snprintf(threadName, sizeof(threadName), "audiot%d", i);

	AudioStatus[i].threadhandle = sceKernelCreateThread(threadName, (SceKernelThreadEntry)&oslAudioChannelThread, 0x10, 0x10000, 0, NULL);
	if (AudioStatus[i].threadhandle < 0) {
		sceAudioChRelease(AudioStatus[i].handle);
		AudioStatus[i].handle = -1;
		return -1;
	}

	ret = sceKernelStartThread(AudioStatus[i].threadhandle, sizeof(i), &i);
	if (ret != 0) {
		osl_audioActive[i] = 0;
		sceKernelWaitThreadEnd(AudioStatus[i].threadhandle, NULL);
		sceKernelDeleteThread(AudioStatus[i].threadhandle);
		AudioStatus[i].threadhandle = -1;
		sceAudioChRelease(AudioStatus[i].handle);
		AudioStatus[i].handle = -1;
		return -1;
	}

	return 0;
}

int oslAudioRecreateChannel(int i, int format, int numSamples, OSL_SOUND *s) {
	if (osl_audioVoices[i].numSamples == numSamples && osl_audioVoices[i].sound == s) {
		sceAudioChangeChannelConfig(i, format);
		setChannelSound(i, s);
		osl_audioActive[i] = 1;
		return 0;
	}

	oslAudioDeleteChannel(i);

	while (osl_audioActive[i] != 0) {
	}

	sceKernelWaitThreadEnd(AudioStatus[i].threadhandle, NULL);

	if (oslAudioCreateChannel(i, format, numSamples, s) < 0) {
		return -1;
	}

	return 0;
}

int oslGetSoundChannel(OSL_SOUND *s) {
	for (int i = 0; i < OSL_NUM_AUDIO_CHANNELS; i++) {
		if (osl_audioVoices[i].sound == s) {
			return i;
		}
	}
	return -1;
}


#include "readwav.h"

void oslDecodeWav(unsigned int i, void* buf, unsigned int length) {
	unsigned int j, k, samples = 1 << osl_audioVoices[i].divider;
	unsigned short* data = (unsigned short*)buf, cur1, cur2;
	WAVE_SRC* wav = (WAVE_SRC*)osl_audioVoices[i].dataplus;
	unsigned char* streambuffer = NULL;
	int len;

	if (wav->stream) {

		int bytes_per_sample = wav->fmt.bits_sample >> 3;
		int channels = (osl_audioVoices[i].mono == 0) ? 2 : 1;

		int source_samples = length / samples;

		len = source_samples * channels * bytes_per_sample;

		streambuffer = (unsigned char*)malloc(len);
		if (streambuffer == NULL) {
			return;
		}

		VirtualFileRead(streambuffer, len, 1, wav->fp);
		wav->streambuffer = streambuffer;
	}

	if (samples == 1) {
		if (osl_audioVoices[i].mono == 0) {
			length <<= 1;
		}
		for (j = 0; j < length; j++) {
			*data++ = get_next_wav_sample(wav);
		}
	} else {
		length >>= osl_audioVoices[i].divider;
		if (osl_audioVoices[i].mono == 0) {
			for (j = 0; j < length; j++) {
				cur1 = get_next_wav_sample(wav);
				cur2 = get_next_wav_sample(wav);
				for (k = 0; k < samples; k++) {
					*data++ = cur1;
					*data++ = cur2;
				}
			}
		} else {
			for (j = 0; j < length; j++) {
				cur1 = get_next_wav_sample(wav);
				for (k = 0; k < samples; k++) {
					*data++ = cur1;
				}
			}
		}
	}

	if (wav->chunk_left <= 0) {
		if (osl_audioVoices[i].sound->endCallback) {
			if (osl_audioVoices[i].sound->endCallback(osl_audioVoices[i].sound, i)) {
				free(streambuffer);
				return;
			}
		}
		oslAudioDeleteChannel(i);
	}

	if (wav->stream) {
		free(streambuffer);
	}
}

void oslAudioCallback(unsigned int i, void* buf, unsigned int length) {
	if (!osl_audioVoices[i].sound || !osl_audioVoices[i].sound->audioCallback) {
		oslAudioDeleteChannel(i);
		return;
	}

	if (!osl_audioVoices[i].sound->audioCallback(i, buf, length)) {
		if (osl_audioVoices[i].sound->endCallback) {
			if (osl_audioVoices[i].sound->endCallback(osl_audioVoices[i].sound, i)) {
				return;
			}
		}
		oslAudioDeleteChannel(i);
	}
}

#ifdef PSP
int oslAudioPowerCallback(int unknown, int pwrflags, void *common) {
	OSL_SOUND *s;
	VIRTUAL_FILE *f = NULL;
	int i;

	if (pwrflags & PSP_POWER_CB_POWER_SWITCH) {
		osl_audioStandBy = 1;
		for (i = 0; i < OSL_NUM_AUDIO_CHANNELS; i++) {
			s = osl_audioVoices[i].sound;
			if (s && s->isStreamed) {
				osl_audioActive[i] = 3;
				f = s->standBySound(s);
				if (f) {
					osl_filesave[i] = VirtualFileTell(f);
				}
			}
		}
		osl_suspendNumber++;
	}
	else if (pwrflags & PSP_POWER_CB_RESUME_COMPLETE) {
		osl_audioStandBy = 0;
	}

	if (osl_audioOldPowerCallback) {
		return osl_audioOldPowerCallback(unknown, pwrflags, common);
	}

	return 0;
}
#endif

int oslInitAudio() {
	int i;

	for (i = 0; i < OSL_NUM_AUDIO_CHANNELS; i++) {
		osl_audioActive[i] = 0;
		osl_audioVoices[i].sound = NULL;

		AudioStatus[i].handle = -1;
		AudioStatus[i].threadhandle = -1;
		AudioStatus[i].callback = NULL;
	}

	audio_ready = 0;
	memset(osl_audioVoices, 0, sizeof(osl_audioVoices));
	osl_suspendNumber = 0;

#ifdef PSP
	osl_audioOldPowerCallback = osl_powerCallback;
	osl_powerCallback = oslAudioPowerCallback;
#endif

	osl_audioStandBy = 0;
	return 0;
}

void oslDeinitAudio() {
	for (int i = 0; i < OSL_NUM_AUDIO_CHANNELS; i++) {
		oslAudioDeleteChannel(i);
	}

	osl_powerCallback = osl_audioOldPowerCallback;

	audio_ready = 0;
}

OSL_SOUND *oslLoadSoundFile(const char *filename, int stream) {
	if (filename == NULL || strlen(filename) < 4) {
		return NULL;
	}

	int isStream = (stream & OSL_FMT_STREAM) ? 1 : 0;

	if (!strcmp(filename + strlen(filename) - 4, ".bgm")) {
		return oslLoadSoundFileBGM(filename, isStream);
	}
	else if (!strcmp(filename + strlen(filename) - 4, ".wav")) {
		return oslLoadSoundFileWAV(filename, isStream);
	}

	return NULL;
}

void oslDeleteSound(OSL_SOUND *s) {
	if (s == NULL) {
		return;
	}

	oslStopSound(s);

	if (s->deleteSound != NULL) {
		s->deleteSound(s);
	}

	free(s);
}

int oslAudioReactiveSound(OSL_SOUND *s) {
	if (s->isStreamed && s->suspendNumber < osl_suspendNumber) {
		VIRTUAL_FILE *f;
		VIRTUAL_FILE **w = NULL;
		int channel;

		f = VirtualFileOpen(s->filename, 0, VF_AUTO, VF_O_READ);
		if (!f) {
			return 0;
		}

		w = s->reactiveSound(s, f);
		channel = oslGetSoundChannel(s);

		if (channel >= 0) {
			VirtualFileSeek(f, osl_filesave[channel], SEEK_SET);
		}

		*w = f;
		s->suspendNumber = osl_suspendNumber;

		return (channel >= 0) ? 1 : 2;
	}

	return 0;
}

int oslSoundLoopFunc(OSL_SOUND *s, int voice) {
	oslPlaySound(s, voice);

	return 1;
}

void oslAudioVSync() {
	if (osl_audioStandBy) {
		return;
	}

	for (int i = 0; i < OSL_NUM_AUDIO_CHANNELS; i++) {
		if (osl_audioActive[i] != 3) {
			continue;
		}

		if (osl_audioVoices[i].sound) {
			if (oslAudioReactiveSound(osl_audioVoices[i].sound)) {
				osl_audioActive[i] = 1;
			}
		}
	}
}

void oslPlaySound(OSL_SOUND *s, int voice) {
	if (voice < 0 || voice >= OSL_NUM_AUDIO_CHANNELS || s == NULL) {
		return;
	}

	while (osl_audioActive[voice] == -2) {
	}

	if (!osl_audioActive[voice]) {
		oslAudioCreateChannel(voice, s->mono, osl_audioVoices[voice].numSamples, s);
	} else {
		oslAudioRecreateChannel(voice, s->mono, osl_audioVoices[voice].numSamples, s);
	}

	if (oslAudioReactiveSound(s) != 1) {
		s->playSound(s);
	}

	oslAudioSetChannelCallback(voice, oslAudioCallback);
}

void oslStopSound(OSL_SOUND *s) {
	int voice = oslGetSoundChannel(s);

	if (s && s->stopSound) {
		s->stopSound(s);
	}

	if (voice >= 0) {
		oslAudioDeleteChannel(voice);
	}
}

void oslPauseSound(OSL_SOUND *s, int pause) {
	int voice = oslGetSoundChannel(s);

	if (voice >= 0) {
		if (pause == -1) {
			osl_audioActive[voice] = 3 - osl_audioActive[voice];
		}
		else {
			osl_audioActive[voice] = pause ? 2 : 1;
		}
	}
}

void oslAudioCallback_PlaySound_WAV(OSL_SOUND *s) {
	if (s == NULL || s->dataplus == NULL) {
		return;
	}

	WAVE_SRC *wav = (WAVE_SRC*)s->dataplus;

	if (s->isStreamed) {
		VirtualFileSeek(wav->fp, wav->basefp, SEEK_SET);
	}
	else {
		wav->data = wav->database;
	}

	wav->chunk_left = wav->chunk_base;
}

void oslAudioCallback_StopSound_WAV(OSL_SOUND *s) {
}

int oslAudioCallback_AudioCallback_WAV(unsigned int i, void* buf, unsigned int length) {
	oslDecodeWav(i, buf, length);
	return 1;
}

VIRTUAL_FILE** oslAudioCallback_ReactiveSound_WAV(OSL_SOUND *s, VIRTUAL_FILE *f) {
	if (s == NULL || s->dataplus == NULL) {
		return NULL;
	}

	VIRTUAL_FILE **w = (VIRTUAL_FILE**)&((WAVE_SRC*)s->dataplus)->fp;
	return w;
}

VIRTUAL_FILE* oslAudioCallback_StandBy_WAV(OSL_SOUND *s) {
	if (s == NULL || s->dataplus == NULL) {
		return NULL;
	}

	VIRTUAL_FILE *f = (VIRTUAL_FILE*)((WAVE_SRC*)s->dataplus)->fp;
	return f;
}

void oslAudioCallback_DeleteSound_WAV(OSL_SOUND *s) {
	if (s == NULL || s->dataplus == NULL) {
		return;
	}

	WAVE_SRC *wav = (WAVE_SRC*)s->dataplus;

	if (s->isStreamed) {
		close_wave_src(wav);
	}
	else {
		free(wav->database);
	}

	free(s->dataplus);
}

OSL_SOUND *oslLoadSoundFileWAV(const char *filename, int stream) {
	OSL_SOUND *s = NULL;
	WAVE_SRC *wav = NULL;

	s = (OSL_SOUND*)malloc(sizeof(OSL_SOUND));
	if (!s) {
		goto error;
	}

	memset(s, 0, sizeof(OSL_SOUND));

	wav = (WAVE_SRC*)malloc(sizeof(WAVE_SRC));
	if (!wav) {
		free(s);
		goto error;
	}

	if (open_wave_src(wav, filename) < 0) {
		free(s);
		free(wav);
		goto error;
	}

	if (wav->fmt.channels == 1) {
		s->mono = 0x10;
	} else {
		s->mono = 0x00;
	}
	wav->basefp = VirtualFileTell(wav->fp);
	wav->chunk_base = wav->chunk_left;
	s->size = (int)wav->chunk_left;
	s->endCallback = NULL;
	s->volumeLeft = s->volumeRight = OSL_VOLUME_MAX;
	s->format = 0;
	s->numSamples = 0;

	if (wav->fmt.sample_rate >= 44100) {
		s->divider = OSL_FMT_44K;
	} else if (wav->fmt.sample_rate >= 22050) {
		s->divider = OSL_FMT_22K;
	} else {
		s->divider = OSL_FMT_11K;
	}

	s->isStreamed = stream;
	s->dataplus = wav;
	wav->stream = stream;

	if (s->isStreamed) {
		if (strlen(filename) >= sizeof(s->filename)) {
			oslFatalError("Sound file name too long!");
		}
		s->suspendNumber = osl_suspendNumber;
		strcpy(s->filename, filename);
	} else {
		wav->database = (unsigned char*)malloc(s->size);
		if (!wav->database) {
			free(s);
			close_wave_src(wav);
			free(wav);
			goto error;
		}

		VirtualFileRead(wav->database, s->size, 1, wav->fp);
		wav->data = wav->database;
		close_wave_src(wav);
	}

	s->audioCallback = oslAudioCallback_AudioCallback_WAV;
	s->playSound = oslAudioCallback_PlaySound_WAV;
	s->stopSound = oslAudioCallback_StopSound_WAV;
	s->standBySound = oslAudioCallback_StandBy_WAV;
	s->reactiveSound = oslAudioCallback_ReactiveSound_WAV;
	s->deleteSound = oslAudioCallback_DeleteSound_WAV;

	return s;

error:
	oslHandleLoadNoFailError(filename);
	return NULL;
}
