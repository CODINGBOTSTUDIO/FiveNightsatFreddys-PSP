#include "oslib.h"
#include <pspaudiocodec.h>
#include <pspsdk.h>
#include <pspmpeg.h>


#define TYPE_ATRAC3 0x270
#define TYPE_ATRAC3PLUS 0xFFFE

#define SAMPLE_PER_FRAME_ATRAC3 1024
#define SAMPLE_PER_FRAME_ATRAC3PLUS 2048
#define SAMPLE_PER_FRAME_MP3 1152

#define AUDIO_ALIGN_ATRAC3 0xC0
#define AUDIO_ALIGN_ATRAC3PLUS 0x130
#define ATRAC3_BUFFER_SIZE 0x180
#define ATRAC3PLUS_HEADER_SIZE 8
#define ATRAC3PLUS_HEADER_0 0x0F
#define ATRAC3PLUS_HEADER_1 0xD0

#define ATRAC3_DECODE_TYPE 0x1001
#define ATRAC3PLUS_DECODE_TYPE 0x1000

#define MP3_HEADER_SIZE 4
#define MP3_BUFFER_SIZE 2889
#define MPEG1_VERSION 3
#define DECODE_TYPE_MP3 0x1002

#define INVALID_FRAME -1
#define RIFF_HEADER_SIZE 8
#define WAVEFMT_HEADER_SIZE 12
#define WAVEFMT_MIN_SIZE 14
#define WAVEFMT_AT3PLUS_MIN_SIZE 44
#define CODEC_BUFFER_SIZE 65


typedef struct {
	VIRTUAL_FILE *handle;
	unsigned long *codecBuffer;
	u8 *dataBuffer;
	u32 sample_per_frame;
	u32 data_start_init;

	u16 at3_type;
	u16 at3_data_align;
	u16 at3_channel_mode;
	u8 at3_at3plus_flagdata[2];
	u32 at3_data_size;
	u8 at3_getEDRAM;
	u32 at3_channels;
	u32 at3_samplerate;
} AT3_INFO;

typedef struct {
	VIRTUAL_FILE *handle;
	unsigned long *codecBuffer;
	unsigned char dataBuffer[MP3_BUFFER_SIZE] __attribute__((aligned(64)));
	u32 sample_per_frame;
	u32 data_start_init;

	u32 channels;
	u32 samplerate;
	u32 data_start;
	u8 getEDRAM;
} MP3_INFO;


static int samplerates[4][3] = {
	{11025, 12000, 8000},
	{0, 0, 0},
	{22050, 24000, 16000},
	{44100, 48000, 32000}
};

static int bitrates[] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320};
static int bitrates_v2[] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160};

static int osl_at3Inited = 0, osl_mp3Inited = 0;


SceUID LoadStartAudioModule(char *modname, int partition) {
	SceKernelLMOption option;
	SceUID modid;

	memset(&option, 0, sizeof(option));
	option.size = sizeof(option);
	option.mpidtext = partition;
	option.mpiddata = partition;
	option.position = 0;
	option.access = 1;

	modid = sceKernelLoadModule(modname, 0, &option);
	if (modid < 0) {
		return modid;
	}

	return sceKernelStartModule(modid, 0, NULL, NULL, NULL);
}

void initME() {
	if (sceKernelDevkitVersion() == 0x01050001) {
		LoadStartAudioModule("flash0:/kd/me_for_vsh.prx", PSP_MEMORY_PARTITION_KERNEL);
		LoadStartAudioModule("flash0:/kd/audiocodec.prx", PSP_MEMORY_PARTITION_KERNEL);
	} else {
		sceUtilityLoadAvModule(PSP_AV_MODULE_AVCODEC);
	}
}


int GetID3TagSize(char *fname) {
	SceUID fd;
	char header[10];
	int size = 0;

	fd = sceIoOpen(fname, PSP_O_RDONLY, 0777);
	if (fd < 0) {
		return 0;
	}

	sceIoRead(fd, header, sizeof(header));
	sceIoClose(fd);

	if (!strncmp(header, "ea3", 3) || !strncmp(header, "EA3", 3) || !strncmp(header, "ID3", 3)) {
		size = header[6];
		size = (size << 7) | header[7];
		size = (size << 7) | header[8];
		size = (size << 7) | header[9];
		size += 10;
		if (header[5] & 0x10) {
			size += 10;
		}
	}
	return size;
}

int SeekNextFrameMP3(VIRTUAL_FILE *fd) {
	int offset = 0;
	unsigned char buf[1024];
	unsigned char *pBuffer;
	int size = 0;
	int i;

	VirtualFileSeek(fd, 0, PSP_SEEK_CUR);
	offset = VirtualFileTell(fd);
	VirtualFileRead(buf, sizeof(buf), 1, fd);

	if (!strncmp((char *)buf, "ID3", 3) || !strncmp((char *)buf, "ea3", 3)) {
		size = buf[6];
		size = (size << 7) | buf[7];
		size = (size << 7) | buf[8];
		size = (size << 7) | buf[9];
		size += 10;
		if (buf[5] & 0x10) {
			size += 10;
		}
	}

	VirtualFileSeek(fd, offset, PSP_SEEK_SET);

	while (1) {
		VirtualFileSeek(fd, 0, PSP_SEEK_CUR);
		offset = VirtualFileTell(fd);
		size = VirtualFileRead(buf, sizeof(buf), 1, fd);
		if (size <= 2) return INVALID_FRAME;

		if (!strncmp((char *)buf, "EA3", 3)) {
			VirtualFileSeek(fd, (buf[4] << 8) + buf[5], PSP_SEEK_CUR);
			continue;
		}

		pBuffer = buf;
		for (i = 0; i < size; i++) {
			if ((pBuffer[i] == 0xff) && ((pBuffer[i + 1] & 0xE0) == 0xE0)) {
				offset += i;
				VirtualFileSeek(fd, offset, PSP_SEEK_SET);
				return offset;
			}
		}
		VirtualFileSeek(fd, -2, PSP_SEEK_CUR);
	}
}


static int osl_at3Init() {
	if (!osl_at3Inited) {
		initME();
		osl_at3Inited = 1;
	}
	return 0;
}

static int osl_mp3Init() {
	if (!osl_mp3Inited) {
		initME();
		osl_mp3Inited = 1;
	}
	return 0;
}


static void osl_mp3DestroyInfo(MP3_INFO *info) {
	if (info) {
		if (info->codecBuffer) {
			free(info->codecBuffer);
		}
		if (info->handle) {
			VirtualFileClose(info->handle);
		}
		if (info->getEDRAM) {
			sceAudiocodecReleaseEDRAM(info->codecBuffer);
		}
		free(info);
	}
}

static MP3_INFO *osl_mp3CreateInfo() {
	MP3_INFO *info = (MP3_INFO *)malloc(sizeof(MP3_INFO));
	if (!info) return NULL;

	memset(info, 0, sizeof(MP3_INFO));
	info->codecBuffer = memalign(64, CODEC_BUFFER_SIZE * sizeof(unsigned long));
	if (!info->codecBuffer) {
		osl_mp3DestroyInfo(info);
		return NULL;
	}
	memset(info->codecBuffer, 0, CODEC_BUFFER_SIZE * sizeof(unsigned long));
	return info;
}

static void osl_at3DestroyInfo(AT3_INFO *info) {
	if (info) {
		osl_mp3DestroyInfo((MP3_INFO *)info);
	}
}

static AT3_INFO *osl_at3CreateInfo() {
	AT3_INFO *info = (AT3_INFO *)malloc(sizeof(AT3_INFO));
	if (!info) return NULL;

	memset(info, 0, sizeof(AT3_INFO));
	info->codecBuffer = memalign(64, CODEC_BUFFER_SIZE * sizeof(unsigned long));
	if (!info->codecBuffer) {
		osl_at3DestroyInfo(info);
		return NULL;
	}
	memset(info->codecBuffer, 0, CODEC_BUFFER_SIZE * sizeof(unsigned long));
	return info;
}


static int osl_mp3Load(const char *fileName, MP3_INFO *info) {
	info->handle = VirtualFileOpen((void *)fileName, 0, VF_AUTO, VF_O_READ);
	if (!info->handle) return 0;

	info->channels = 2;
	info->samplerate = 44100;
	info->sample_per_frame = SAMPLE_PER_FRAME_MP3;

	info->data_start_init = GetID3TagSize((char*)fileName);
	VirtualFileSeek(info->handle, info->data_start_init, PSP_SEEK_SET);
	info->data_start_init = VirtualFileTell(info->handle);

	if (sceAudiocodecCheckNeedMem(info->codecBuffer, 0x1002) >= 0) {
		if (sceAudiocodecGetEDRAM(info->codecBuffer, 0x1002) >= 0) {
			info->getEDRAM = 1;
			if (sceAudiocodecInit(info->codecBuffer, 0x1002) >= 0)
				return 1;
		}
	}
	return 0;
}

static int osl_at3Load(const char *fileName, AT3_INFO *info) {
	info->handle = VirtualFileOpen((void *)fileName, 0, VF_AUTO, VF_O_READ);
	if (!info->handle) return 0;

	info->data_start_init = GetID3TagSize((char*)fileName);
	VirtualFileSeek(info->handle, info->data_start_init, PSP_SEEK_SET);

	u32 riff_header[2];
	if (VirtualFileRead(riff_header, RIFF_HEADER_SIZE, 1, info->handle) != RIFF_HEADER_SIZE)
		return 0;

	if (riff_header[0] != 0x46464952)
		return 0;

	u32 wavefmt_header[3];
	if (VirtualFileRead(wavefmt_header, WAVEFMT_HEADER_SIZE, 1, info->handle) != WAVEFMT_HEADER_SIZE)
		return 0;

	if (wavefmt_header[0] != 0x45564157 || wavefmt_header[1] != 0x20746D66)
		return 0;

	if (wavefmt_header[2] < WAVEFMT_MIN_SIZE)
		return 0;

	u8 *wavefmt_data = (u8 *)malloc(wavefmt_header[2]);
	if (!wavefmt_data) return 0;

	if (VirtualFileRead(wavefmt_data, wavefmt_header[2], 1, info->handle) != wavefmt_header[2]) {
		free(wavefmt_data);
		return 0;
	}

	info->at3_type = *((u16 *)wavefmt_data);
	info->at3_channels = *((u16 *)(wavefmt_data + 2));
	info->at3_samplerate = *((u32 *)(wavefmt_data + 4));
	info->at3_data_align = *((u16 *)(wavefmt_data + 12));

	if (info->at3_type == TYPE_ATRAC3PLUS) {
		if (wavefmt_header[2] < WAVEFMT_AT3PLUS_MIN_SIZE) {
			free(wavefmt_data);
			return 0;
		}

		info->at3_at3plus_flagdata[0] = wavefmt_data[42];
		info->at3_at3plus_flagdata[1] = wavefmt_data[43];
	}

	free(wavefmt_data);

	u32 data_header[2];
	if (VirtualFileRead(data_header, RIFF_HEADER_SIZE, 1, info->handle) != RIFF_HEADER_SIZE)
		return 0;

	while (data_header[0] != 0x61746164) {
		VirtualFileSeek(info->handle, data_header[1], PSP_SEEK_CUR);
		if (VirtualFileRead(data_header, RIFF_HEADER_SIZE, 1, info->handle) != RIFF_HEADER_SIZE)
			return 0;
	}

	info->data_start_init = VirtualFileTell(info->handle);
	info->at3_data_size = data_header[1];

	if (info->at3_data_align == 0)
		return 0;

	if (info->at3_data_size % info->at3_data_align != 0)
		return 0;

	if (info->at3_type == TYPE_ATRAC3) {
		info->at3_channel_mode = 0x0;
		if (info->at3_data_align == AUDIO_ALIGN_ATRAC3)
			info->at3_channel_mode = 0x1;

		info->sample_per_frame = SAMPLE_PER_FRAME_ATRAC3;
		info->dataBuffer = (u8 *)memalign(64, ATRAC3_BUFFER_SIZE);
		if (!info->dataBuffer) return 0;

		info->codecBuffer[26] = 0x20;
		if (sceAudiocodecCheckNeedMem(info->codecBuffer, 0x1001) < 0) return 0;
		if (sceAudiocodecGetEDRAM(info->codecBuffer, 0x1001) < 0) return 0;

		info->at3_getEDRAM = 1;
		info->codecBuffer[10] = 4;
		info->codecBuffer[44] = 2;
		if (info->at3_data_align == AUDIO_ALIGN_ATRAC3PLUS)
			info->codecBuffer[10] = 6;
		if (sceAudiocodecInit(info->codecBuffer, 0x1001) < 0) return 0;
		return 1;
	} else if (info->at3_type == TYPE_ATRAC3PLUS) {
		info->sample_per_frame = SAMPLE_PER_FRAME_ATRAC3PLUS;
		int temp_size = info->at3_data_align + ATRAC3PLUS_HEADER_SIZE;
		int mod_64 = temp_size & 0x3f;
		if (mod_64 != 0) temp_size += 64 - mod_64;

		info->dataBuffer = (u8 *)memalign(64, temp_size);
		if (!info->dataBuffer) return 0;

		info->codecBuffer[5] = 0x1;
		info->codecBuffer[10] = info->at3_at3plus_flagdata[1];
		info->codecBuffer[10] = (info->codecBuffer[10] << 8) | info->at3_at3plus_flagdata[0];
		info->codecBuffer[12] = 0x1;
		info->codecBuffer[14] = 0x1;
		if (sceAudiocodecCheckNeedMem(info->codecBuffer, 0x1000) < 0) return 0;
		if (sceAudiocodecGetEDRAM(info->codecBuffer, 0x1000) < 0) return 0;

		info->at3_getEDRAM = 1;
		if (sceAudiocodecInit(info->codecBuffer, 0x1000) < 0) return 0;
		return 1;
	}

	return 0;
}


void oslAudioCallback_StopSound_ME(OSL_SOUND *s) {
	if (!s || !s->data) {
		return;
	}

	MP3_INFO *info = (MP3_INFO *)s->data;

	if (info->handle) {
		info->data_start = info->data_start_init;
		VirtualFileSeek(info->handle, info->data_start, PSP_SEEK_SET);
	}
}

void oslAudioCallback_PlaySound_ME(OSL_SOUND *s) {
	oslAudioCallback_StopSound_ME(s);
}

int oslAudioCallback_AudioCallback_MP3(unsigned int i, void* buf, unsigned int length) {
	int eof = 0;
	MP3_INFO *info = (MP3_INFO*)osl_audioVoices[i].data;

	if (!info || !info->handle) {
		return 0;
	}

	unsigned long decode_type = DECODE_TYPE_MP3;
	unsigned char mp3_header_buf[MP3_HEADER_SIZE];

	info->data_start = SeekNextFrameMP3(info->handle);
	if (info->data_start == INVALID_FRAME) {
		eof = 1;
		goto end;
	}

start:
	if (VirtualFileRead(mp3_header_buf, MP3_HEADER_SIZE, 1, info->handle) != MP3_HEADER_SIZE) {
		eof = 1;
		goto end;
	}

	int mp3_header = (mp3_header_buf[0] << 24) | (mp3_header_buf[1] << 16) |
	                 (mp3_header_buf[2] << 8)  | mp3_header_buf[3];

	int bitrate = (mp3_header & 0xf000) >> 12;
	int padding = (mp3_header & 0x200) >> 9;
	int version = (mp3_header & 0x180000) >> 19;
	int samplerate_index = (mp3_header & 0xC00) >> 10;

	if ((bitrate > 14) || (version == 1) || (samplerate_index == 0) || (bitrate == 0)) {
		info->data_start = SeekNextFrameMP3(info->handle);
		if (info->data_start == INVALID_FRAME) {
			eof = 1;
			goto end;
		}
		goto start;
	}

	int samplerate = samplerates[version][samplerate_index];
	int frame_size;

	if (version == MPEG1_VERSION) {
		info->sample_per_frame = SAMPLE_PER_FRAME_MP3;
		frame_size = 144000 * bitrates[bitrate] / samplerate + padding;
	} else {
		info->sample_per_frame = 576;
		frame_size = 72000 * bitrates_v2[bitrate] / samplerate + padding;
	}

	VirtualFileSeek(info->handle, info->data_start, PSP_SEEK_SET);

	if (VirtualFileRead(info->dataBuffer, frame_size, 1, info->handle) != frame_size) {
		eof = 1;
		goto end;
	}

	info->data_start += frame_size;

	info->codecBuffer[7] = info->codecBuffer[10] = frame_size;
	info->codecBuffer[9] = info->sample_per_frame * 4;

	info->codecBuffer[6] = (unsigned long)info->dataBuffer;
	info->codecBuffer[8] = (unsigned long)buf;

	int res = sceAudiocodecDecode(info->codecBuffer, decode_type);
	if (res < 0) {
		info->data_start = SeekNextFrameMP3(info->handle);
		if (info->data_start == INVALID_FRAME) {
			eof = 1;
			goto end;
		}
		goto start;
	}

end:
	return eof ? 0 : 1;
}

VIRTUAL_FILE **oslAudioCallback_ReactiveSound_ME(OSL_SOUND *s, VIRTUAL_FILE *f) {
	if (!s || !s->data) {
		return NULL;
	}

	MP3_INFO *info = (MP3_INFO *)s->data;
	return &info->handle;
}

VIRTUAL_FILE *oslAudioCallback_StandBy_ME(OSL_SOUND *s) {
	if (!s || !s->data) {
		return NULL;
	}

	MP3_INFO *info = (MP3_INFO *)s->data;
	return info->handle;
}

void oslAudioCallback_DeleteSound_ME(OSL_SOUND *s) {
	if (s && s->data) {
		osl_mp3DestroyInfo((MP3_INFO *)s->data);
		s->data = NULL;
	}
}

int oslAudioCallback_AudioCallback_AT3(unsigned int i, void* buf, unsigned int length) {
	AT3_INFO *info = (AT3_INFO*)osl_audioVoices[i].data;
	int eof = 0;

	if (!info || !info->handle || !info->dataBuffer) {
		return 0;
	}

	unsigned long decode_type;

	if (info->at3_type == TYPE_ATRAC3) {
		memset(info->dataBuffer, 0, ATRAC3_BUFFER_SIZE);

		if (VirtualFileRead(info->dataBuffer, info->at3_data_align, 1, info->handle) != info->at3_data_align) {
			eof = 1;
			goto end;
		}

		if (info->at3_channel_mode) {
			memcpy(info->dataBuffer + info->at3_data_align, info->dataBuffer, info->at3_data_align);
		}

		decode_type = ATRAC3_DECODE_TYPE;
	}
	else {
		memset(info->dataBuffer, 0, info->at3_data_align + ATRAC3PLUS_HEADER_SIZE);
		info->dataBuffer[0] = ATRAC3PLUS_HEADER_0;
		info->dataBuffer[1] = ATRAC3PLUS_HEADER_1;
		info->dataBuffer[2] = info->at3_at3plus_flagdata[0];
		info->dataBuffer[3] = info->at3_at3plus_flagdata[1];

		if (VirtualFileRead(info->dataBuffer + ATRAC3PLUS_HEADER_SIZE, info->at3_data_align, 1, info->handle) != info->at3_data_align) {
			eof = 1;
			goto end;
		}

		decode_type = ATRAC3PLUS_DECODE_TYPE;
	}

	info->codecBuffer[6] = (unsigned long)info->dataBuffer;
	info->codecBuffer[8] = (unsigned long)buf;

	int res = sceAudiocodecDecode(info->codecBuffer, decode_type);
	if (res < 0) {
		eof = 1;
	}

end:
	return eof ? 0 : 1;
}


static void soundInit(const char *filename, OSL_SOUND *s, MP3_INFO *info) {
	if (!s || !info || !filename) {
		return;
	}

	s->data = (void *)info;

	s->endCallback = NULL;
	s->volumeLeft = s->volumeRight = OSL_VOLUME_MAX;
	s->format = 0;
	s->mono = 0;
	s->divider = OSL_FMT_44K;
	s->isStreamed = 1;
	s->numSamples = info->sample_per_frame;

	if (s->isStreamed) {
		strncpy(s->filename, filename, sizeof(s->filename) - 1);
		s->filename[sizeof(s->filename) - 1] = '\0';

		s->suspendNumber = osl_suspendNumber;
	}

	s->playSound = oslAudioCallback_PlaySound_ME;
	s->stopSound = oslAudioCallback_StopSound_ME;
	s->standBySound = oslAudioCallback_StandBy_ME;
	s->reactiveSound = oslAudioCallback_ReactiveSound_ME;
	s->deleteSound = oslAudioCallback_DeleteSound_ME;
}

OSL_SOUND *oslLoadSoundFileMP3(const char *filename, int stream) {
	OSL_SOUND *s = NULL;
	MP3_INFO *info = NULL;
	int success = 0;

	if (stream & OSL_FMT_STREAM) {
		s = (OSL_SOUND *)malloc(sizeof(OSL_SOUND));
		if (s) {
			memset(s, 0, sizeof(OSL_SOUND));

			info = osl_mp3CreateInfo();
			if (info) {
				if (osl_mp3Load(filename, info)) {
					soundInit(filename, s, info);
					s->audioCallback = oslAudioCallback_AudioCallback_MP3;
					success = 1;
				} else {
					osl_mp3DestroyInfo(info);
					info = NULL;
				}
			}
		}

		if (!success) {
			if (s) {
				free(s);
			}
			s = NULL;
		}
	}

	if (!s) {
		oslHandleLoadNoFailError(filename);
	}

	return s;
}

OSL_SOUND *oslLoadSoundFileAT3(const char *filename, int stream) {
	OSL_SOUND *s = NULL;
	AT3_INFO *info = NULL;
	int success = 0;

	if (stream & OSL_FMT_STREAM) {
		s = (OSL_SOUND *)malloc(sizeof(OSL_SOUND));
		if (s) {
			memset(s, 0, sizeof(OSL_SOUND));

			info = osl_at3CreateInfo();
			if (info) {
				if (osl_at3Load(filename, info)) {
					soundInit(filename, s, (MP3_INFO *)info);
					s->audioCallback = oslAudioCallback_AudioCallback_AT3;
					success = 1;
				} else {
					osl_at3DestroyInfo(info);
					info = NULL;
				}
			}
		}

		if (!success) {
			if (s) {
				free(s);
			}
			s = NULL;
		}
	}

	if (!s) {
		oslHandleLoadNoFailError(filename);
	}

	return s;
}

void oslInitAudioME(int formats) {
	if (formats & OSL_FMT_AT3) {
		osl_at3Init();
	}

	if (formats & OSL_FMT_MP3) {
		osl_mp3Init();
	}
}