#ifndef NET_H
#define NET_H

#include <sys/select.h>
#include <pspnet_apctl.h>


#define OSL_APCTL_STATE_DISCONNECTED  PSP_NET_APCTL_STATE_DISCONNECTED
#define OSL_APCTL_STATE_SCANNING      PSP_NET_APCTL_STATE_SCANNING
#define OSL_APCTL_STATE_JOINING       PSP_NET_APCTL_STATE_JOINING
#define OSL_APCTL_STATE_GETTING_IP    PSP_NET_APCTL_STATE_GETTING_IP
#define OSL_APCTL_STATE_GOT_IP        PSP_NET_APCTL_STATE_GOT_IP
#define OSL_APCTL_STATE_EAP_AUTH      PSP_NET_APCTL_STATE_EAP_AUTH
#define OSL_APCTL_STATE_KEY_EXCHANGE  PSP_NET_APCTL_STATE_KEY_EXCHANGE

#define OSL_NET_ERROR_NET               -1
#define OSL_NET_ERROR_INET              -2
#define OSL_NET_ERROR_RESOLVER  -3
#define OSL_NET_ERROR_APCTL             -4
#define OSL_NET_ERROR_SSL               -5
#define OSL_NET_ERROR_HTTP              -6
#define OSL_NET_ERROR_HTTPS             -7
#define OSL_NET_ERROR_CERT              -8
#define OSL_NET_ERROR_COOKIE    -9

#define OSL_ERR_APCTL_GETINFO   -10
#define OSL_ERR_APCTL_CONNECT   -11
#define OSL_ERR_APCTL_TIMEOUT   -12
#define OSL_ERR_APCTL_GETSTATE  -13

#define OSL_ERR_RESOLVER_CREATE         -14
#define OSL_ERR_RESOLVER_RESOLVING      -15

#define OSL_ERR_WLAN_OFF                -16
#define OSL_USER_ABORTED            -17

#define OSL_ERR_HTTP_INIT           -18
#define OSL_ERR_HTTP_TEMPLATE       -19
#define OSL_ERR_HTTP_TIMEOUT        -20
#define OSL_ERR_HTTP_CONNECT        -21
#define OSL_ERR_HTTP_REQUEST        -22
#define OSL_ERR_HTTP_GENERIC        -23

#define OSL_MAX_NET_CONFIGS             20

struct oslNetConfig {
	char name[128];
	char IP[128];
};

#define OSL_RESOLVER_RETRY              4

int oslIsWlanPowerOn();

int oslIsWlanConnected();

int oslGetNetConfigs(struct oslNetConfig *result);

int oslIsNetActive();

int oslNetInit();

int oslNetTerm();

int oslGetIPaddress(char *IPaddress);

int oslConnectToAP(int config, int timeout, int (*apctlCallback)(int state));

int oslDisconnectFromAP();

int oslGetAPState();

int oslResolveAddress(char *address, char *resolvedIP);

int oslNetGetFile(const char *url, const char *filepath);

int oslNetPostForm(const char *url, char *data, char *response, unsigned int responsesize);

int oslNetSocketCreate(void);

int oslNetSocketAccept(int socket);

int oslNetSocketBind(int socket, unsigned short port);

int oslNetSocketListen(int socket, unsigned int maxconn);

int oslNetSocketConnect(int socket, char *ip, unsigned short port);

int oslNetSocketSend(int socket, const void *data, int length);

int oslNetSocketReceive(int socket, void *data, int length);

void oslNetSocketClose(int socket);

void oslNetSocketSetClear(fd_set *set);

void oslNetSocketSetAdd(int socket, fd_set *set);

void oslNetSocketSetRemove(int socket, fd_set *set);

int oslNetSocketSetIsMember(int socket, fd_set *set);

int oslNetSocketSetSelect(unsigned int maxsockets, fd_set *set);


#endif
