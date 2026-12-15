#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include "catalog.h"
#include "font.h"
#include "logo.h"

PSP_MODULE_INFO("Nexus PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(1024);

/* PSP pixels are ABGR. Draw to uncached VRAM so writes reach the display. */
#define RGB(r,g,b) (0xff000000u | (r) | ((g)<<8) | ((b)<<16))
#define WHITE RGB(242,248,255)
#define MUTED RGB(150,180,205)
#define ACCENT RGB(91,219,255)
#define PANEL RGB(12,33,57)
#define PANEL2 RGB(18,48,76)
#define EDGE RGB(47,88,119)
#define STRIDE 512
static volatile unsigned int *const vram = (volatile unsigned int *)0x44000000;

static int exit_callback(int a, int b, void *p) { (void)a; (void)b; (void)p; sceKernelExitGame(); return 0; }
static int callback_thread(SceSize args, void *argp) {
    int cb; (void)args; (void)argp;
    cb = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    if (cb >= 0) sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB(); return 0;
}
static void setup_callbacks(void) {
    int th = sceKernelCreateThread("callback_thread", callback_thread, 0x11, 0xfa0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
}
static void rect(int x, int y, int w, int h, unsigned int c) {
    int xx, yy;
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > 480) w = 480 - x; if (y + h > 272) h = 272 - y;
    for (yy = y; yy < y+h; ++yy) for (xx = x; xx < x+w; ++xx) vram[yy*STRIDE+xx] = c;
}
static void text(int x, int y, const char *s, unsigned int color, int scale, int maxwidth) {
    int row, col, sx, sy, start = x;
    while (*s && x + 7 * scale <= start + maxwidth) {
        unsigned char ch = (unsigned char)*s++;
        if (ch < 32 || ch > 126) ch = '?';
        for (row=0; row<10; ++row) for (col=0; col<7; ++col)
            if (font_bits[ch-32][row] & (1 << (6-col)))
                for (sy=0; sy<scale; ++sy) for (sx=0; sx<scale; ++sx) {
                    int px=x+col*scale+sx, py=y+row*scale+sy;
                    if (px>=0 && px<480 && py>=0 && py<272) vram[py*STRIDE+px]=color;
                }
        x += 7*scale;
    }
}
static void logo(int x, int y) {
    int xx, yy;
    for (yy=0; yy<40; ++yy) for (xx=0; xx<72; ++xx) {
        unsigned short p = logo_pixels[yy*2*144+xx*2];
        int r=(p&31)*255/31, g=((p>>5)&63)*255/63, b=((p>>11)&31)*255/31;
        vram[(y+yy)*STRIDE+x+xx] = RGB(r,g,b);
    }
}
static int visible(int index, int category) { return category == 5 || items[index].category == category; }
static int count_items(int category) {
    int i,n=0; if (category>=6) return 0;
    for (i=0;i<item_count;++i) if (visible(i,category)) ++n;
    return n;
}
static const CatalogItem *item_at(int category, int selected) {
    int i;
    if (category >= 6 || selected < 0) return NULL;
    for (i=0;i<item_count;++i) if (visible(i,category) && selected--==0) return &items[i];
    return NULL;
}
static void backdrop(void) {
    int y, x;
    for (y=0;y<272;++y) {
        unsigned int c=RGB(4+y/45,13+y/18,29+y/9);
        for (x=0;x<480;++x) vram[y*STRIDE+x]=c;
    }
    /* Quiet horizontal ribbons evoke the PSP without sacrificing readability. */
    for (x=0;x<480;++x) {
        int yy=210 + ((x-240)*(x-240))/9000;
        rect(x,yy,1,1,RGB(24,73,110));
        rect(x,yy+12,1,1,RGB(20,60,94));
    }
}
static void cover(int x, int y, int w, int h, int category) {
    static const unsigned int colors[] = {0xff9e5e1b,0xffb4833c,0xffa57927,0xffa35149,0xff8e6e43};
    char label[4];
    unsigned int c=colors[(category >= 0 && category < 5) ? category : 0];
    rect(x,y,w,h,c); rect(x+3,y+3,w-6,h-6,PANEL);
    rect(x+8,y+10,w-16,2,c);
    snprintf(label,sizeof(label),"%02d",category+1);
    text(x+8,y+h/2-4,label,ACCENT,2,w-12);
    text(x+8,y+h-15,"DEMO",MUTED,1,w-12);
}
static void draw(int category, int selected, int details) {
    const CatalogItem *item=item_at(category,selected);
    int i,n=count_items(category); char buf[64];
    backdrop();
    rect(0,0,480,46,RGB(3,11,22)); logo(10,3);
    text(94,9,"NEXUS PSP",WHITE,2,180);
    text(95,30,"SEU UNIVERSO PSP, EM UM SO LUGAR",MUTED,1,280);
    text(403,17,"OFFLINE",ACCENT,1,70);
    rect(0,46,480,1,EDGE);
    text(15,54,"<",ACCENT,2,14);
    text(36,57,categories[category],WHITE,1,230);
    snprintf(buf,sizeof(buf),"%d / %d",category+1,category_count);
    text(411,57,buf,MUTED,1,55); text(458,54,">",ACCENT,2,14);
    rect(15,72,450,1,EDGE);
    if (details && item) {
        cover(18,86,101,118,item->category);
        text(135,88,"DETALHES  /  EXEMPLO FICTICIO",ACCENT,1,320);
        text(135,107,item->title,WHITE,2,330);
        text(135,135,item->description,MUTED,1,330);
        snprintf(buf,sizeof(buf),"Autor: %s  |  Versao: %s",item->author,item->version);
        text(135,154,buf,WHITE,1,330);
        rect(135,180,322,25,PANEL2);
        text(144,188,"DOWNLOAD E CAPAS: EM DESENVOLVIMENTO",ACCENT,1,305);
        text(19,220,"Este item e apenas uma demonstracao visual.",MUTED,1,440);
        text(18,252,"O  VOLTAR",WHITE,1,150);
    } else {
        text(18,80,category>=6?"EM DESENVOLVIMENTO":"EXPLORAR CATALOGO",ACCENT,1,260);
        if (n==0) {
            rect(18,101,444,108,PANEL);
            text(33,121,category==6?"Seus favoritos aparecerao aqui.":"Sua biblioteca aparecera aqui.",WHITE,1,410);
            text(33,144,"Esta funcao ainda nao esta disponivel.",MUTED,1,410);
            text(33,163,"Nenhum dado e salvo nesta versao.",MUTED,1,410);
        } else {
            int first = selected >= 5 ? selected-4 : 0;
            for (i=first;i<n && i<first+5;++i) {
                const CatalogItem *entry=item_at(category,i); int y=98+(i-first)*24;
                rect(18,y,227,21,i==selected?PANEL2:PANEL);
                if (i==selected) rect(18,y,3,21,ACCENT);
                text(28,y+5,entry->title,i==selected?WHITE:MUTED,1,195);
                if (i==selected) text(228,y+5,">",ACCENT,1,7);
            }
            rect(257,98,205,120,PANEL);
            if (item) {
                cover(268,108,55,72,item->category);
                text(334,110,"FICTICIO",ACCENT,1,116);
                text(334,128,item->title,WHITE,1,119);
                text(334,151,"SEM DOWNLOAD",MUTED,1,119);
                text(268,193,"X  VER DETALHES",WHITE,1,175);
            }
        }
        text(18,229,"Catalogo ficticio  |  Online e downloads pendentes",MUTED,1,440);
        rect(0,244,480,1,EDGE);
        text(18,252,"ESQ/DIR CATEGORIA",WHITE,1,130);
        text(165,252,"CIMA/BAIXO ITEM",WHITE,1,120);
        text(317,252,"X DETALHES",WHITE,1,105);
    }
}
int main(void) {
    SceCtrlData pad; unsigned int previous=0,pressed;
    int category=0,selected=0,details=0,dirty=1;
    setup_callbacks();
    sceDisplaySetMode(0,480,272);
    sceDisplaySetFrameBuf((void *)0x04000000,STRIDE,PSP_DISPLAY_PIXEL_FORMAT_8888,PSP_DISPLAY_SETBUF_IMMEDIATE);
    sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    while (1) {
        if (dirty) { draw(category,selected,details); dirty=0; }
        sceDisplayWaitVblankStart(); sceCtrlPeekBufferPositive(&pad,1);
        pressed=pad.Buttons & ~previous; previous=pad.Buttons;
        if (details) { if (pressed & PSP_CTRL_CIRCLE) { details=0; dirty=1; } }
        else if (pressed & PSP_CTRL_LEFT) { category=(category+category_count-1)%category_count; selected=0; dirty=1; }
        else if (pressed & PSP_CTRL_RIGHT) { category=(category+1)%category_count; selected=0; dirty=1; }
        else if ((pressed & PSP_CTRL_UP) && selected>0) { --selected; dirty=1; }
        else if ((pressed & PSP_CTRL_DOWN) && selected+1<count_items(category)) { ++selected; dirty=1; }
        else if ((pressed & PSP_CTRL_CROSS) && count_items(category)>0) { details=1; dirty=1; }
    }
    return 0;
}
