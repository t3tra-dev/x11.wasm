#include "XlibInt.h"
#include "browser/DrawableImage.h"

int
BrowserPutImageDrawableMatches(
    Display **displayPtr,
    X11WasmResource *resourcePtr,
    Drawable drawable,
    XImage *image)
{
    if (image == NULL) {
	return 1;
    }
    if (image->format == XYBitmap) {
	if ((image->depth != 1) || (image->bits_per_pixel != 1)) {
	    return BrowserBadMatchOrError(displayPtr, (XID)drawable,
		    X11_WASM_XREQ_PUT_IMAGE);
	}
	return 1;
    }
    if ((image->format == ZPixmap) || (image->format == XYPixmap)) {
	if ((unsigned int)image->depth != resourcePtr->depth) {
	    return BrowserBadMatchOrError(displayPtr, (XID)drawable,
		    X11_WASM_XREQ_PUT_IMAGE);
	}
    }
    return 1;
}

XImage *
BrowserConvertImageForPut(
    X11WasmResource *resourcePtr,
    GC gc,
    XImage *image,
    int srcX,
    int srcY,
    unsigned int width,
    unsigned int height)
{
    XImage *convertedImage;
    int dataLength;
    unsigned long foreground;
    unsigned long background;
    unsigned int x, y;

    /* The browser bridge reads native little-endian scanlines. Normalize
     * client-side XImages once when their storage differs from that format. */
    if (image == NULL || (image->format == ZPixmap
            && image->bits_per_pixel == BrowserImageBitsPerPixel(resourcePtr->depth)
            && image->byte_order == LSBFirst
            && (image->bits_per_pixel != 1
                || (image->bitmap_bit_order == LSBFirst && image->xoffset == 0)))) {
        return image;
    }
    convertedImage = XCreateImage(NULL, NULL, resourcePtr->depth, ZPixmap, 0,
	    NULL, width, height, 32, 0);
    if (convertedImage == NULL) {
	return NULL;
    }
    dataLength = BrowserImageStorageLength(convertedImage);
    if (dataLength <= 0) {
	(void)XDestroyImage(convertedImage);
	return NULL;
    }
    convertedImage->data = (char *)ckalloc((unsigned int)dataLength);
    memset(convertedImage->data, 0, (unsigned int)dataLength);
    convertedImage->obdata = (XPointer)convertedImage;
    if (image->format != XYBitmap) {
	for (y = 0; y < height; y++) {
	    for (x = 0; x < width; x++) {
		(void)BrowserImagePutPixel(convertedImage, (int)x, (int)y,
			BrowserImageGetPixel(image, srcX + (int)x,
				srcY + (int)y));
	    }
	}
	return convertedImage;
    }
    if (gc != NULL) {
	foreground = gc->foreground;
	background = gc->background;
    } else if ((resourcePtr != NULL) && (resourcePtr->depth == 1)) {
	foreground = 1UL;
	background = 0UL;
    } else {
	foreground = 0UL;
	background = 0xffffffUL;
    }
    for (y = 0; y < height; y++) {
	for (x = 0; x < width; x++) {
	    unsigned long pixel = BrowserImageGetPixel(image,
		    srcX + (int)x, srcY + (int)y) ? foreground : background;

	    (void)BrowserImagePutPixel(convertedImage, (int)x, (int)y, pixel);
	}
    }
    return convertedImage;
}

/* Transfer disjoint rectangles of a composed window to the canvas that owns
 * each visible pixel. The GC clip and source image are anchored in the
 * original destination's coordinates. */

void
BrowserPutVisibleImage(X11WasmResource *window, BrowserImageTransfer *transfer,
        const XRectangle *region)
{
    int right = region->x + region->width, bottom = region->y + region->height;
    XImage *image = transfer->image;
    for (int y = region->y; y < bottom;) {
        int band = bottom - y;
        for (int x = region->x; x < right && band > 1;) {
            int tx = x, ty = y, run = right - x;
            BrowserDrawableRectangle(window, &tx, &ty, &run, &band);
            x += run;
        }
        for (int x = region->x; x < right;) {
            int tx = x, ty = y, run = right - x;
            X11WasmResource *target = BrowserDrawableRectangle(window, &tx, &ty, &run, NULL);
            if (target) {
                BrowserApplyGCClipAt(transfer->gc, target->id, tx - x, ty - y);
                X11WasmJsPutImage(BrowserJsXId(target->id), image->data, BrowserImageDataLength(image),
                        transfer->srcX + x - transfer->destX, transfer->srcY + y - transfer->destY,
                        tx, ty, run, band, image->bytes_per_line, image->bits_per_pixel);
                BrowserMarkResourceDamage(target, tx, ty, run, band);
            }
            x += run;
        }
        y += band;
    }
}

int
BrowserCopyWithInferiors(Display *display, X11WasmResource *source, X11WasmResource *target,
        GC gc, int sx, int sy, unsigned int width, unsigned int height, int dx, int dy,
        unsigned long plane)
{
    Region available = BrowserCopyWindowShape(source, gc);
    if (!available && (!gc || gc->subwindow_mode != IncludeInferiors ||
            (!source->firstChildPtr && !target->firstChildPtr))) return 0;
    if (!BrowserNormalizeCopyArea(source, target, &sx, &sy, &width, &height, &dx, &dy)) {
        XDestroyRegion(available);
        return 1;
    }

    /* Snapshot before writing: source and destination can overlap, including
     * when one window is a descendant of the other. */
    XImage *image = BrowserReadDrawableImage(display, source, sx, sy, width, height,
            plane ? plane : AllPlanes, plane ? XYPixmap : ZPixmap);
    if (image) {
        if (plane) image->format = XYBitmap;
        if (available) {
            XRectangle request = {sx, sy, width, height};
            for (int i = 0; i < available->rectCount; i++) {
                XRectangle r;
                if (BrowserIntersectRectangles(&request, &available->rects[i], &r))
                    XPutImage(display, target->id, gc, image, r.x - sx, r.y - sy,
                            dx + r.x - sx, dy + r.y - sy, r.width, r.height);
            }
        } else {
            XPutImage(display, target->id, gc, image, 0, 0, dx, dy, width, height);
        }
        XDestroyImage(image);
        /* Subsequent exposure fills use the original destination clip. */
        BrowserApplyGCClip(gc, target->id);
    }
    XDestroyRegion(available);
    return 1;
}
