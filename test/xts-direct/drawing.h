#ifndef X11WASM_XTS_DRAWING_H
#define X11WASM_XTS_DRAWING_H

#include "visual.h"
#include "pixels.h"
#include "fonts.h"

XImage *savimage(Display *, Drawable);
Status compsavimage(Display *, Drawable, XImage *);
const char *capstylename(int);
const char *linestylename(int);
const char *joinstylename(int);
void setwidth(Display *, GC, unsigned int);
void setlinestyle(Display *, GC, int);
void setjoinstyle(Display *, GC, int);
void setcapstyle(Display *, GC, int);
int Errnum;
Window crechild(Display *, Window, struct area *);
Status checktile(Display *, Drawable, struct area *, int, int, Pixmap);

static int checkclear(Display *display, Drawable drawable)
{
    return checkarea(display, drawable, NULL, W_BG, W_BG, CHECK_IN);
}
Pixmap badpixm(Display *);
Pixmap maketile(Display *, Drawable);
Colormap makecolmap(Display *, Visual *, int);
void pattern(Display *, Drawable);
int checkpattern(Display *, Drawable, struct area *);

static const char *gcfunctionname(int function) {
    static const char *const names[] = {
        "GXclear", "GXand", "GXandReverse", "GXcopy", "GXandInverted", "GXnoop",
        "GXxor", "GXor", "GXnor", "GXequiv", "GXinvert", "GXorReverse",
        "GXcopyInverted", "GXorInverted", "GXnand", "GXset"
    };
    return function >= GXclear && function <= GXset ? names[function] : "unknown";
}

static void gcflush(Display *display, GC gc) {
    XFlushGC(display, gc);
}

static void dset(Display *display, Drawable drawable, unsigned long pixel) {
    unsigned int width, height;
    getsize(display, drawable, &width, &height);
    XGCValues values = {0};
    values.foreground = pixel;
    GC gc = XCreateGC(display, drawable, GCForeground, &values);
    XFillRectangle(display, drawable, gc, 0, 0, width, height);
    XFreeGC(display, gc);
}

static void dclear(Display *display, Drawable drawable) {
    dset(display, drawable, W_BG);
}

static unsigned long getpixel(Display *display, Drawable drawable, int x, int y) {
    XImage *image = XGetImage(display, drawable, x, y, 1, 1, AllPlanes, ZPixmap);
    if (!image) {
        delete("Cannot read pixel at (%d,%d)", x, y);
        return 0;
    }
    unsigned long pixel = XGetPixel(image, 0, 0);
    XDestroyImage(image);
    return pixel;
}

static int checkpixel(Display *display, Drawable drawable, int x, int y, unsigned long expected) {
    unsigned long actual = getpixel(display, drawable, x, y);
    if (actual != expected)
        report("Pixel at (%d,%d) is %#lx, expected %#lx", x, y, actual, expected);
    return actual == expected;
}

/* XTS aN.dat stores one or more row-major reference images. Dimensions
 * are decimal; pixel values and run lengths are hexadecimal. Each visual
 * repeats the same sequence of comparisons. */
static int drawing_verify_image(Display *display, Drawable drawable, struct area *area,
                                int latitude, const char *name, int tp) {
    static FILE *reference;
    static int previous_visual;
    if (!reference || previous_visual != visualIndex) {
        if (reference) fclose(reference);
        char path[128];
        snprintf(path, sizeof(path), "/xts/%s/a%d.dat", name, tp);
        reference = fopen(path, "r");
        if (!reference) {
            delete("Cannot open XTS reference %s", path);
            return False;
        }
        previous_visual = visualIndex;
    }

    char line[128];
    int width, height, depth;
    do {
        if (!fgets(line, sizeof(line), reference)) {
            delete("Missing reference image for %s-%d", name, tp);
            return False;
        }
    } while (line[0] == '!');
    if (sscanf(line, "%d %d %d", &width, &height, &depth) != 3 ||
        width <= 0 || height <= 0 || depth < 1 || depth > 32) {
        delete("Invalid reference image header for %s-%d", name, tp);
        return False;
    }
    XImage *image = area ? XGetImage(display, drawable, area->x, area->y,
                                     area->width, area->height, AllPlanes, ZPixmap)
                         : drawing_image(display, drawable);
    if (!image || image->width != width || image->height != height) {
        if (image) XDestroyImage(image);
        report("Drawable dimensions differ from %s-%d reference", name, tp);
        return False;
    }
    if (image->depth < depth) depth = image->depth;
    unsigned long mask = depth == 32 ? 0xffffffffUL : (1UL << depth) - 1;
    unsigned long pixels = (unsigned long)width * height;
    unsigned long index = 0;
    unsigned long mismatches = 0;
    while (index < pixels) {
        unsigned long count = 1, expected;
        if (!fgets(line, sizeof(line), reference) ||
            (strchr(line, ',') ? sscanf(line, "%lx,%lx", &count, &expected) != 2
                               : sscanf(line, "%lx", &expected) != 1) ||
            !count || count > pixels - index) {
            delete("Invalid pixel run in %s-%d reference at pixel %lu", name, tp, index);
            XDestroyImage(image);
            return False;
        }
        for (; count; --count, ++index) {
            int x = index % width, y = index / width;
            unsigned long actual = XGetPixel(image, x, y) & mask;
            if (actual != (expected & mask)) {
                if (!mismatches)
                    report("%s-%d pixel at (%d,%d) is %#lx, expected %#lx",
                           name, tp, x, y, actual, expected & mask);
                ++mismatches;
            }
        }
    }
    XDestroyImage(image);
    if (!mismatches) return True;
    report("%lu of %lu pixels differ", mismatches, pixels);
    /* Upstream verimage returns a value distinct from True and False for
     * fewer than vlite mismatches; PIXCHECKLITE records a TET warning. */
    return latitude > 0 && mismatches < (unsigned long)latitude ? 193 : False;
}

#define verifyimage(dpy, draw, area, latitude) \
    drawing_verify_image((dpy), (draw), (area), (latitude), TestName, tet_thistest)

static int checkimgstruct(XImage *image, unsigned int depth, unsigned int width,
                          unsigned int height, int format) {
    if (image && image->depth == depth && image->width == width &&
        image->height == height && image->format == format) return True;
    report("Unexpected XImage depth, dimensions or format");
    return False;
}

static void setfuncpixel(Display *display, Drawable drawable, int *xp, int *yp) {
    XImage *image = drawing_image(display, drawable);
    *xp = *yp = -1;
    if (image) {
        for (int y = 0; y < image->height && *xp == -1; ++y) {
            for (int x = 0; x < image->width; ++x) {
                if (XGetPixel(image, x, y) == W_FG) {
                    *xp = x;
                    *yp = y;
                    break;
                }
            }
        }
        XDestroyImage(image);
    }
    if (*xp == -1) delete("Could not find a drawn pixel");
}

static void dsetimg(XImage *image, unsigned long pixel) {
    for (int y = 0; y < image->height; ++y)
        for (int x = 0; x < image->width; ++x)
            XPutPixel(image, x, y, pixel);
}

static XImage *makeimg(Display *display, XVisualInfo *visual, int format) {
    unsigned int depth = format == XYBitmap ? 1 : visual->depth;
    XImage *image = XCreateImage(display, visual->visual, depth, format, 0, NULL,
                                 I_STDWIDTH, I_STDHEIGHT, BitmapPad(display), 0);
    if (image) {
        size_t planes = format == XYPixmap ? depth : 1;
        image->data = calloc(planes * image->height, image->bytes_per_line);
        if (image->data) {
            dsetimg(image, W_BG);
            return image;
        }
        XDestroyImage(image);
    }
    delete("Cannot allocate test image");
    return NULL;
}

static int bitcount(unsigned long value) {
    int count = 0;
    for (; value; value &= value - 1) ++count;
    return count;
}

#endif
