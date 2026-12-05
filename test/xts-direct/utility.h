#include <unistd.h>
#include "visual.h"
#include "pixels.h"

static Region makeregion(void)
{
    Region region = XCreateRegion();
    if (!region)
        delete("XCreateRegion failed");
    return region;
}

const char *contexterrorname(int);

#if defined(T_XReadBitmapFile) || defined(T_XWriteBitmapFile)
const char *outfile(const char *);
int checkpixel(Display *, Drawable, int, int, unsigned long);
#endif
#ifdef T_XWriteBitmapFile
union regtypes;
#define REG_PIXMAP 2
void regid(Display *, union regtypes *, int);
XImage *savimage(Display *, Drawable);
Status compsavimage(Display *, Drawable, XImage *);
int Errnum;
#endif

#if defined(T_XGetVisualInfo) || defined(T_XMatchVisualInfo)
int initvclass(void);
void resetvclass(void);
int nextvclass(int *, int *);
int nvclass(void);
const char *visualmaskname(unsigned long);
#endif
