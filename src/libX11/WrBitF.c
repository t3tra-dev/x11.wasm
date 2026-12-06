#include "XlibInt.h"

static char *
BrowserBitmapVariableName(
    const char *filename)
{
    const char *start;
    const char *end;
    const char *cursor;
    char *name;
    size_t length;
    size_t out = 0U;

    if ((filename == NULL) || (*filename == '\0')) {
	return BrowserDupString("image");
    }
    start = filename + strlen(filename);
    while ((start > filename) && (start[-1] != '/') && (start[-1] != '\\')) {
	start--;
    }
    end = start + strlen(start);
    for (cursor = end; cursor > start; cursor--) {
	if (cursor[-1] == '.') {
	    end = cursor - 1;
	    break;
	}
    }
    if (end <= start) {
	return BrowserDupString("image");
    }
    length = (size_t)(end - start);
    name = (char *)ckalloc(length + 2U);
    if (isdigit(UCHAR(*start))) {
	name[out++] = 'x';
    }
    for (cursor = start; cursor < end; cursor++) {
	name[out++] = (isalnum(UCHAR(*cursor)) || (*cursor == '_'))
		? *cursor : '_';
    }
    name[out] = '\0';
    return name;
}

int
XWriteBitmapFile(
    Display *display,
    _Xconst char *filename,
    Pixmap bitmap,
    unsigned int width,
    unsigned int height,
    int x_hot,
    int y_hot)
{
    XImage *image;
    FILE *file;
    char *name;
    unsigned int x, y;
    int status = BitmapSuccess;

    if ((filename == NULL) || (width == 0U) || (height == 0U)) {
	return BitmapFileInvalid;
    }
    image = XGetImage(display, (Drawable)bitmap, 0, 0, width, height, 1UL,
	    XYPixmap);
    if (image == NULL) {
	return BitmapFileInvalid;
    }
    file = fopen(filename, "wb");
    if (file == NULL) {
	(void)XDestroyImage(image);
	return BitmapOpenFailed;
    }
    name = BrowserBitmapVariableName(filename);
    if ((fprintf(file, "#define %s_width %u\n", name, width) < 0)
	    || (fprintf(file, "#define %s_height %u\n", name, height) < 0)) {
	status = BitmapOpenFailed;
    }
    if ((status == BitmapSuccess) && (x_hot >= 0)
	    && (fprintf(file, "#define %s_x_hot %d\n", name, x_hot) < 0)) {
	status = BitmapOpenFailed;
    }
    if ((status == BitmapSuccess) && (y_hot >= 0)
	    && (fprintf(file, "#define %s_y_hot %d\n", name, y_hot) < 0)) {
	status = BitmapOpenFailed;
    }
    if ((status == BitmapSuccess)
	    && (fprintf(file, "static unsigned char %s_bits[] = {\n", name)
		    < 0)) {
	status = BitmapOpenFailed;
    }
    for (y = 0; (status == BitmapSuccess) && (y < height); y++) {
	unsigned int byteX;
	unsigned int bytesPerLine = (unsigned int)BrowserBitmapBytesPerLine(width);

	for (byteX = 0; byteX < bytesPerLine; byteX++) {
	    unsigned char value = 0U;
	    unsigned int bit;

	    for (bit = 0U; bit < 8U; bit++) {
		x = byteX * 8U + bit;
		if ((x < width) && ((BrowserImageGetPixel(image, (int)x,
			(int)y) & 1UL) != 0UL)) {
		    value |= (unsigned char)(1U << bit);
		}
	    }
	    if (fprintf(file, "%s0x%02x,",
		    (((y * bytesPerLine) + byteX) % 12U) == 0U ? "  " : " ",
		    value) < 0) {
		status = BitmapOpenFailed;
		break;
	    }
	    if ((((y * bytesPerLine) + byteX) % 12U) == 11U) {
		if (fprintf(file, "\n") < 0) {
		    status = BitmapOpenFailed;
		    break;
		}
	    }
	}
    }
    if ((status == BitmapSuccess) && (fprintf(file, "\n};\n") < 0)) {
	status = BitmapOpenFailed;
    }
    if (fclose(file) != 0) {
	status = BitmapOpenFailed;
    }
    XFree(name);
    (void)XDestroyImage(image);
    return status;
}
