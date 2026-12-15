#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include "catalog.h"

PSP_MODULE_INFO("Nexus PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER);
PSP_HEAP_SIZE_KB(1024);

#define WHITE 0xffffffff
#define CYAN 0xffffd76b
#define DIM 0xffb8a890
#define BG 0xff361408

static int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    sceKernelExitGame();
    return 0;
}
static int callback_thread(SceSize args, void *argp) {
    int cb;
    (void)args; (void)argp;
    cb = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}
static void setup_callbacks(void) {
    int th = sceKernelCreateThread("callback_thread", callback_thread, 0x11, 0xfa0, 0, NULL);
    if (th >= 0) sceKernelStartThread(th, 0, NULL);
}
static void line(int x, int y, unsigned int color, const char *text) {
    pspDebugScreenSetTextColor(color);
    pspDebugScreenSetXY(x, y);
    pspDebugScreenPrintf("%s", text);
}
static int visible(int index, int category) {
    return category == 5 || items[index].category == category;
}
static int count_items(int category) {
    int i, n = 0;
    if (category >= 6) return 0;
    for (i = 0; i < item_count; ++i) if (visible(i, category)) ++n;
    return n;
}
static const CatalogItem *item_at(int category, int selected) {
    int i;
    for (i = 0; i < item_count; ++i) {
        if (visible(i, category) && selected-- == 0) return &items[i];
    }
    return NULL;
}
static void draw(int category, int selected, int details) {
    int i, row = 0;
    const CatalogItem *item = item_at(category, selected);
    char buf[80];
    pspDebugScreenSetBackColor(BG);
    pspDebugScreenClear();
    line(2, 1, CYAN, "N E X U S  P S P");
    line(2, 2, WHITE, "Seu universo PSP, em um so lugar.");
    line(2, 4, DIM, "----------------------------------------------------------");
    snprintf(buf, sizeof(buf), "< %s >   %d / %d", categories[category], category + 1, category_count);
    line(2, 6, CYAN, buf);
    if (details && item) {
        line(4, 9, WHITE, item->title);
        line(4, 11, DIM, item->description);
        snprintf(buf, sizeof(buf), "Autor: %s    Versao: %s", item->author, item->version);
        line(4, 13, WHITE, buf);
        line(4, 16, CYAN, "CONTEUDO FICTICIO - nao disponivel para download");
        line(4, 18, DIM, "Capas e downloads: pendentes.");
        line(2, 29, WHITE, "O Voltar");
    } else {
        if (category >= 6) {
            line(4, 10, DIM, "Funcao pendente; nenhum dado salvo.");
        } else {
            for (i = 0; i < item_count; ++i) {
                if (!visible(i, category)) continue;
                snprintf(buf, sizeof(buf), "%s  %s", row == selected ? ">" : " ", items[i].title);
                line(4, 9 + row * 2, row == selected ? WHITE : DIM, buf);
                ++row;
            }
            line(4, 23, DIM, "Catalogo de demonstracao: itens ficticios.");
        }
        line(2, 27, DIM, "Online, downloads e configuracoes: pendentes.");
        line(2, 29, WHITE, "Esq/Dir Categoria  Cima/Baixo Item  X Detalhes");
    }
}
int main(void) {
    SceCtrlData pad;
    unsigned int previous = 0, pressed;
    int category = 0, selected = 0, details = 0, dirty = 1;
    setup_callbacks();
    pspDebugScreenInit();
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    while (1) {
        if (dirty) { draw(category, selected, details); dirty = 0; }
        sceDisplayWaitVblankStart();
        sceCtrlPeekBufferPositive(&pad, 1);
        pressed = pad.Buttons & ~previous;
        previous = pad.Buttons;
        if (details) {
            if (pressed & PSP_CTRL_CIRCLE) { details = 0; dirty = 1; }
        } else if (pressed & PSP_CTRL_LEFT) {
            category = (category + category_count - 1) % category_count; selected = 0; dirty = 1;
        } else if (pressed & PSP_CTRL_RIGHT) {
            category = (category + 1) % category_count; selected = 0; dirty = 1;
        } else if ((pressed & PSP_CTRL_UP) && selected > 0) {
            --selected; dirty = 1;
        } else if ((pressed & PSP_CTRL_DOWN) && selected + 1 < count_items(category)) {
            ++selected; dirty = 1;
        } else if ((pressed & PSP_CTRL_CROSS) && count_items(category) > 0) {
            details = 1; dirty = 1;
        }
    }
    return 0;
}
