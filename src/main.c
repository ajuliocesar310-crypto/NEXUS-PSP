#include <pspkernel.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include "catalog.h"
#include "font.h"
#include "logo.h"
#include "update.h"

PSP_MODULE_INFO("Nexus PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(4096);

/* PSP pixels are ABGR. Draw to uncached VRAM so writes reach the display. */
#define RGB(r,g,b) (0xff000000u | (r) | ((g)<<8) | ((b)<<16))
#define WHITE RGB(242,247,253)
#define MUTED RGB(164,187,209)
#define ACCENT RGB(103,218,255)
#define PANEL RGB(24,41,65)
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
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 480) w = 480 - x;
    if (y + h > 272) h = 272 - y;
    for (yy = y; yy < y+h; ++yy) for (xx = x; xx < x+w; ++xx) vram[yy*STRIDE+xx] = c;
}
/* Glyphs are 4-bit alpha masks, blended against the actual background. */
static void blend_pixel(int x, int y, unsigned int color, int alpha) {
    unsigned int bg, r, g, b;
    if (x<0 || x>=480 || y<0 || y>=272 || !alpha) return;
    bg=vram[y*STRIDE+x];
    r=((color&255)*alpha+(bg&255)*(15-alpha)+7)/15;
    g=(((color>>8)&255)*alpha+((bg>>8)&255)*(15-alpha)+7)/15;
    b=(((color>>16)&255)*alpha+((bg>>16)&255)*(15-alpha)+7)/15;
    vram[y*STRIDE+x]=RGB(r,g,b);
}
/* Accept UTF-8 characters in Latin-1; unsupported characters use '?'. */
static unsigned int next_char(const char **str) {
    const unsigned char *s=(const unsigned char *)*str;
    unsigned int c=*s++;
    if (c>=0xc2 && c<=0xc3 && (*s&0xc0)==0x80) { c=((c&31)<<6)|(*s++&63); }
    else if (c>=128) { while ((*s&0xc0)==0x80) ++s; c='?'; }
    *str=(const char *)s;
    return (c>=32 && c<=255)?c:'?';
}
static int text_width(const char *s, int large) {
    int w=0;
    while (*s) { unsigned int c=next_char(&s)-32; w+=large?large_advance[c]:regular_advance[c]; }
    return w;
}
static void text(int x, int y, const char *s, unsigned int color, int large, int maxwidth) {
    int row,col,start=x, width=large?19:13, height=large?23:16;
    while (*s) {
        unsigned int c=next_char(&s)-32;
        int advance=large?large_advance[c]:regular_advance[c];
        const unsigned char *glyph=large?large_glyphs[c]:regular_glyphs[c];
        if (x+advance > start+maxwidth) break;
        for (row=0;row<height;++row) for (col=0;col<width && x+col<start+maxwidth;++col)
            blend_pixel(x+col,y+row,color,glyph[row*width+col]);
        x+=advance;
    }
}
static void logo(int x, int y) {
    int xx,yy;
    for (yy=0;yy<40;++yy) for (xx=0;xx<72;++xx) {
        unsigned short p=logo_pixels[yy*72+xx];
        vram[(y+yy)*STRIDE+x+xx]=RGB((p&31)*255/31,((p>>5)&63)*255/63,((p>>11)&31)*255/31);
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
    if (category>=6 || selected<0) return NULL;
    for (i=0;i<item_count;++i) if (visible(i,category) && selected--==0) return &items[i];
    return NULL;
}
static void background(void) {
    int y;
    for (y=0;y<272;++y) rect(0,y,480,1,RGB(5,22+y/50,49+y/20));
}
static void header(void) {
    rect(0,0,480,46,RGB(3,11,23)); logo(6,3);
    text(87,4,"Nexus PSP",WHITE,1,150);
    text(88,27,"Seu universo PSP, em um só lugar.",MUTED,0,260);
    {
        UpdateState state=update_state();
        char label[40],ver[16];
        if (state==UPDATE_CHECKING) snprintf(label,sizeof(label),"Buscando atualização...");
        else if (state==UPDATE_CURRENT) snprintf(label,sizeof(label),"Versão atualizada");
        else if (state==UPDATE_AVAILABLE) {
            update_version_text(ver,sizeof(ver));
            snprintf(label,sizeof(label),"Atualização: %s",ver);
        } else snprintf(label,sizeof(label),"Sem consulta online");
        text(315,12,label,state==UPDATE_AVAILABLE?ACCENT:MUTED,0,160);
    }
    rect(0,45,480,1,RGB(35,89,130));
}
static void sidebar(int category) {
    static const char *const labels[]={"Jogos homebrew","Demos","Aplicativos","Emuladores","Ferramentas","Novidades","Favoritos","Biblioteca"};
    int i;
    rect(0,46,131,198,RGB(4,17,35));
    text(12,52,"CATEGORIAS",MUTED,0,112);
    for (i=0;i<8;++i) {
        int y=72+i*20;
        if (i==category) { rect(0,y,131,19,RGB(22,67,103)); rect(0,y,3,19,ACCENT); }
        text(12,y+1,labels[i],i==category?WHITE:MUTED,0,115);
    }
}
/* Stylised placeholders, not actual game artwork. */
static void artwork(int x, int y, int w, int h, int category) {
    int yy,xx,k=category%5;
    static const int base[5][3]={{20,92,136},{40,73,133},{32,100,117},{68,69,124},{27,91,128}};
    for (yy=0; yy<h; ++yy) {
        int r=base[k][0]+yy/5, g=base[k][1]+yy/6, b=base[k][2]+yy/5;
        rect(x,y+yy,w,1,RGB(r,g,b));
    }
    /* Abstract lines distinguish samples without implying licensed cover art. */
    for (xx=0;xx<w;++xx) {
        int curve=(xx*xx)/(w*2+1);
        int line=y+h-20-curve+(k*3);
        rect(x+xx,line,1,2,RGB(86,181,213));
        rect(x+xx,line+9,1,1,RGB(63,144,180));
    }
    rect(x+7,y+7,69,17,RGB(6,27,49));
    text(x+12,y+7,"EXEMPLO",WHITE,0,62);
    text(x+8,y+h-23,"NEXUS",WHITE,1,w-12);
}
/* Split a short title at a word boundary, preserving UTF-8 byte sequences. */
static void card_title(int x,int y,const char *title,int width) {
    char first[80],second[80]; const char *space=title; int best=0;
    size_t n=strlen(title);
    if (text_width(title,0)<=width) { text(x,y,title,WHITE,0,width); return; }
    while ((space=strchr(space,' '))!=NULL) {
        int len=(int)(space-title);
        if (len>0 && len<(int)sizeof(first)) {
            memcpy(first,title,len); first[len]=0;
            if (text_width(first,0)<=width) best=len;
        }
        ++space;
    }
    if (!best) { text(x,y,title,WHITE,0,width); return; }
    memcpy(first,title,best); first[best]=0;
    snprintf(second,sizeof(second),"%s",title+best+1);
    (void)n;
    text(x,y,first,WHITE,0,width); text(x,y+15,second,WHITE,0,width);
}
static void card(int x,int y,const CatalogItem *item,int selected) {
    if (selected) rect(x-2,y-2,106,142,ACCENT);
    rect(x,y,102,138,PANEL);
    artwork(x,y,102,72,item->category);
    card_title(x+7,y+76,item->title,88);
    text(x+7,y+111,"Fictício",MUTED,0,88);
    rect(x,y+127,102,11,RGB(34,57,80));
    /* The visible label is information, not a working purchase button. */
}
static void details(const CatalogItem *item) {
    char info[96];
    text(17,54,"Detalhes do conteúdo",WHITE,1,330);
    artwork(18,86,127,113,item->category);
    text(162,85,"CONTEÚDO FICTÍCIO",ACCENT,0,300);
    text(162,104,item->title,WHITE,1,300);
    text(162,135,item->description,MUTED,0,300);
    snprintf(info,sizeof(info),"Autor: %s   |   Versão: %s",item->author,item->version);
    text(162,158,info,WHITE,0,300);
    rect(162,185,300,31,RGB(24,50,76));
    text(171,191,"Downloads ainda não disponíveis",MUTED,0,285);
    text(18,224,"A arte é ilustrativa. Nenhum jogo está incluído.",MUTED,0,445);
}
static void draw(int category,int selected,int detail) {
    const CatalogItem *item=item_at(category,selected); int n=count_items(category),i;
    char count[64];
    background(); header();
    if (detail && item) details(item);
    else {
        int first=(selected/3)*3;
        sidebar(category);
        text(144,50,categories[category],WHITE,1,325);
        if (n) {
            snprintf(count,sizeof(count),"%d-%d de %d exemplos  |  sem downloads",first+1,first+3<n?first+3:n,n);
            text(145,76,count,MUTED,0,320);
            for (i=first;i<n && i<first+3;++i) card(145+(i-first)*107,97,item_at(category,i),i==selected);
        } else {
            rect(144,94,320,123,PANEL);
            text(157,108,category==6?"Seus favoritos":"Sua biblioteca",WHITE,1,290);
            text(157,142,"Esta função ainda não está disponível.",MUTED,0,290);
            text(157,162,"Nenhum conteúdo salvo por enquanto.",MUTED,0,290);
        }
    }
    rect(0,244,480,28,RGB(3,12,24));
    if (detail) text(15,249,"O  Voltar para a loja",WHITE,0,440);
    else {
        text(10,249,"Cima/Baixo: categorias",WHITE,0,145);
        text(165,249,"Esq/Dir: itens",WHITE,0,100);
        text(285,249,"X: detalhes",WHITE,0,100);
    }
}
int main(void) {
    SceCtrlData pad; unsigned int previous=0,pressed;
    int category=5,selected=0,detail=0,dirty=1;
    UpdateState last_update=UPDATE_CHECKING;
    setup_callbacks();
    sceDisplaySetMode(0,480,272);
    sceDisplaySetFrameBuf((void *)0x04000000,STRIDE,PSP_DISPLAY_PIXEL_FORMAT_8888,PSP_DISPLAY_SETBUF_IMMEDIATE);
    sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    update_start();
    while (1) {
        UpdateState current_update=update_state();
        if (current_update!=last_update) { last_update=current_update; dirty=1; }
        if (dirty) { draw(category,selected,detail); dirty=0; }
        sceDisplayWaitVblankStart(); sceCtrlPeekBufferPositive(&pad,1);
        pressed=pad.Buttons & ~previous; previous=pad.Buttons;
        if (detail) { if (pressed & PSP_CTRL_CIRCLE) { detail=0; dirty=1; } }
        else if (pressed & PSP_CTRL_UP) { category=(category+category_count-1)%category_count; selected=0; dirty=1; }
        else if (pressed & PSP_CTRL_DOWN) { category=(category+1)%category_count; selected=0; dirty=1; }
        else if ((pressed & PSP_CTRL_LEFT) && selected>0) { --selected; dirty=1; }
        else if ((pressed & PSP_CTRL_RIGHT) && selected+1<count_items(category)) { ++selected; dirty=1; }
        else if ((pressed & PSP_CTRL_CROSS) && count_items(category)>0) { detail=1; dirty=1; }
    }
    return 0;
}
