#include <stdio.h>
#include <X11/Xlib.h>
int main() {
    Display* d = XOpenDisplay(NULL);
    if (!d) { printf("X acilamadi\n"); return 1; }
    Window focus = 0; int revert = 0;
    XGetInputFocus(d, &focus, &revert);
    Window rret, cret; int rx, ry, wx, wy; unsigned mask;
    XQueryPointer(d, DefaultRootWindow(d), &rret, &cret, &rx, &ry, &wx, &wy, &mask);
    printf("focus=0x%lx revert=%d  isaretci=(%d,%d) alti=0x%lx\n", focus, revert, rx, ry, cret);
    XCloseDisplay(d); return 0;
}
