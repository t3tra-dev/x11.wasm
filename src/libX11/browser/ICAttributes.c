#include "XlibInt.h"
#include "browser/ICAttributes.h"

X11WasmNestedList *
BrowserNestedListFromXVa(
    XVaNestedList list)
{
    X11WasmNestedList *listPtr = (X11WasmNestedList *)list;

    if ((listPtr == NULL)
	    || (listPtr->marker != X11_WASM_NESTED_LIST_MARKER)) {
	return NULL;
    }
    return listPtr;
}

/* Nested lists hold the original argument words. Whether a word is a
 * value or an output address depends on the operation consuming the list. */
typedef struct {
    const char *name;
    size_t offset;
    size_t size;
    size_t presentOffset;
    Bool indirect;
} ICAttribute;

#define IC_FIELD_SIZE(field) sizeof(((X11WasmICAttributeSet *)0)->field)
#define IC_ATTR(name, field, present, indirect) \
    { name, offsetof(X11WasmICAttributeSet, field), IC_FIELD_SIZE(field), \
      offsetof(X11WasmICAttributeSet, present), indirect }
#define IC_XID(name, field) \
    { name, offsetof(X11WasmICAttributeSet, field), IC_FIELD_SIZE(field), SIZE_MAX, False }

static const ICAttribute icAttributes[] = {
    IC_ATTR(XNArea, area, hasArea, True),
    IC_ATTR(XNAreaNeeded, areaNeeded, hasAreaNeeded, True),
    IC_ATTR(XNSpotLocation, spotLocation, hasSpotLocation, True),
    IC_ATTR(XNForeground, foreground, hasForeground, False),
    IC_ATTR(XNBackground, background, hasBackground, False),
    IC_ATTR(XNFontSet, fontSet, hasFontSet, False),
    IC_ATTR(XNLineSpace, lineSpace, hasLineSpace, False),
    IC_ATTR(XNCursor, cursor, hasCursor, False),
    IC_XID(XNColormap, colormap),
    IC_XID(XNStdColormap, stdColormap),
    IC_XID(XNBackgroundPixmap, backgroundPixmap),
};

static const ICAttribute *
BrowserFindICAttribute(const char *name)
{
    for (size_t i = 0; i < sizeof(icAttributes) / sizeof(icAttributes[0]); ++i) {
        if (strcmp(name, icAttributes[i].name) == 0)
            return &icAttributes[i];
    }
    return NULL;
}

void *
BrowserCopyICValue(const void *value, size_t size)
{
    void *copy = ckalloc(size);
    memcpy(copy, value, size);
    return copy;
}

char *
BrowserApplyICAttributes(X11WasmICAttributeSet *attributes, XVaNestedList list,
    char *name)
{
    X11WasmNestedList *nested = BrowserNestedListFromXVa(list);
    if (!list) return NULL;
    if (!nested || !attributes) return name;

    for (size_t i = 0; i < nested->count; ++i) {
        X11WasmIMArg *arg = &nested->args[i];
        const ICAttribute *field = BrowserFindICAttribute(arg->name);
        if (!field || (field->indirect && !arg->value)) return name;
        void *dest = (char *)attributes + field->offset;
        if (field->indirect) {
            memcpy(dest, arg->value, field->size);
        } else {
            /* XIDs, ints and opaque handles each occupy one Wasm32 word. */
            memcpy(dest, &arg->value, field->size);
        }
        if (field->presentOffset != SIZE_MAX)
            *(int *)((char *)attributes + field->presentOffset) = 1;
    }
    return NULL;
}

char *
BrowserReadICAttributes(X11WasmICAttributeSet *attributes, XVaNestedList list,
    char *name)
{
    X11WasmNestedList *nested = BrowserNestedListFromXVa(list);
    if (!list) return NULL;
    if (!nested || !attributes) return name;

    for (size_t i = 0; i < nested->count; ++i) {
        X11WasmIMArg *arg = &nested->args[i];
        const ICAttribute *field = BrowserFindICAttribute(arg->name);
        if (!field || !arg->value) return name;
        void *source = (char *)attributes + field->offset;
        if (field->indirect) {
            void *copy = BrowserCopyICValue(source, field->size);
            memcpy(arg->value, &copy, sizeof(copy));
        } else {
            memcpy(arg->value, source, field->size);
        }
    }
    return NULL;
}
