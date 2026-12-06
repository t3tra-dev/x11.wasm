#define XUTIL_DEFINE_FUNCTIONS
#include "XlibInt.h"

XImage *
XCreateImage(
    Display *display,
    Visual *visual,
    unsigned int depth,
    int format,
    int offset,
    char *data,
    unsigned int width,
    unsigned int height,
    int bitmapPad,
    int bytesPerLine)
{
    XImage *imagePtr;
    int bitsPerPixel;
    int imageBitmapPad;
    int minBytesPerLine;
    unsigned long long xyBitsPerLine;

    (void)display;
    if ((depth == 0) || (depth > 32) || !BrowserImageFormatIsValid(format)
	    || ((format == XYBitmap) && (depth != 1)) || (offset < 0)) {
	return NULL;
    }
    imageBitmapPad = (bitmapPad != 0) ? bitmapPad : 32;
    if ((imageBitmapPad != 8) && (imageBitmapPad != 16)
	    && (imageBitmapPad != 32)) {
	return NULL;
    }
    bitsPerPixel = (format == ZPixmap) ? BrowserImageBitsPerPixel(depth) : 1;
    if ((format == XYBitmap) || (format == XYPixmap)) {
	xyBitsPerLine = (unsigned long long)width
		+ (unsigned long long)offset;
	if (xyBitsPerLine > (unsigned long long)INT_MAX) {
	    return NULL;
	}
	minBytesPerLine = BrowserImageBytesPerLine((unsigned int)xyBitsPerLine,
		1, imageBitmapPad);
    } else {
	minBytesPerLine = BrowserImageBytesPerLine(width, bitsPerPixel,
		imageBitmapPad);
    }
    if ((minBytesPerLine <= 0)
	    || ((bytesPerLine != 0) && (bytesPerLine < minBytesPerLine))) {
	return NULL;
    }
    imagePtr = (XImage *)ckalloc(sizeof(XImage));
    memset(imagePtr, 0, sizeof(XImage));
    imagePtr->width = (int)width;
    imagePtr->height = (int)height;
    imagePtr->xoffset = offset;
    imagePtr->format = format;
    imagePtr->data = data;
    imagePtr->byte_order = LSBFirst;
    imagePtr->bitmap_unit = 32;
    imagePtr->bitmap_bit_order = LSBFirst;
    imagePtr->bitmap_pad = imageBitmapPad;
    imagePtr->depth = (int)depth;
    imagePtr->bits_per_pixel = bitsPerPixel;
    imagePtr->bytes_per_line = (bytesPerLine != 0) ? bytesPerLine
	    : minBytesPerLine;
    if (visual != NULL) {
	imagePtr->red_mask = visual->red_mask;
	imagePtr->green_mask = visual->green_mask;
	imagePtr->blue_mask = visual->blue_mask;
    }
    BrowserInitImageFuncs(imagePtr);
    return imagePtr;
}

int
_XInitImageFuncPtrs(
    XImage *image)
{
    if (image != NULL) {
	BrowserInitImageFuncs(image);
    }
    return Success;
}

Status
XInitImage(
    XImage *image)
{
    int bitmapPad;
    int bitsPerPixel;
    int minBytesPerLine;
    unsigned long long xyBitsPerLine;

    if ((image == NULL) || (image->width <= 0) || (image->height <= 0)
	    || (image->depth <= 0) || (image->depth > 32)
	    || !BrowserImageFormatIsValid(image->format)
	    || ((image->format == XYBitmap) && (image->depth != 1))
	    || (image->xoffset < 0)
	    || ((image->byte_order != LSBFirst)
		    && (image->byte_order != MSBFirst))
	    || ((image->bitmap_bit_order != LSBFirst)
		    && (image->bitmap_bit_order != MSBFirst))) {
	return 0;
    }
    bitmapPad = (image->bitmap_pad != 0) ? image->bitmap_pad : 32;
    if ((bitmapPad != 8) && (bitmapPad != 16) && (bitmapPad != 32)) {
	return 0;
    }
    bitsPerPixel = (image->bits_per_pixel != 0) ? image->bits_per_pixel
	    : ((image->format == ZPixmap)
		    ? BrowserImageBitsPerPixel((unsigned int)image->depth) : 1);
    if ((bitsPerPixel <= 0) || (bitsPerPixel > 32)
	    || ((bitsPerPixel != 1) && (bitsPerPixel != 4) && ((bitsPerPixel % 8) != 0))
	    || ((image->format == ZPixmap) && (bitsPerPixel < image->depth))
	    || (((image->format == XYBitmap) || (image->format == XYPixmap))
		    && (bitsPerPixel != 1))) {
	return 0;
    }
    if ((image->format == XYBitmap) || (image->format == XYPixmap)) {
	xyBitsPerLine = (unsigned long long)image->width
		+ (unsigned long long)image->xoffset;
	if (xyBitsPerLine > (unsigned long long)INT_MAX) {
	    return 0;
	}
	minBytesPerLine = BrowserImageBytesPerLine((unsigned int)xyBitsPerLine,
		1, bitmapPad);
    } else {
	minBytesPerLine = BrowserImageBytesPerLine((unsigned int)image->width,
		bitsPerPixel, bitmapPad);
    }
    if ((minBytesPerLine <= 0)
	    || ((image->bytes_per_line != 0)
		    && (image->bytes_per_line < minBytesPerLine))) {
	return 0;
    }
    image->bitmap_pad = bitmapPad;
    if (image->bitmap_unit == 0) {
	image->bitmap_unit = 32;
    }
    image->bits_per_pixel = bitsPerPixel;
    if (image->bytes_per_line == 0) {
	image->bytes_per_line = minBytesPerLine;
    }
    BrowserSetImageMasks(image);
    BrowserInitImageFuncs(image);
    return 1;
}
