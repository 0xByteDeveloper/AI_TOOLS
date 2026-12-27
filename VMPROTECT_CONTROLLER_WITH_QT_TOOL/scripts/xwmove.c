// xwmove.c — pencereyi Qt'nin inandigi konuma tasi (WM yok)
// Kullanim: xwmove <window-id> <x> <y> <w> <h>
#include <stdio.h>
#include <stdlib.h>
#include <X11/Xlib.h>
int main(int argc, char **argv) {
    if (argc < 6) { fprintf(stderr, "kullanim: %s <id> <x> <y> <w> <h>\n", argv[0]); return 2; }
    Display *d = XOpenDisplay(NULL);
    if (!d) { fprintf(stderr, "X acilamadi\n"); return 1; }
    Window w = (Window)strtoul(argv[1], NULL, 0);
    int x = atoi(argv[2]), y = atoi(argv[3]);
    unsigned int wdt = atoi(argv[4]), hgt = atoi(argv[5]);
    XMoveResizeWindow(d, w, x, y, wdt, hgt);
    XRaiseWindow(d, w);
    XSync(d, False);
    printf("OK 0x%lx -> %dx%d+%d+%d\n", w, wdt, hgt, x, y);
    XCloseDisplay(d);
    return 0;
}
