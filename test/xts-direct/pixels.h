#ifndef X11WASM_XTS_PIXELS_H
#define X11WASM_XTS_PIXELS_H

#define CHECK_IN 1
#define CHECK_OUT 2
#define CHECK_ALL (CHECK_IN | CHECK_OUT)
#define CHECK_DIFFER 4

static XImage *drawing_image(Display *display, Drawable drawable) {
    unsigned int width, height;
    getsize(display, drawable, &width, &height);
    return XGetImage(display, drawable, 0, 0, width, height, AllPlanes, ZPixmap);
}

static int checkimg(XImage *image, struct area *area, unsigned long foreground,
                    unsigned long background, int flags) {
    if (!image) {
        delete("Cannot read image");
        return False;
    }
    if (!flags) flags = CHECK_ALL;
    int checked = 0;
    for (int y = 0; y < image->height; ++y) {
        for (int x = 0; x < image->width; ++x) {
            int inside = !area || (x >= area->x && y >= area->y &&
                (unsigned)(x - area->x) < area->width && (unsigned)(y - area->y) < area->height);
            if (!(flags & (inside ? CHECK_IN : CHECK_OUT))) continue;
            unsigned long expected = inside ? foreground : background;
            unsigned long actual = XGetPixel(image, x, y);
            if (actual != expected) {
                if (!(flags & CHECK_DIFFER))
                    report("Pixel at (%d,%d) is %#lx, expected %#lx", x, y, actual, expected);
                return False;
            }
            ++checked;
        }
    }
    if (!checked) delete("Empty pixel comparison");
    return checked != 0;
}

static int checkarea(Display *display, Drawable drawable, struct area *area,
                     unsigned long foreground, unsigned long background, int flags) {
    XImage *image = drawing_image(display, drawable);
    int result = checkimg(image, area, foreground, background, flags);
    if (image) XDestroyImage(image);
    return result;
}

#endif
