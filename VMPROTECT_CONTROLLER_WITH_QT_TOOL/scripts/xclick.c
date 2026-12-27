/* xclick.c — dogrudan XTEST tiklama (ajandan bagimsiz; libXtst dlopen) */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <dlfcn.h>
#include <X11/Xlib.h>
typedef int (*FN_fakeBtn)(Display*, unsigned int, int, unsigned long);
int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "kullanim: xclick X Y [button]\n"); return 1; }
    int x = atoi(argv[1]), y = atoi(argv[2]);
    int btn = argc > 3 ? atoi(argv[3]) : 1;
    Display* d = XOpenDisplay(NULL);
    if (!d) { fprintf(stderr, "X acilamadi\n"); return 1; }
    void* xtst = dlopen("libXtst.so.6", RTLD_NOW);
    if (!xtst) xtst = dlopen("libXtst.so", RTLD_NOW);
    if (!xtst) xtst = dlopen("/home/z/my-project/toolchain/xlibs/libXtst.so.6", RTLD_NOW);
    if (!xtst) { fprintf(stderr, "libXtst yok: %s\n", dlerror()); return 2; }
    FN_fakeBtn fb = (FN_fakeBtn)dlsym(xtst, "XTestFakeButtonEvent");
    if (!fb) { fprintf(stderr, "XTestFakeButtonEvent yok\n"); return 3; }
    XWarpPointer(d, None, DefaultRootWindow(d), 0, 0, 0, 0, x, y);
    XFlush(d); XSync(d, False);
    usleep(60000);
    fb(d, btn, 1, 0L); XFlush(d); usleep(70000);
    fb(d, btn, 0, 0L); XFlush(d); XSync(d, False);
    printf("tiklama (%d,%d) dugme %d gonderildi\n", x, y, btn);
    XCloseDisplay(d);
    return 0;
}
