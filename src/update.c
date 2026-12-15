#include <pspkernel.h>
#include <psputility.h>
#include <psputility_modules.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <psphttp.h>
#include <pspssl.h>
#include <stdio.h>
#include <string.h>
#include "update.h"
#include "version.h"

/* Public metadata only. It does not authorize or perform installation. */
#define VERSION_URL "https://raw.githubusercontent.com/ajuliocesar310-crypto/NEXUS-PSP/refs/heads/arena/1be69006-nexus-psp/update/latest.txt"
static volatile UpdateState state=UPDATE_CHECKING;
static NexusVersion remote_version;
static void finish(UpdateState result) { __sync_synchronize(); state=result; }
UpdateState update_state(void) { UpdateState s=state; __sync_synchronize(); return s; }
void update_version_text(char *buffer, unsigned int size) {
    if (!buffer || !size) return;
    if (update_state()==UPDATE_AVAILABLE)
        snprintf(buffer,size,"%u.%u.%u",remote_version.major,remote_version.minor,remote_version.patch);
    else buffer[0]=0;
}
static int check_thread(SceSize args, void *argp) {
    static const int modules[]={PSP_MODULE_NET_COMMON,PSP_MODULE_NET_INET,PSP_MODULE_NET_PARSEURI,PSP_MODULE_NET_PARSEHTTP,PSP_MODULE_NET_SSL,PSP_MODULE_NET_HTTP};
    int loaded[6]={0}, net=0,inet=0,ap=0,ssl=0,http=0,https=0,connected=0;
    int t=-1,c=-1,r=-1,i,rc,status,ap_state=0,used=0;
    char body[33], extra; NexusVersion local,remote; UpdateState result=UPDATE_ERROR;
    (void)args; (void)argp;
    for (i=0;i<6;++i) {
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
    /* PPSSPP commonly exposes profile 1. A missing profile is reported as an error. */
    if (sceNetApctlConnect(1)<0) goto done;
    connected=1;
    for (i=0;i<150;++i) {
        if (sceNetApctlGetState(&ap_state)<0) goto done;
        if (ap_state==PSP_NET_APCTL_STATE_GOT_IP) break;
        sceKernelDelayThread(100000);
    }
    if (ap_state!=PSP_NET_APCTL_STATE_GOT_IP) goto done;
    if (sceSslInit(0x28000)<0) goto done;
    ssl=1;
    if (sceHttpInit(40000)<0) goto done;
    http=1;
    if (sceHttpsInit(0,0,0,0)<0) goto done;
    https=1;
    if (sceHttpsLoadDefaultCert(0,0)<0) goto done;
    t=sceHttpCreateTemplate("NexusPSP/0.4.0",1,0); if (t<0) goto done;
    if (sceHttpSetResolveTimeOut(t,5000000)<0 || sceHttpSetResolveRetry(t,0)<0 ||
        sceHttpSetConnectTimeOut(t,5000000)<0 || sceHttpSetSendTimeOut(t,5000000)<0 ||
        sceHttpSetRecvTimeOut(t,5000000)<0 || sceHttpDisableRedirect(t)<0) goto done;
    c=sceHttpCreateConnectionWithURL(t,VERSION_URL,0); if (c<0) goto done;
    r=sceHttpCreateRequestWithURL(c,PSP_HTTP_METHOD_GET,VERSION_URL,0); if (r<0) goto done;
    if (sceHttpSendRequest(r,NULL,0)<0 || sceHttpGetStatusCode(r,&status)<0 || status!=200) goto done;
    while (used<32) {
        rc=sceHttpReadData(r,body+used,32-used);
        if (rc<0) goto done;
        if (rc==0) break;
        used+=rc;
    }
    if (used==32) { rc=sceHttpReadData(r,&extra,1); if (rc!=0) goto done; }
    if (!version_parse(body,(size_t)used,&remote) || !version_parse(NEXUS_VERSION,strlen(NEXUS_VERSION),&local)) goto done;
    if (version_compare(remote,local)>0) { remote_version=remote; result=UPDATE_AVAILABLE; }
    else result=UPDATE_CURRENT;
done:
    if (r>=0) sceHttpDeleteRequest(r);
    if (c>=0) sceHttpDeleteConnection(c);
    if (t>=0) sceHttpDeleteTemplate(t);
    if (https) sceHttpsEnd();
    if (http) sceHttpEnd();
    if (ssl) sceSslEnd();
    if (connected) sceNetApctlDisconnect();
    if (ap) sceNetApctlTerm();
    if (inet) sceNetInetTerm();
    if (net) sceNetTerm();
    for (i=5;i>=0;--i) if (loaded[i]) sceUtilityUnloadModule(modules[i]);
    finish(result); return 0;
}
void update_start(void) {
    int th=sceKernelCreateThread("update_check",check_thread,0x20,0x8000,0,NULL);
    if (th<0) { finish(UPDATE_ERROR); return; }
    if (sceKernelStartThread(th,0,NULL)<0) { sceKernelDeleteThread(th); finish(UPDATE_ERROR); }
}
