
#ifndef _OSL_BGM_H_
#define _OSL_BGM_H_

#ifdef __cplusplus
extern "C" {
#endif

#pragma pack(push, 1)
typedef struct {
	char strVersion[11];

	unsigned char padding;

	int format;

	int sampleRate;

	unsigned char nbChannels;

	unsigned char reserved[32];
} BGM_FORMAT_HEADER;
#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif
