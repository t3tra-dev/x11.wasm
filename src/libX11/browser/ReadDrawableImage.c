#include "browser/WindowShape.h"
#include <sys/param.h>
#include <X11/extensions/shapeconst.h>
#include "browser/DrawableImage.h"

int
BrowserGetImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    int border = 0;
    int64_t right = (int64_t)x + width, bottom = (int64_t)y + height;
    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
        int rootX, rootY;
        Display *display = *displayPtr;
        int screen = DefaultScreen(display);
        BrowserWindowRootOffset(drawable, &rootX, &rootY);
        if (!BrowserResourceIsVisible(resourcePtr) ||
                (int64_t)rootX + x < 0 || (int64_t)rootY + y < 0 ||
                rootX + right > DisplayWidth(display, screen) ||
                rootY + bottom > DisplayHeight(display, screen))
            return BrowserBadMatchOrError(displayPtr, drawable, X11_WASM_XREQ_GET_IMAGE);
        border = resourcePtr->borderWidth;
    }
    if (x < -border || y < -border || right > (int64_t)resourcePtr->width + border ||
            bottom > (int64_t)resourcePtr->height + border)
        return BrowserBadMatchOrError(displayPtr, drawable, X11_WASM_XREQ_GET_IMAGE);
    return 1;
}

static unsigned int
BrowserXYPixmapDepthForPlaneMask(
    unsigned int drawableDepth,
    unsigned long planeMask)
{
    unsigned long depthMask = BrowserDepthPlaneMask(drawableDepth);
    unsigned long effectiveMask = planeMask & depthMask;
    unsigned int planeCount = 0;

    if ((planeMask == AllPlanes) || (effectiveMask == depthMask)) {
	return drawableDepth;
    }
    while (effectiveMask != 0UL) {
	if (effectiveMask & 1UL) {
	    planeCount++;
	}
	effectiveMask >>= 1;
    }
    return planeCount;
}

static unsigned long
BrowserXYPixmapPixelForPlaneMask(
    unsigned long pixel,
    unsigned int drawableDepth,
    unsigned long planeMask)
{
    unsigned long depthMask = BrowserDepthPlaneMask(drawableDepth);
    unsigned long effectiveMask = planeMask & depthMask;
    unsigned long packedPixel = 0UL;
    unsigned long targetBit = 1UL;
    unsigned int plane;

    if ((planeMask == AllPlanes) || (effectiveMask == depthMask)) {
	return pixel & depthMask;
    }
    for (plane = 0; plane < drawableDepth; plane++) {
	unsigned long sourceBit = 1UL << plane;

	if ((effectiveMask & sourceBit) == 0UL) {
	    continue;
	}
	if (pixel & sourceBit) {
	    packedPixel |= targetBit;
	}
	targetBit <<= 1;
    }
    return packedPixel;
}

/* The DOM canvas holds the interior; the X window border is a separate drawable area. */

static void
BrowserReadWindowBorder(Display *display, X11WasmResource *window, XImage *image, int x, int y)
{
    Region clip = BrowserClientShape(window, ShapeClip);
    Region bounding = BrowserClientShape(window, ShapeBounding);
    if (!clip && x >= 0 && y >= 0 && x + image->width <= (int)window->width &&
            y + image->height <= (int)window->height)
        return;
    unsigned long pixel;
    Pixmap tile;
    BrowserResolveWindowBorderStyle(window, NULL, &pixel, &tile);
    X11WasmResource *pixmap = tile ? BrowserFindServerResource(tile) : NULL;
    XImage *pattern = pixmap ? XGetImage(display, tile, 0, 0,
            pixmap->width, pixmap->height, AllPlanes, ZPixmap) : NULL;
    /* The border tile and the background tile share the same origin. */
    long long offsetX = 0, offsetY = 0;
    if (pattern) {
        for (X11WasmResource *p = window; p->parentPtr && !p->hasBackgroundPixel &&
                p->atts.background_pixmap == ParentRelative; p = p->parentPtr) {
            offsetX += (long long)p->x + p->borderWidth;
            offsetY += (long long)p->y + p->borderWidth;
        }
    }
    for (int row = 0; row < image->height; row++) {
        int py = y + row;
        for (int col = 0; col < image->width; col++) {
            int px = x + col;
            if (bounding &&
                    !XPointInRegion(bounding, px, py)) continue;
            if (px >= 0 && px < (int)window->width && py >= 0 && py < (int)window->height &&
                    (!clip || XPointInRegion(clip, px, py)))
                continue;
            if (pattern) {
                int tx = ((px + offsetX) % pattern->width + pattern->width) % pattern->width;
                int ty = ((py + offsetY) % pattern->height + pattern->height) % pattern->height;
                pixel = BrowserImageGetPixel(pattern, tx, ty);
            }
            BrowserImagePutPixel(image, col, row, pixel);
        }
    }
    if (pattern) XDestroyImage(pattern);
}

/* Composite mapped children in X stacking order, clipping at each parent.
 * Browser chrome and CSS transforms are outside the X drawable. */

static void
BrowserReadWindowChildren(Display *display, X11WasmResource *parent,
        XImage *image, int x, int y)
{
    Region parentClip = BrowserClientShape(parent, ShapeClip);
    Region parentBounds = BrowserClientShape(parent, ShapeBounding);
    for (X11WasmResource *child = parent->firstChildPtr; child; child = child->nextSiblingPtr) {
        if (!child->mapped || child->c_class == InputOnly)
            continue;
        int border = child->borderWidth;
        int cx = child->x + border, cy = child->y + border;
        int left = MAX(MAX(x, child->x), 0), top = MAX(MAX(y, child->y), 0);
        int right = MIN(MIN(x + image->width, cx + (int)child->width + border), (int)parent->width);
        int bottom = MIN(MIN(y + image->height, cy + (int)child->height + border), (int)parent->height);
        if (left >= right || top >= bottom)
            continue;

        XImage *part = BrowserReadDrawableImage(display, child, left - cx, top - cy,
                right - left, bottom - top, AllPlanes, ZPixmap);
        if (part) {
            Region childBounds = BrowserClientShape(child, ShapeBounding);
            for (int row = 0; row < part->height; row++) {
                if (!childBounds && !parentClip &&
                        !parentBounds && part->bits_per_pixel == 32 &&
                        image->bits_per_pixel == 32) {
                    memcpy(image->data + (top - y + row) * image->bytes_per_line + (left - x) * 4,
                            part->data + row * part->bytes_per_line, part->width * 4);
                } else {
                    for (int col = 0; col < part->width; col++) {
                        int px = left + col, py = top + row;
                        if ((childBounds &&
                                !XPointInRegion(childBounds, px - cx, py - cy)) ||
                                (parentClip &&
                                !XPointInRegion(parentClip, px, py)) ||
                                (parentBounds &&
                                !XPointInRegion(parentBounds, px, py))) continue;
                        BrowserImagePutPixel(image, px - x, py - y, BrowserImageGetPixel(part, col, row));
                    }
                }
            }
            XDestroyImage(part);
        }
    }
}

XImage *
BrowserReadDrawableImage(Display *display, X11WasmResource *resourcePtr, int x, int y,
        unsigned int width, unsigned int height, unsigned long planeMask, int format)
{
    Drawable drawable = resourcePtr->id;
    XImage *imagePtr;
    unsigned int drawableDepth, imageDepth;
    int dataLength;

    drawableDepth = resourcePtr->depth;
    imageDepth = (format == XYPixmap)
	    ? BrowserXYPixmapDepthForPlaneMask(drawableDepth, planeMask)
	    : drawableDepth;
    imagePtr = XCreateImage(display, resourcePtr->visual,
	    imageDepth, format, 0, NULL, width, height, 32, 0);
    if (imagePtr != NULL) {
	dataLength = BrowserImageStorageLength(imagePtr);
	if (dataLength <= 0) {
	    (void)XDestroyImage(imagePtr);
	    return NULL;
	}
	imagePtr->data = (char *)ckalloc((unsigned int)dataLength);
	memset(imagePtr->data, 0, (unsigned int)dataLength);
	imagePtr->obdata = (XPointer)imagePtr;
	if (format == XYPixmap) {
	    XImage *zImagePtr = BrowserReadDrawableImage(display, resourcePtr, x, y, width, height,
                    AllPlanes, ZPixmap);
	    unsigned int ix, iy;
	    if (zImagePtr == NULL) {
		(void)XDestroyImage(imagePtr);
		return NULL;
	    }
	    for (iy = 0; iy < height; iy++) {
		for (ix = 0; ix < width; ix++) {
		    unsigned long pixel = BrowserImageGetPixel(zImagePtr,
			    (int)ix, (int)iy);

		    (void)BrowserImagePutPixel(imagePtr, (int)ix, (int)iy,
			    BrowserXYPixmapPixelForPlaneMask(pixel, drawableDepth,
				    planeMask));
		}
	    }
	    (void)XDestroyImage(zImagePtr);
	} else {
	    if (!X11WasmJsGetImage(BrowserJsXId(drawable), x, y, width, height,
                    imagePtr->data, dataLength, imagePtr->bytes_per_line, imagePtr->bits_per_pixel)) {
                BrowserReadPixmapBacking(resourcePtr, imagePtr, x, y, width, height);
            }
	    if (resourcePtr->type == X11_WASM_RESOURCE_WINDOW) {
                BrowserReadWindowBorder(display, resourcePtr, imagePtr, x, y);
                BrowserReadWindowChildren(display, resourcePtr, imagePtr, x, y);
            }
	    BrowserImageApplyPlaneMask(imagePtr, planeMask);
	}
    }
    return imagePtr;
}
