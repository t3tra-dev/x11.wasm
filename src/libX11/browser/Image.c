#include "XlibInt.h"

int
BrowserImageDataLength(
    XImage *image)
{
    if ((image == NULL) || (image->data == NULL)) {
	return 0;
    }
    return BrowserImageStorageLength(image);
}

int
BrowserImageStorageLength(
    XImage *image)
{
    unsigned long long byteCount;
    unsigned long long planes = 1;

    if ((image == NULL) || (image->bytes_per_line <= 0)
	    || (image->height <= 0)) {
	return 0;
    }
    if (image->format == XYPixmap) {
	if (image->depth <= 0) {
	    return 0;
	}
	planes = (unsigned long long)image->depth;
    }
    byteCount = (unsigned long long)image->bytes_per_line
	    * (unsigned long long)image->height * planes;
    return (byteCount <= (unsigned long long)INT_MAX) ? (int)byteCount : 0;
}

int
BrowserImageBitsPerPixel(
    unsigned int depth)
{
    return (depth <= 1U) ? 1 : ((depth <= 8U) ? 8
	    : ((depth <= 16U) ? 16 : 32));
}

int
BrowserImageFormatIsValid(
    int format)
{
    return (format == XYBitmap) || (format == XYPixmap) || (format == ZPixmap);
}

int
BrowserImageBytesPerLine(
    unsigned int width,
    int bitsPerPixel,
    int bitmapPad)
{
    unsigned int pad = (bitmapPad > 0) ? (unsigned int)bitmapPad : 32U;
    unsigned long long bits;
    unsigned long long bytes;

    if (bitsPerPixel <= 0) {
	return 0;
    }
    if (pad < 8U) {
	pad = 8U;
    }
    bits = (unsigned long long)width * (unsigned int)bitsPerPixel;
    bits = ((bits + pad - 1ULL) / pad) * pad;
    bytes = bits / 8ULL;
    return (bytes <= (unsigned long long)INT_MAX) ? (int)bytes : 0;
}

unsigned long
BrowserDepthPlaneMask(
    unsigned int depth)
{
    if (depth >= (sizeof(unsigned long) * CHAR_BIT)) {
	return ~0UL;
    }
    return (1UL << depth) - 1UL;
}

void
BrowserSetImageMasks(
    XImage *imagePtr)
{
    if (imagePtr == NULL) {
	return;
    }
    if (imagePtr->bits_per_pixel == 16) {
	imagePtr->red_mask = 0xf800;
	imagePtr->green_mask = 0x07e0;
	imagePtr->blue_mask = 0x001f;
    } else if (imagePtr->bits_per_pixel > 16) {
	imagePtr->red_mask = 0xff0000;
	imagePtr->green_mask = 0x00ff00;
	imagePtr->blue_mask = 0x0000ff;
    } else {
	imagePtr->red_mask = 0;
	imagePtr->green_mask = 0;
	imagePtr->blue_mask = 0;
    }
}

void
BrowserInitImageFuncs(
    XImage *image)
{
    image->f.create_image = XCreateImage;
    image->f.destroy_image = BrowserImageDestroy;
    image->f.get_pixel = BrowserImageGetPixel;
    image->f.put_pixel = BrowserImagePutPixel;
    image->f.sub_image = BrowserImageSubImage;
    image->f.add_pixel = BrowserImageAddPixel;
}

int
BrowserImageDestroy(
    XImage *image)
{
    if (image == NULL) {
	return Success;
    }
    if ((image->obdata == (XPointer)image) && (image->data != NULL)) {
	ckfree(image->data);
    }
    ckfree(image);
    return Success;
}

/* XY planes store bits within 8-, 16-, or 32-bit units, with independent
 * byte and bit orders. Depth-one ZPixmaps use the same representation. */
static unsigned char *
BrowserImageBitmapByte(XImage *image, int x, int y, unsigned char *mask)
{
    size_t bit = (size_t)image->xoffset + (unsigned int)x;
    size_t byte = bit / 8;
    if (image->byte_order != image->bitmap_bit_order) {
        if (image->bitmap_unit == 32) {
            byte ^= 3;
        } else if (image->bitmap_unit == 16) {
            byte ^= 1;
        }
    }
    if (image->bytes_per_line <= 0 || byte >= (size_t)image->bytes_per_line) {
        return NULL;
    }
    *mask = image->bitmap_bit_order == MSBFirst
        ? (unsigned char)(0x80U >> (bit % 8))
        : (unsigned char)(1U << (bit % 8));
    return (unsigned char *)image->data + (size_t)y * image->bytes_per_line + byte;
}

unsigned long
BrowserImageGetPixel(
    XImage *image,
    int x,
    int y)
{
    unsigned char *pixelPtr;
    unsigned long pixel = 0;
    int bytesPerPixel, i;

    if (image == NULL || image->data == NULL || x < 0 || y < 0
            || x >= image->width || y >= image->height) {
        return 0;
    }
    if (image->format == XYPixmap || image->bits_per_pixel == 1) {
        unsigned char mask;
        unsigned char *first = BrowserImageBitmapByte(image, x, y, &mask);
        if (first == NULL) {
            return 0;
        }
        if (image->format != XYPixmap) {
            return (*first & mask) != 0;
        }
        size_t stride = (size_t)image->bytes_per_line * image->height;
        for (int plane = 0; plane < image->depth; plane++) {
            pixel = (pixel << 1) | ((first[plane * stride] & mask) != 0);
        }
        return pixel;
    }
    pixelPtr = (unsigned char *)image->data + (size_t)y * image->bytes_per_line;
    if (image->bits_per_pixel == 4) {
        int shift = ((x & 1) ^ (image->byte_order == MSBFirst)) * 4;
        pixel = (pixelPtr[x / 2] >> shift) & 0xf;
    } else {
        bytesPerPixel = image->bits_per_pixel / 8;
        pixelPtr += (size_t)x * bytesPerPixel;
        for (i = 0; i < bytesPerPixel; i++) {
            int index = image->byte_order == MSBFirst ? i : bytesPerPixel - 1 - i;
            pixel = (pixel << 8) | pixelPtr[index];
        }
    }
    return pixel & BrowserDepthPlaneMask((unsigned int)image->depth);
}

int
BrowserImagePutPixel(
    XImage *image,
    int x,
    int y,
    unsigned long pixel)
{
    unsigned char *pixelPtr;
    int bytesPerPixel, i;

    if (image == NULL || image->data == NULL || x < 0 || y < 0
            || x >= image->width || y >= image->height) {
        return 0;
    }
    if (image->format == XYPixmap || image->bits_per_pixel == 1) {
        unsigned char mask;
        unsigned char *first = BrowserImageBitmapByte(image, x, y, &mask);
        if (first == NULL) {
            return 0;
        }
        size_t stride = (size_t)image->bytes_per_line * image->height;
        int planes = image->format == XYPixmap ? image->depth : 1;
        for (int plane = planes - 1; plane >= 0; plane--) {
            pixelPtr = first + plane * stride;
            *pixelPtr = (*pixelPtr & ~mask) | ((pixel & 1) ? mask : 0);
            pixel >>= 1;
        }
        return 1;
    }
    pixelPtr = (unsigned char *)image->data + (size_t)y * image->bytes_per_line;
    if (image->bits_per_pixel == 4) {
        int shift = ((x & 1) ^ (image->byte_order == MSBFirst)) * 4;
        pixelPtr += x / 2;
        *pixelPtr = (*pixelPtr & ~(0xf << shift)) | ((pixel & 0xf) << shift);
        return 1;
    }
    bytesPerPixel = image->bits_per_pixel / 8;
    if (bytesPerPixel <= 0 || bytesPerPixel > 4) {
        return 0;
    }
    pixelPtr += (size_t)x * bytesPerPixel;
    for (i = 0; i < bytesPerPixel; i++) {
        int index = image->byte_order == MSBFirst ? bytesPerPixel - 1 - i : i;
        pixelPtr[index] = (unsigned char)(pixel >> (i * 8));
    }
    return 1;
}

void
BrowserImageApplyPlaneMask(
    XImage *image,
    unsigned long planeMask)
{
    int x, y;

    if ((image == NULL) || (image->data == NULL) || (planeMask == AllPlanes)) {
	return;
    }
    if ((image->format != XYPixmap) && (image->bits_per_pixel == 1)) {
	if ((planeMask & 1UL) == 0) {
	    memset(image->data, 0,
		    (size_t)image->bytes_per_line * (size_t)image->height);
	}
	return;
    }
    for (y = 0; y < image->height; y++) {
	for (x = 0; x < image->width; x++) {
	    unsigned long pixel = BrowserImageGetPixel(image, x, y);

	    (void)BrowserImagePutPixel(image, x, y, pixel & planeMask);
	}
    }
}

XImage *
BrowserImageSubImage(
    XImage *image,
    int x,
    int y,
    unsigned int width,
    unsigned int height)
{
    XImage *subImage;
    unsigned int ix, iy;
    unsigned long dataLength;

    if ((image == NULL) || (image->data == NULL)) {
	return NULL;
    }
    subImage = XCreateImage(NULL, NULL, (unsigned int)image->depth,
	    image->format, 0, NULL, width, height, image->bitmap_pad, 0);
    if (subImage == NULL) {
	return NULL;
    }
    subImage->red_mask = image->red_mask;
    subImage->green_mask = image->green_mask;
    subImage->blue_mask = image->blue_mask;
    dataLength = (unsigned long)BrowserImageStorageLength(subImage);
    if (dataLength == 0UL) {
	(void)BrowserImageDestroy(subImage);
	return NULL;
    }
    subImage->data = (char *)ckalloc((unsigned int)dataLength);
    memset(subImage->data, 0, (unsigned int)dataLength);
    subImage->obdata = (XPointer)subImage;
    for (iy = 0; iy < height; iy++) {
	for (ix = 0; ix < width; ix++) {
	    BrowserImagePutPixel(subImage, (int)ix, (int)iy,
		    BrowserImageGetPixel(image, x + (int)ix, y + (int)iy));
	}
    }
    return subImage;
}

int
BrowserImageAddPixel(
    XImage *image,
    long value)
{
    int x, y;

    if ((image == NULL) || (image->data == NULL)) {
	return Success;
    }
    for (y = 0; y < image->height; y++) {
	for (x = 0; x < image->width; x++) {
	    unsigned long pixel = BrowserImageGetPixel(image, x, y);

	    (void)BrowserImagePutPixel(image, x, y,
		    pixel + (unsigned long)value);
	}
    }
    return Success;
}
