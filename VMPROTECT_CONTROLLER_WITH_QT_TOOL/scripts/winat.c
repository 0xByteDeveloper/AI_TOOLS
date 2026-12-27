/* winat.c — verilen ekran koordinatında imleci dolaştırıp altındaki pencereyi
 * ve pencere ağacını yazdır (tıkmanın nereye gittiğini tespit için). */
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

static void printTree(Display* d, Window w, int depth) {
    while (depth--) printf("  ");
    char* name = NULL;
    XFetchName(d, w, &name);
    XWindowAttributes wa;
    XGetWindowAttributes(d, w, &wa);
    printf("0x%lx %dx%d+%d+%d map=%s name=%s\n", w, wa.width, wa.height,
           wa.x, wa.y, wa.map_state == IsViewable ? "VIEW" : "unmap",
           name ? name : "");
    if (name) XFree(name);
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "kullanim: winat X Y\n"); return 1; }
    int x = atoi(argv[1]), y = atoi(argv[2]);
    Display* d = XOpenDisplay(NULL);
    if (!d) { fprintf(stderr, "XOpenDisplay failed\n"); return 1; }
    Window root = DefaultRootWindow(d);
    XWarpPointer(d, None, root, 0, 0, 0, 0, x, y);
    XFlush(d);
    XSync(d, False);
    /* altındaki pencereyi sorgula */
    Window rret, cret;
    int rx, ry, wx, wy; unsigned int mask;
    if (!XQueryPointer(d, root, &rret, &cret, &rx, &ry, &wx, &wy, &mask)) {
        printf("XQueryPointer basarisiz\n"); return 2;
    }
    printf("isaretci (%d,%d) alti pencere: 0x%lx (koordinatlar window-goreli %d,%d)\n",
           x, y, cret, wx, wy);
    /* kokten o pencereye zinciri bas */
    Window r2, parent = cret, *children; unsigned n;
    Window chain[32]; int cn = 0;
    chain[cn++] = parent;
    while (1) {
        if (!XQueryTree(d, parent, &r2, &parent, &children, &n)) break;
        if (children) XFree(children);
        if (parent == None || parent == root) break;
        if (cn < 32) chain[cn++] = parent; else break;
    }
    for (int i = cn - 1; i >= 0; i--) printTree(d, chain[i], cn - 1 - i);
    XCloseDisplay(d);
    return 0;
}
