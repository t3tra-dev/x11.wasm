#include "XlibInt.h"
#include "browser/ICAttributes.h"

int
XmbLookupString(
    XIC inputContext,
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySym,
    Status *status)
{
    if (!BrowserICAllowsLookup(inputContext, event)) {
	if (keySym != NULL) {
	    *keySym = NoSymbol;
	}
	if (status != NULL) {
	    *status = XLookupNone;
	}
	return 0;
    }
    return BrowserLookupUtf8String(event, buffer, bytes, keySym, status);
}

int
Xutf8LookupString(
    XIC inputContext,
    XKeyPressedEvent *event,
    char *buffer,
    int bytes,
    KeySym *keySym,
    Status *status)
{
    return XmbLookupString(inputContext, event, buffer, bytes, keySym, status);
}

int
XwcLookupString(
    XIC inputContext,
    XKeyPressedEvent *event,
    wchar_t *buffer,
    int wchars,
    KeySym *keySym,
    Status *status)
{
    char *utf8 = NULL;
    int utf8Length;
    int wideLength;
    KeySym sym = NoSymbol;
    Status utf8Status = XLookupNone;
    int result = 0;

    if (!BrowserICAllowsLookup(inputContext, event)) {
	if (keySym != NULL) {
	    *keySym = NoSymbol;
	}
	if (status != NULL) {
	    *status = XLookupNone;
	}
	return 0;
    }
    utf8Length = BrowserLookupUtf8String(event, NULL, 0, &sym, &utf8Status);
    if (keySym != NULL) {
	*keySym = sym;
    }
    if (utf8Length <= 0) {
	if (status != NULL) {
	    *status = utf8Status;
	}
	return 0;
    }
    utf8 = (char *)ckalloc((size_t)utf8Length + 1U);
    memset(utf8, 0, (size_t)utf8Length + 1U);
    if (BrowserLookupUtf8String(event, utf8, utf8Length, &sym,
	    &utf8Status) != utf8Length) {
	goto cleanup;
    }
    wideLength = BrowserWideCharCountFromUtf8(utf8, utf8Length);
    if ((buffer == NULL) || (wchars < wideLength)) {
	if (status != NULL) {
	    *status = XBufferOverflow;
	}
	result = wideLength;
	goto cleanup;
    }
    result = BrowserWideCharsFromUtf8(utf8, utf8Length, buffer, wchars);
    if (status != NULL) {
	*status = BrowserLookupStatus(result, sym);
    }

cleanup:
    if (utf8 != NULL) {
	ckfree(utf8);
    }
    return result;
}

static void
BrowserResetFocusedICComposition(
    XIC inputContext)
{
    if ((inputContext == x11wasm_focusedInputContext)
	    && inputContext->focused) {
	Window window = BrowserInputContextWindow(inputContext);

	if (window != None) {
	    (void)X11WasmJsCancelComposition(BrowserJsXId(window));
	}
    }
}

static char *
BrowserResetICUtf8String(
    XIC inputContext)
{
    char *result = NULL;

    if (inputContext != NULL) {
	BrowserDiscardICCompositionEvents(inputContext);
	if ((inputContext->preeditText != NULL)
		&& (inputContext->preeditTextLength > 0)) {
	    result = (char *)ckalloc(
		    (size_t)inputContext->preeditTextLength + 1U);
	    memcpy(result, inputContext->preeditText,
		    (size_t)inputContext->preeditTextLength);
	    result[inputContext->preeditTextLength] = '\0';
	}
	BrowserClearICPreeditText(inputContext);
	BrowserResetFocusedICComposition(inputContext);
    }
    return result;
}

wchar_t *
XwcResetIC(
    XIC inputContext)
{
    wchar_t *result = NULL;

    if (inputContext != NULL) {
	BrowserDiscardICCompositionEvents(inputContext);
	if ((inputContext->preeditText != NULL)
		&& (inputContext->preeditTextLength > 0)) {
	    int length = BrowserWideCharCountFromUtf8(inputContext->preeditText,
		    inputContext->preeditTextLength);

	    result = (wchar_t *)ckalloc(sizeof(wchar_t) * (size_t)(length + 1));
	    (void)BrowserWideCharsFromUtf8(inputContext->preeditText,
		    inputContext->preeditTextLength, result, length);
	    result[length] = L'\0';
	}
	BrowserClearICPreeditText(inputContext);
	BrowserResetFocusedICComposition(inputContext);
    }
    return result;
}

char *
XmbResetIC(
    XIC inputContext)
{
    return BrowserResetICUtf8String(inputContext);
}

char *
Xutf8ResetIC(
    XIC inputContext)
{
    return BrowserResetICUtf8String(inputContext);
}

static char *
BrowserSetICValue(XIC ic, char *name, XPointer value)
{
    if (strcmp(name, XNInputStyle) == 0) {
        XIMStyle style = (XIMStyle)(uintptr_t)value;
        if (!BrowserIMSupportsStyle(ic->inputMethod, style)) return name;
        ic->inputStyle = style;
    } else if (strcmp(name, XNClientWindow) == 0) {
        ic->clientWindow = (Window)(uintptr_t)value;
    } else if (strcmp(name, XNFocusWindow) == 0) {
        ic->focusWindow = (Window)(uintptr_t)value;
    } else if (strcmp(name, XNResourceName) == 0 || strcmp(name, XNResourceClass) == 0) {
        char **dest = strcmp(name, XNResourceName) == 0 ? &ic->resourceName : &ic->resourceClass;
        char *copy = value ? BrowserDupString(value) : NULL;
        ckfree(*dest);
        *dest = copy;
    } else if (strcmp(name, XNGeometryCallback) == 0 && value) {
        ic->geometryCallback = *(XIMCallback *)value;
    } else if (strcmp(name, XNPreeditAttributes) == 0) {
        return BrowserApplyICAttributes(&ic->preedit, value, name);
    } else if (strcmp(name, XNStatusAttributes) == 0) {
        return BrowserApplyICAttributes(&ic->status, value, name);
    } else {
        return name;
    }
    return NULL;
}

static char *
BrowserICValues(XIC ic, va_list args, char *(*apply)(XIC, char *, XPointer))
{
    char *name;
    while ((name = va_arg(args, char *)) != NULL) {
        XPointer value = va_arg(args, XPointer);
        if (strcmp(name, XNVaNestedList) == 0) {
            X11WasmNestedList *list = BrowserNestedListFromXVa(value);
            if (!list) return name;
            for (size_t i = 0; i < list->count; ++i) {
                char *failure = apply(ic, list->args[i].name, list->args[i].value);
                if (failure) return failure;
            }
        } else {
            char *failure = apply(ic, name, value);
            if (failure) return failure;
        }
    }
    return NULL;
}

XIC
XCreateIC(
    XIM inputMethod,
    ...)
{
    XIC inputContext;
    va_list args;
    char *failed;

    if (inputMethod == NULL) {
	return NULL;
    }
    inputContext = (XIC)ckalloc(sizeof(*inputContext));
    memset(inputContext, 0, sizeof(*inputContext));
    inputContext->inputMethod = inputMethod;
    inputContext->inputStyle = inputMethod->styles[0];
    inputContext->filterEvents = KeyPressMask | KeyReleaseMask
	    | FocusChangeMask;

    va_start(args, inputMethod);
    failed = BrowserICValues(inputContext, args, BrowserSetICValue);
    va_end(args);
    if (failed) {
        XDestroyIC(inputContext);
        return NULL;
    }
    return inputContext;
}

XIM
XIMOfIC(
    XIC inputContext)
{
    return (inputContext != NULL) ? inputContext->inputMethod : NULL;
}

void
XDestroyIC(
    XIC inputContext)
{
    if (inputContext != NULL) {
	if (x11wasm_focusedInputContext == inputContext) {
	    Window window = BrowserInputContextWindow(inputContext);

	    BrowserDiscardICCompositionEvents(inputContext);
	    if (window != None) {
		(void)X11WasmJsCancelComposition(BrowserJsXId(window));
	    }
	    BrowserClearInputContext();
	    x11wasm_focusedInputContext = NULL;
	}
	BrowserClearICPreeditText(inputContext);
	ckfree(inputContext->resourceName);
	ckfree(inputContext->resourceClass);
	ckfree(inputContext);
    }
}

static char *
BrowserGetICValue(XIC ic, char *name, XPointer output)
{
    if (strcmp(name, XNPreeditAttributes) == 0)
        return BrowserReadICAttributes(&ic->preedit, output, name);
    if (strcmp(name, XNStatusAttributes) == 0)
        return BrowserReadICAttributes(&ic->status, output, name);
    if (!output) return name;

    if (strcmp(name, XNFilterEvents) == 0) {
        *(long *)output = ic->filterEvents;
    } else if (strcmp(name, XNInputStyle) == 0) {
        *(XIMStyle *)output = ic->inputStyle;
    } else if (strcmp(name, XNClientWindow) == 0) {
        *(Window *)output = ic->clientWindow;
    } else if (strcmp(name, XNFocusWindow) == 0) {
        *(Window *)output = ic->focusWindow;
    } else if (strcmp(name, XNResourceName) == 0 || strcmp(name, XNResourceClass) == 0) {
        const char *str = strcmp(name, XNResourceName) == 0 ?
                ic->resourceName : ic->resourceClass;
        *(char **)output = str ? BrowserDupString(str) : NULL;
    } else if (strcmp(name, XNGeometryCallback) == 0) {
        *(XIMCallback **)output = BrowserCopyICValue(&ic->geometryCallback, sizeof(XIMCallback));
    } else {
        return name;
    }
    return NULL;
}

char *
XGetICValues(XIC ic, ...)
{
    va_list args;
    if (!ic) return (char *)"inputContext";
    va_start(args, ic);
    char *failed = BrowserICValues(ic, args, BrowserGetICValue);
    va_end(args);
    return failed;
}

char *
XSetICValues(
    XIC inputContext,
    ...)
{
    va_list args;
    char *failedName = NULL;

    if (inputContext == NULL) {
	return (char *)"inputContext";
    }
    va_start(args, inputContext);
    failedName = BrowserICValues(inputContext, args, BrowserSetICValue);
    va_end(args);
    BrowserSyncInputContext(inputContext);
    return failedName;
}

void
XSetICFocus(
    XIC inputContext)
{
    if (inputContext != NULL) {
	inputContext->focused = 1;
	x11wasm_focusedInputContext = inputContext;
	BrowserSyncInputContext(inputContext);
    }
}

void
XUnsetICFocus(
    XIC inputContext)
{
    if (inputContext != NULL) {
	inputContext->focused = 0;
	if (x11wasm_focusedInputContext == inputContext) {
	    BrowserClearInputContext();
	    x11wasm_focusedInputContext = NULL;
	}
    }
}

char *
XGetIMValues(
    XIM inputMethod,
    ...)
{
    va_list args;
    char *name;
    char *failedName = NULL;

    if (inputMethod == NULL) {
	return (char *)"inputMethod";
    }
    va_start(args, inputMethod);
    while ((name = va_arg(args, char *)) != NULL) {
	XPointer valuePtr = va_arg(args, XPointer);

	if (strcmp(name, XNQueryInputStyle) == 0) {
	    if (valuePtr != NULL) {
		size_t bytes = sizeof(XIMStyles)
			+ sizeof(XIMStyle) * inputMethod->styleCount;
		XIMStyles *styles = (XIMStyles *)ckalloc(bytes);

		styles->count_styles = inputMethod->styleCount;
		styles->supported_styles = (XIMStyle *)(styles + 1);
		memcpy(styles->supported_styles, inputMethod->styles,
			sizeof(XIMStyle) * inputMethod->styleCount);
		*((XIMStyles **)valuePtr) = styles;
	    }
	} else if (strcmp(name, XNDestroyCallback) == 0) {
	    if (valuePtr != NULL) {
		XIMCallback *callbackPtr = (XIMCallback *)valuePtr;

		if (inputMethod->hasDestroyCallback) {
		    *callbackPtr = inputMethod->destroyCallback;
		} else {
		    memset(callbackPtr, 0, sizeof(*callbackPtr));
		}
	    }
	} else if (failedName == NULL) {
	    failedName = name;
	}
    }
    va_end(args);
    return failedName;
}

char *
XSetIMValues(
    XIM inputMethod,
    ...)
{
    va_list args;
    char *name;
    char *failedName = NULL;

    if (inputMethod == NULL) {
	return (char *)"inputMethod";
    }
    va_start(args, inputMethod);
    while ((name = va_arg(args, char *)) != NULL) {
	if (strcmp(name, XNDestroyCallback) == 0) {
	    XIMCallback *callbackPtr = va_arg(args, XIMCallback *);

	    if (callbackPtr != NULL) {
		inputMethod->destroyCallback = *callbackPtr;
		inputMethod->hasDestroyCallback = 1;
	    } else {
		memset(&inputMethod->destroyCallback, 0,
			sizeof(inputMethod->destroyCallback));
		inputMethod->hasDestroyCallback = 0;
	    }
	} else {
	    (void)va_arg(args, XPointer);
	    if (failedName == NULL) {
		failedName = name;
	    }
	}
    }
    va_end(args);
    return failedName;
}

XVaNestedList
XVaCreateNestedList(int unused, ...)
{
    (void)unused;
    va_list args;
    char *name;
    size_t count = 0;

    va_start(args, unused);
    while ((name = va_arg(args, char *)) != NULL) {
        XPointer value = va_arg(args, XPointer);
        size_t added = 1;
        if (strcmp(name, XNVaNestedList) == 0) {
            X11WasmNestedList *nested = BrowserNestedListFromXVa(value);
            added = nested ? nested->count : 0;
        }
        if (added > (SIZE_MAX - sizeof(X11WasmNestedList)) / sizeof(X11WasmIMArg) - count) {
            va_end(args);
            return NULL;
        }
        count += added;
    }
    va_end(args);
    if (!count) return NULL;

    X11WasmNestedList *result = ckalloc(sizeof(*result) + count * sizeof(*result->args));
    result->marker = X11_WASM_NESTED_LIST_MARKER;
    result->count = count;
    size_t index = 0;
    va_start(args, unused);
    while ((name = va_arg(args, char *)) != NULL) {
        XPointer value = va_arg(args, XPointer);
        if (strcmp(name, XNVaNestedList) == 0) {
            X11WasmNestedList *nested = BrowserNestedListFromXVa(value);
            if (nested) {
                memcpy(result->args + index, nested->args, nested->count * sizeof(*nested->args));
                index += nested->count;
            }
        } else {
            result->args[index++] = (X11WasmIMArg){name, value};
        }
    }
    va_end(args);
    return (XVaNestedList)result;
}
