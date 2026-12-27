/* xwinlist.c — X11 pencere envanteri (kökten derinlemesine dolaş).
 * Çıktı satırı: "0x<id> <w>x<h>+<x>+<y> MAP=<1|0> name=<pencere adı>"
 * Sürücüler "MAP" içeren satırları sayar ve "name=" sonrasını pencere adı olarak okur.
 * Not: VM/Wine hedef izlemede görünür pencerelerin adları (VMProtect, Confirmation,
 * çıktı exe'nin konsol penceresi) bu envanterden okunur — SS/OCR YOK.
 * Derleme: gcc -O2 xwinlist.c -o xwinlist -lX11
 * Kullanım: DISPLAY=:95 ./xwinlist */
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

static int depth = 0;

static void walk(Display* d, Window w) {
    char* name = NULL;
    XTextProperty tp;
    XWindowAttributes wa;
    if (!XGetWindowAttributes(d, w, &wa)) return;
    if (XGetWMName(d, w, &tp) && tp.value) {
        name = (char*)tp.value;   /* basit kullanım: bayt dizisi */
    }
    if (!name) { XFetchName(d, w, &name); }
    printf("0x%lx %ux%u+%d+%d MAP=%d name=%s\n",
           w, wa.width, wa.height, wa.x, wa.y,
           wa.map_state == IsViewable ? 1 : 0,
           name ? name : "");
    if (name) XFree(name);
    (void)depth;
    Window rret, pret; Window* children = NULL; unsigned n = 0;
    if (XQueryTree(d, w, &rret, &pret, &children, &n)) {
        for (unsigned i = 0; i < n; i++) walk(d, children[i]);
        if (children) XFree(children);
    }
}

int main(void) {
    Display* d = XOpenDisplay(NULL);
    if (!d) { fprintf(stderr, "X acilamadi (DISPLAY dogru mu?)\n"); return 1; }
    walk(d, DefaultRootWindow(d));
    XCloseDisplay(d);
    return 0;
}
