#ifndef BROWSER_H
#define BROWSER_H

#ifdef __cplusplus
extern "C" {
#endif


#define OSL_BROWSER_ERROR_MEMORY -1

#define OSL_BROWSER_ERROR_INIT -2

int oslBrowserInit(char *url, char *downloadDir, int browserMemory, unsigned int displaymode, unsigned int options, unsigned int interfacemode, unsigned int connectmode);

void oslDrawBrowser();

int oslGetBrowserStatus();

void oslEndBrowser();

int oslBrowserIsActive();


#ifdef __cplusplus
}
#endif

#endif
