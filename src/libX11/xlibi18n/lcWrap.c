#include "XlibInt.h"
#include <strings.h>

char *
XSetLocaleModifiers(
    _Xconst char *modifierList)
{
    if (modifierList != NULL) {
	int wasDisabled = BrowserLocaleModifiersDisableIM();
	char *copy = BrowserDupString(modifierList);

	if (x11wasm_localeModifiers != NULL) {
	    ckfree(x11wasm_localeModifiers);
	}
	x11wasm_localeModifiers = copy;
	if (wasDisabled && !BrowserLocaleModifiersDisableIM()) {
	    BrowserNotifyIMInstantiateCallbacks();
	}
    }
    return (x11wasm_localeModifiers != NULL) ? x11wasm_localeModifiers : (char *)"";
}

void
XwcFreeStringList(
    wchar_t **list)
{
    int i;

    if (list == NULL) {
	return;
    }
    for (i = 0; list[i] != NULL; i++) {
	ckfree(list[i]);
    }
    ckfree(list);
}

int
XmbTextPropertyToTextList(
    Display *display,
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    (void)display;
    if ((textProp == NULL) || !BrowserPropertyIsTextEncoding(textProp->encoding)
	    || !BrowserTextPropertyToUtf8StringList(textProp, listReturn,
		    countReturn)) {
	return XConverterNotFound;
    }
    return Success;
}

int
Xutf8TextPropertyToTextList(
    Display *display,
    const XTextProperty *textProp,
    char ***listReturn,
    int *countReturn)
{
    return XmbTextPropertyToTextList(display, textProp, listReturn,
	    countReturn);
}

int
XwcTextPropertyToTextList(
    Display *display,
    const XTextProperty *textProp,
    wchar_t ***listReturn,
    int *countReturn)
{
    char **utf8List = NULL;
    wchar_t **wideList;
    int utf8Count = 0;
    int result;
    int i;

    if (listReturn != NULL) {
	*listReturn = NULL;
    }
    if (countReturn != NULL) {
	*countReturn = 0;
    }
    result = Xutf8TextPropertyToTextList(display, textProp, &utf8List,
	    &utf8Count);
    if (result != Success) {
	return result;
    }
    wideList = (wchar_t **)ckalloc(sizeof(wchar_t *)
	    * ((size_t)utf8Count + 1U));
    for (i = 0; i < utf8Count; i++) {
	wideList[i] = BrowserWideStringFromUtf8(utf8List[i]);
    }
    wideList[utf8Count] = NULL;
    XFreeStringList(utf8List);
    if (listReturn != NULL) {
	*listReturn = wideList;
    } else {
	XwcFreeStringList(wideList);
    }
    if (countReturn != NULL) {
	*countReturn = utf8Count;
    }
    return Success;
}

int
XmbTextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    return BrowserTextListToTextProperty(display, list, count, style,
	    textPropReturn);
}

int
XwcTextListToTextProperty(
    Display *display,
    wchar_t **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    char **utf8List = NULL;
    int result;
    int i;

    if ((list != NULL) && (count > 0)) {
	utf8List = (char **)ckalloc(sizeof(char *) * (size_t)count);
	for (i = 0; i < count; i++) {
	    utf8List[i] = BrowserUtf8FromWideString(list[i]);
	}
    }
    result = BrowserTextListToTextProperty(display, utf8List, count, style,
	    textPropReturn);
    if (utf8List != NULL) {
	for (i = 0; i < count; i++) {
	    ckfree(utf8List[i]);
	}
	ckfree(utf8List);
    }
    return result;
}

int
Xutf8TextListToTextProperty(
    Display *display,
    char **list,
    int count,
    XICCEncodingStyle style,
    XTextProperty *textPropReturn)
{
    return BrowserTextListToTextProperty(display, list, count, style,
	    textPropReturn);
}

const char *
XDefaultString(void)
{
    return "";
}

Bool
XSupportsLocale(void)
{
    /* Emscripten libc accepts arbitrary locale names. The browser text
     * converters implement the C locale and UTF-8 multibyte encodings. */
    const char *name = setlocale(LC_CTYPE, NULL);
    if (!name) return False;
    if (!strcmp(name, "C") || !strcmp(name, "POSIX")) return True;
    const char *codeset = strchr(name, '.');
    if (!codeset) return False;
    ++codeset;
    size_t n = strcspn(codeset, "@");
    return (n == 5 && !strncasecmp(codeset, "UTF-8", n))
        || (n == 4 && !strncasecmp(codeset, "UTF8", n));
}
