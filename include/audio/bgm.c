#include "oslib.h"

typedef struct ADGlobals {
	const unsigned char *data;
	int last_sample;
	int last_index;
} OSL_ADGlobals;

void oslStartAD(OSL_ADGlobals *ad, const unsigned char *data) {
	ad->data = data;
	ad->last_sample = 0;
	ad->last_index = 0;
}

void oslRepriseAD(OSL_ADGlobals *ad, const unsigned char *data) {
	ad->data = data;
}

static const signed char ima9_step_indices[16] = {
	-1, -1, -1, -1, 2, 4, 7, 12,
	-1, -1, -1, -1, 2, 4, 7, 12
};

const unsigned short ima_step_table[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
	19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
	50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
	130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
	337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
	876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
	2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
	5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
	15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

static inline int ima9_rescale(int step, unsigned int code) {
	int diff = step >> 3;
	if (code & 1) {
		diff += step >> 2;
	}
	if (code & 2) {
		diff += step >> 1;
	}
	if (code & 4) {
		diff += step;
	}
	if ((code & 7) == 7) {
		diff += step >> 1;
	}
	if (code & 8) {
		diff = -diff;
	}
	return diff;
}

short *oslDecodeADMono(OSL_ADGlobals *ad, short *dst, const unsigned char *src, unsigned int len, unsigned int unused, unsigned int streaming) {
	int last_sample = ad->last_sample;
	int index = ad->last_index;
	unsigned int byte = 0;
	unsigned char *streambuffer = NULL;
	unsigned char *streambuffer_start = NULL;

	if (streaming) {
		unsigned int bytes_needed = (len + 1) >> 1;
		streambuffer = (unsigned char *)malloc(bytes_needed);
		if (!streambuffer) {
			return dst;
		}
		streambuffer_start = streambuffer;
		VirtualFileRead(streambuffer, bytes_needed, 1, (VIRTUAL_FILE *)src);
	}

	while (len > 0) {
		int step, diff;
		unsigned int code;

		if (index < 0) index = 0;
		if (index > 88) index = 88;
		step = ima_step_table[index];

		if (len & 1) {
			code = byte >> 4;
		} else {
			byte = streaming ? *streambuffer++ : *src++;
			code = byte & 0x0f;
		}

		diff = step >> 3;
		if (code & 1) diff += step >> 2;
		if (code & 2) diff += step >> 1;
		if (code & 4) diff += step;
		if (code & 8) diff = -diff;

		last_sample += diff;

		if (last_sample > 32767) last_sample = 32767;
		if (last_sample < -32768) last_sample = -32768;

		index += ima9_step_indices[code & 0x07];

		*dst++ = (short)last_sample;
		*dst++ = (short)last_sample;

		len--;
	}

	ad->last_index = index;
	ad->last_sample = last_sample;
	ad->data = src;

	if (streambuffer_start) {
		free(streambuffer_start);
	}

	return dst;
}


void oslAudioCallback_StopSound_BGM(OSL_SOUND *s) {
	if (s->isStreamed)
		VirtualFileSeek((VIRTUAL_FILE *)s->data, s->baseoffset, SEEK_SET);
}

void oslAudioCallback_PlaySound_BGM(OSL_SOUND *s) {
	oslAudioCallback_StopSound_BGM(s);
	oslStartAD((OSL_ADGlobals *)s->dataplus, (unsigned char *)s->data);
}

int oslAudioCallback_AudioCallback_BGM(unsigned int i, void *buf, unsigned int length) {
	unsigned int l = 0;
	OSL_ADGlobals *ad = (OSL_ADGlobals *)osl_audioVoices[i].dataplus;

	memset(buf, 0, length << 2);

	if (osl_audioVoices[i].size <= 0)
		return 1;

	int upsample = 1 << osl_audioVoices[i].divider;

	unsigned int src_samples = length / upsample;

	l = src_samples >> 1;
	if (l > osl_audioVoices[i].size)
		l = osl_audioVoices[i].size;

	unsigned int nibbles = l << 1;

	short *out = (short *)buf;
	short *decoded_end = oslDecodeADMono(ad, out, ad->data, nibbles, 1,
	                                    osl_audioVoices[i].isStreamed);
	if (upsample > 1) {
		unsigned int decoded = (unsigned int)(decoded_end - out) / 2;
		while (decoded > 0) {
			unsigned int sample = --decoded;
			short left = out[sample * 2];
			short right = out[sample * 2 + 1];
			unsigned int dest = sample * upsample * 2;
			for (int k = 0; k < upsample; k++) {
				out[dest++] = left;
				out[dest++] = right;
			}
		}
	}

	osl_audioVoices[i].size -= l;

	if (osl_audioVoices[i].size <= 0 && l) {
		return 0;
	}
	return 1;
}

VIRTUAL_FILE **oslAudioCallback_ReactiveSound_BGM(OSL_SOUND *s, VIRTUAL_FILE *f) {
	VIRTUAL_FILE **w = (VIRTUAL_FILE **)&s->data;
	oslRepriseAD((OSL_ADGlobals *)s->dataplus, (unsigned char *)f);
	return w;
}

VIRTUAL_FILE *oslAudioCallback_StandBy_BGM(OSL_SOUND *s) {
	return (VIRTUAL_FILE *)s->data;
}

void oslAudioCallback_DeleteSound_BGM(OSL_SOUND *s) {
	if (s->isStreamed) {
		VirtualFileClose((VIRTUAL_FILE *)s->data);
	} else {
		free(s->data);
	}
}

OSL_SOUND *oslLoadSoundFileBGM(const char *filename, int stream) {
	VIRTUAL_FILE *f;
	int start_offset, end_offset;
	OSL_SOUND *s;
	OSL_ADGlobals *ad = NULL;
	BGM_FORMAT_HEADER bfh;

	s = (OSL_SOUND *)malloc(sizeof(OSL_SOUND));
	if (!s) goto error;
	memset(s, 0, sizeof(OSL_SOUND));

	f = VirtualFileOpen((void *)filename, 0, VF_AUTO, VF_O_READ);
	if (!f) goto cleanup_and_error;

	VirtualFileRead(&bfh, sizeof(bfh), 1, f);
	if (strcmp(bfh.strVersion, "OSLBGM v01")) goto cleanup_and_error;

	if (bfh.format == 1) {
		ad = (OSL_ADGlobals *)malloc(sizeof(OSL_ADGlobals));
		if (!ad) goto cleanup_and_error;
		s->dataplus = ad;
	}

	start_offset = VirtualFileTell(f);
	s->baseoffset = start_offset;
	VirtualFileSeek(f, 0, SEEK_END);
	end_offset = VirtualFileTell(f);
	if (end_offset - start_offset <= 0) goto cleanup_and_error;

	s->isStreamed = stream;
	if (s->isStreamed) {
		VirtualFileSeek(f, start_offset, SEEK_SET);
		if (strlen(filename) < sizeof(s->filename))
			strcpy(s->filename, filename);
		s->data = (void *)f;
	} else {
		VirtualFileSeek(f, start_offset, SEEK_SET);
		s->data = malloc(end_offset - start_offset);
		if (!s->data) goto cleanup_and_error;
		VirtualFileRead(s->data, end_offset - start_offset, 1, f);
		VirtualFileClose(f);
	}

	s->endCallback = NULL;
	s->numSamples = 0;
	s->format = bfh.format;
	s->divider = (bfh.sampleRate == 44100) ? OSL_FMT_44K :
	             (bfh.sampleRate == 22050) ? OSL_FMT_22K : OSL_FMT_11K;
	s->size = end_offset - start_offset;
	s->mono = 0x00;
	s->volumeLeft = s->volumeRight = OSL_VOLUME_MAX;

	s->audioCallback = oslAudioCallback_AudioCallback_BGM;
	s->playSound = oslAudioCallback_PlaySound_BGM;
	s->stopSound = oslAudioCallback_StopSound_BGM;
	s->standBySound = oslAudioCallback_StandBy_BGM;
	s->reactiveSound = oslAudioCallback_ReactiveSound_BGM;
	s->deleteSound = oslAudioCallback_DeleteSound_BGM;

	return s;

cleanup_and_error:
	free(s);
	if (ad) free(ad);
	VirtualFileClose(f);

error:
	oslHandleLoadNoFailError(filename);
	return NULL;
}
