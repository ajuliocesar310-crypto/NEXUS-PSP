#include <pspkernel.h>
#include <psputility.h>
#include <psputility_modules.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <curl/curl.h>
#include <stdio.h>
#include <string.h>
#include "update.h"
#include "version.h"

/* Public, informational metadata. It does not authorize or perform installation. */
#define VERSION_URL "https://raw.githubusercontent.com/ajuliocesar310-crypto/NEXUS-PSP/refs/heads/arena/1be69006-nexus-psp/update/latest.txt"
#define CA_PATH "ms0:/PSP/GAME/NEXUSPSP/ca-bundle.pem"
static volatile UpdateState state=UPDATE_CHECKING;
static NexusVersion remote_version;
typedef struct { char data[32]; size_t used; } Response;
static size_t receive_data(char *data, size_t size, size_t count, void *user) {
    Response *response=(Response *)user;
    size_t total;
    if (size && count>sizeof(response->data)/size) return 0;
    total=size*count;
    if (total>sizeof(response->data)-response->used) return 0;
    memcpy(response->data+response->used,data,total);
    response->used+=total;
    return total;
}
static void finish(UpdateState result) { __sync_synchronize(); state=result; }
UpdateState update_state(void) { UpdateState s=state; __sync_synchronize(); return s; }
void update_version_text(char *buffer, unsigned int size) {
    if (!buffer || !size) return;
    if (update_state()==UPDATE_AVAILABLE)
        snprintf(buffer,size,"%u.%u.%u",remote_version.major,remote_version.minor,remote_version.patch);
    else buffer[0]=0;
}
static int check_thread(SceSize args, void *argp) {
    static const int modules[]={PSP_MODULE_NET_COMMON,PSP_MODULE_NET_INET};
    int loaded[2]={0}, net=0,inet=0,ap=0,connected=0,curl_init=0;
    int i,rc,ap_state=0;
    long status=0;
    CURL *curl=NULL;
    Response body={{0},0}; NexusVersion local,remote; UpdateState result=UPDATE_ERROR;
    (void)args; (void)argp;
    for (i=0;i<2;++i) {
        rc=sceUtilityLoadModule(modules[i]);
        if (rc==0) loaded[i]=1;
        else if ((unsigned int)rc != (unsigned int)SCE_ERROR_MODULE_ALREADY_LOADED) goto done;
    }
    if (sceNetInit(128*1024,0x2a,4096,0x2a,4096)<0) goto done;
    net=1;
    if (sceNetInetInit()<0) goto done;
    inet=1;
    if (sceNetApctlInit(0x1800,0x30)<0) goto done;
    ap=1;
    if (sceNetApctlConnect(1)<0) goto done;
    connected=1;
    for (i=0;i<150;++i) {
        if (sceNetApctlGetState(&ap_state)<0) goto done;
        if (ap_state==PSP_NET_APCTL_STATE_GOT_IP) break;
        sceKernelDelayThread(100000);
    }
    if (ap_state!=PSP_NET_APCTL_STATE_GOT_IP) goto done;
    if (curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK) goto done;
    curl_init=1;
    curl=curl_easy_init(); if (!curl) goto done;
#define SETOPT(option,value) do { if (curl_easy_setopt(curl,(option),(value))!=CURLE_OK) goto done; } while (0)
    SETOPT(CURLOPT_URL,VERSION_URL);
    SETOPT(CURLOPT_USERAGENT,"NexusPSP/0.4.0");
    SETOPT(CURLOPT_CAINFO,CA_PATH);
    SETOPT(CURLOPT_SSL_VERIFYPEER,1L);
    SETOPT(CURLOPT_SSL_VERIFYHOST,2L);
    SETOPT(CURLOPT_SSLVERSION,(long)CURL_SSLVERSION_TLSv1_2);
    SETOPT(CURLOPT_FOLLOWLOCATION,0L);
    SETOPT(CURLOPT_CONNECTTIMEOUT,8L);
    SETOPT(CURLOPT_TIMEOUT,15L);
    SETOPT(CURLOPT_WRITEFUNCTION,receive_data);
    SETOPT(CURLOPT_WRITEDATA,&body);
#undef SETOPT
    if (curl_easy_perform(curl)!=CURLE_OK || curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status)!=CURLE_OK || status!=200) goto done;
    if (!version_parse(body.data,body.used,&remote) || !version_parse(NEXUS_VERSION,strlen(NEXUS_VERSION),&local)) goto done;
    if (version_compare(remote,local)>0) { remote_version=remote; result=UPDATE_AVAILABLE; }
    else result=UPDATE_CURRENT;
done:
    if (curl) curl_easy_cleanup(curl);
    if (curl_init) curl_global_cleanup();
    if (connected) sceNetApctlDisconnect();
    if (ap) sceNetApctlTerm();
    if (inet) sceNetInetTerm();
    if (net) sceNetTerm();
    for (i=1;i>=0;--i) if (loaded[i]) sceUtilityUnloadModule(modules[i]);
    finish(result); return 0;
}
void update_start(void) {
    int th=sceKernelCreateThread("update_check",check_thread,0x20,0x10000,0,NULL);
    if (th<0) { finish(UPDATE_ERROR); return; }
    if (sceKernelStartThread(th,0,NULL)<0) { sceKernelDeleteThread(th); finish(UPDATE_ERROR); }
}
