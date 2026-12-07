#include "XlibInt.h"

int
BrowserScreenMillimeters(
    int pixels)
{
    int millimeters = (pixels * 254 + 480) / 960;

    return (millimeters > 0) ? millimeters : 1;
}

int
BrowserResizeScreen(
    int index,
    unsigned int width,
    unsigned int height,
    int queueEvents)
{
    X11WasmDisplayState *state = &x11wasm_browserDisplay;
    if (index < 0 || index >= state->display.nscreens || width > 65535 || height > 65535)
        return 0;
    Screen *screen = &state->display.screens[index];
    X11WasmResource *root = BrowserWindowResource(screen->root);
    if (!root) return 0;
    unsigned int oldWidth;
    unsigned int oldHeight;

    if (width == 0) {
	width = X11_WASM_DEFAULT_SCREEN_WIDTH;
    }
    if (height == 0) {
	height = X11_WASM_DEFAULT_SCREEN_HEIGHT;
    }
    if ((root->width == width)
	    && (root->height == height)
	    && (screen->width == (int)width)
	    && (screen->height == (int)height)) {
	return 0;
    }

    oldWidth = root->width;
    oldHeight = root->height;
    screen->width = (int)width;
    screen->height = (int)height;
    screen->mwidth = BrowserScreenMillimeters((int)width);
    screen->mheight = BrowserScreenMillimeters((int)height);
    if (index == 0) state->screen = *screen;
    BrowserResizeClientScreens(index);
    root->width = width;
    root->height = height;

    if (queueEvents) {
	(void)BrowserQueueConfigureNotify(root, None);
	(void)BrowserQueueExpose(root, 0, 0, width, height);
    }
    BrowserApplyChildWinGravity(root, oldWidth, oldHeight, 0, 0);
    return 1;
}

int
BrowserResizeRoot(unsigned int width, unsigned int height, int queueEvents)
{
    return BrowserResizeScreen(0, width, height, queueEvents);
}

int
BrowserIsRoot(const X11WasmResource *resource)
{
    return resource && resource->type == X11_WASM_RESOURCE_WINDOW &&
           resource->id == x11wasm_browserDisplay.display.screens[resource->screen].root;
}

Window
BrowserRootForWindow(Window window)
{
    X11WasmResource *r = BrowserWindowResource(window);
    return r ? x11wasm_browserDisplay.display.screens[r->screen].root : None;
}

int
BrowserColormapScreen(Colormap colormap)
{
    X11WasmResource *r = BrowserFindServerResource(colormap);
    return r && r->type == X11_WASM_RESOURCE_COLORMAP ? r->screen : -1;
}

Colormap *
BrowserScreenInstalledColormap(int screen)
{
    return screen == 0 ? &x11wasm_browserDisplay.installedColormap :
            &x11wasm_browserDisplay.extraInstalledColormaps[screen - 1];
}

static void
BrowserCopyScreenDepths(X11WasmDisplayState *state, Screen *screen)
{
    Depth *defaults = state->screen.depths;
    VisualID rootVisual = state->screen.root_visual->visualid;
    screen->depths = ckalloc((size_t)screen->ndepths * sizeof(Depth));
    for (int d = 0; d < screen->ndepths; d++) {
        Depth *depth = &screen->depths[d];
        *depth = defaults[d];
        if (!depth->nvisuals) continue;
        depth->visuals = ckalloc((size_t)depth->nvisuals * sizeof(Visual));
        for (int j = 0; j < depth->nvisuals; j++) {
            Visual *visual = &depth->visuals[j];
            *visual = defaults[d].visuals[j];
            if (visual->visualid == rootVisual) screen->root_visual = visual;
            visual->visualid = state->nextXId++;
        }
    }
}

static void
BrowserSelectScreenVisual(Screen *screen, int visualClass)
{
    if (visualClass == -1 || screen->root_visual->c_class == visualClass) return;
    for (int d = 0; d < screen->ndepths; d++) {
        Depth *depth = &screen->depths[d];
        for (int v = 0; v < depth->nvisuals; v++) {
            Visual *visual = &depth->visuals[v];
            if (visual->c_class == visualClass) {
                screen->root_visual = visual;
                screen->root_depth = depth->depth;
                screen->white_pixel = (1UL << depth->depth) - 1UL;
                return;
            }
        }
    }
}

static void
BrowserInitScreens(X11WasmDisplayState *state)
{
    int count = X11WasmJsScreenCount();
    if (count < 1 || count > 255) abort();
    Screen *screens = &state->screen;
    if (count > 1) {
        screens = ckalloc((size_t)count * sizeof(Screen));
        state->extraInstalledColormaps = ckalloc((size_t)(count - 1) * sizeof(Colormap));
    }
    state->display.screens = screens;
    state->display.nscreens = count;
    for (int i = 0; i < count; i++) {
        Screen *screen = &screens[i];
        *screen = state->screen;
        X11WasmResource *root = &state->rootResource;
        if (i != 0) {
            BrowserCopyScreenDepths(state, screen);
            screen->root = state->nextXId++;
            screen->cmap = state->nextXId++;
            root = ckalloc(sizeof(*root));
            *root = state->rootResource;
            root->id = screen->root;
            root->screen = i;
            root->nextPtr = state->resourceList;
            state->resourceList = root;
        }
        BrowserSelectScreenVisual(screen, X11WasmJsScreenVisualClass(i));
        root->atts.colormap = screen->cmap;
        root->depth = screen->root_depth;
        root->visual = screen->root_visual;
        X11WasmResource *map = ckalloc(sizeof(*map));
        *map = (X11WasmResource){.id = screen->cmap, .type = X11_WASM_RESOURCE_COLORMAP,
                .display = &state->display, .screen = i, .depth = root->depth,
                .visual = root->visual, .colormapInstalled = True, .nextPtr = state->resourceList};
        state->resourceList = map;
        BrowserInitDefaultColorCells(map, screen);
        *BrowserScreenInstalledColormap(i) = screen->cmap;
    }
    for (int i = 0; i < count; i++) {
        Screen *screen = &screens[i];
        if (i != 0) {
            screen->default_gc = BrowserCreateScreenGC(screen);
        } else {
            screen->default_gc->foreground = screen->black_pixel;
            screen->default_gc->background = screen->white_pixel;
        }
        X11WasmJsInitScreen(i, screen->width, screen->height, screen->root, screen->root_depth);
        screen->backing_store = X11WasmJsHasDrawableCanvas(screen->root) ? Always : NotUseful;
        BrowserResizeScreen(i, X11WasmJsScreenWidth(i), X11WasmJsScreenHeight(i), 0);
        BrowserSyncWindowColormap(BrowserWindowResource(screen->root));
    }
    state->screen = screens[0];
}

void
BrowserInitDisplay(void)
{
    X11WasmDisplayState *state = &x11wasm_browserDisplay;

    if (x11wasm_browserDisplayInitialized) {
	return;
    }
    BrowserStartExtensions();
    memset(state, 0, sizeof(*state));

    state->allowedWindowEventMask = X11_WASM_CORE_WINDOW_EVENT_MASK;
    if (X11WasmJsBrowserWheelEvents())
        state->allowedWindowEventMask |= X11_WASM_BROWSER_WHEEL_MASK;
    state->rootWindow = X11_WASM_ROOT_WINDOW;
    state->focusWindow = state->rootWindow;
    state->focusRevertTo = RevertToParent;
    state->focusTime = CurrentTime;
    state->pointerWindow = state->rootWindow;
    state->defaultColormap = 2;
    state->installedColormap = state->defaultColormap;
    state->nextXId = 100;
    state->nextClientSerial = 2;
    state->screenSaverTimeout = X11_WASM_DEFAULT_SCREEN_SAVER_TIMEOUT;
    state->screenSaverInterval = X11_WASM_DEFAULT_SCREEN_SAVER_INTERVAL;
    state->screenSaverPreferBlanking = DefaultBlanking;
    state->screenSaverAllowExposures = DefaultExposures;
    state->keyClickPercent = 0;
    state->bellPercent = 50;
    state->bellPitch = 400;
    state->bellDuration = 100;
    state->ledMask = 0;
    state->globalAutoRepeat = AutoRepeatModeOn;
    memset(state->autoRepeats, 0xff, sizeof(state->autoRepeats));
    state->pointerAccelNumerator = 1;
    state->pointerAccelDenominator = 1;
    state->pointerThreshold = 0;
    state->pointerMapCount = 5;
    state->pointerMap[0] = Button1;
    state->pointerMap[1] = Button2;
    state->pointerMap[2] = Button3;
    state->pointerMap[3] = Button4;
    state->pointerMap[4] = Button5;
    state->hostAccessEnabled = True;

    state->visual.visualid = 1;
    state->visual.c_class = TrueColor;
    state->visual.red_mask = 0xff0000;
    state->visual.green_mask = 0x00ff00;
    state->visual.blue_mask = 0x0000ff;
    state->visual.bits_per_rgb = 8;
    state->visual.map_entries = 256;
    state->indexedVisuals[0] = (Visual){ .visualid = 0x11, .c_class = PseudoColor,
            .bits_per_rgb = 8, .map_entries = 256 };
    state->indexedVisuals[1] = (Visual){ .visualid = 0x12, .c_class = GrayScale,
            .bits_per_rgb = 16, .map_entries = 256 };
    state->indexedVisuals[2] = (Visual){ .visualid = 0x13, .c_class = DirectColor,
            .red_mask = 0xe0, .green_mask = 0x1c, .blue_mask = 0x03,
            .bits_per_rgb = 8, .map_entries = 8 };
    state->defaultGCContext = X11_WASM_DEFAULT_GCONTEXT;

    state->depths[0].depth = 24;
    state->depths[0].nvisuals = 1;
    state->depths[0].visuals = &state->visual;
    state->depths[1].depth = 1; /* Pixmap-only depth. */

    state->depths[2] = (Depth){ .depth = 8, .nvisuals = 3, .visuals = state->indexedVisuals };

    state->pixmapFormats[0].depth = 1;
    state->pixmapFormats[0].bits_per_pixel = 1;
    state->pixmapFormats[0].scanline_pad = 32;
    state->pixmapFormats[1].depth = 24;
    state->pixmapFormats[1].bits_per_pixel = 32;
    state->pixmapFormats[1].scanline_pad = 32;
    state->pixmapFormats[2] = (ScreenFormat){ .depth = 8, .bits_per_pixel = 8, .scanline_pad = 32 };

    state->screen.display = &state->display;
    state->screen.root = state->rootWindow;
    state->screen.width = X11_WASM_DEFAULT_SCREEN_WIDTH;
    state->screen.height = X11_WASM_DEFAULT_SCREEN_HEIGHT;
    state->screen.mwidth = BrowserScreenMillimeters(state->screen.width);
    state->screen.mheight = BrowserScreenMillimeters(state->screen.height);
    state->screen.ndepths = 3;
    state->screen.depths = state->depths;
    state->screen.root_depth = 24;
    state->screen.root_visual = &state->visual;
    state->screen.cmap = state->defaultColormap;
    state->screen.white_pixel = 0xffffff;
    state->screen.black_pixel = 0x000000;
    state->screen.max_maps = 1;
    state->screen.min_maps = 1;
    state->screen.backing_store = NotUseful;
    state->screen.save_unders = False;

    state->display.fd = 0;
    state->display.proto_major_version = X_PROTOCOL;
    state->display.proto_minor_version = X_PROTOCOL_REVISION;
    state->display.vendor = (char *)"x11.wasm";
    state->display.resource_alloc = X11WasmAllocXId;
    state->display.byte_order = LSBFirst;
    state->display.bitmap_unit = 32;
    state->display.bitmap_pad = 32;
    state->display.bitmap_bit_order = LSBFirst;
    state->display.nformats = 3;
    state->display.pixmap_format = state->pixmapFormats;
    state->display.max_request_size = 65535U;
    state->display.motion_buffer = X11_WASM_MOTION_BUFFER_SIZE;
    state->display.release = 1;
    state->display.display_name = (char *)"browser";
    state->display.default_screen = 0;
    state->display.nscreens = 1;
    state->display.screens = &state->screen;
    state->display.min_keycode = 8;
    state->display.max_keycode = 255;
    BrowserInitKeyboardMap(state);

    BrowserInitGC(&state->defaultGC);
    state->screen.default_gc = &state->defaultGC.values;

    state->rootResource.id = state->rootWindow;
    state->rootResource.type = X11_WASM_RESOURCE_WINDOW;
    state->rootResource.display = &state->display;
    state->rootResource.width = (unsigned int)state->screen.width;
    state->rootResource.height = (unsigned int)state->screen.height;
    state->rootResource.depth = (unsigned int)state->screen.root_depth;
    state->rootResource.c_class = InputOutput;
    state->rootResource.mapped = 1;
    state->rootResource.visibilityState = VisibilityUnobscured;
    state->rootResource.visual = state->screen.root_visual;
    state->rootResource.atts.colormap = state->defaultColormap;
    state->rootResource.atts.bit_gravity = ForgetGravity;
    state->rootResource.atts.win_gravity = NorthWestGravity;
    state->rootResource.atts.backing_store = NotUseful;
    state->rootResource.atts.backing_planes = ~0UL;
    state->resourceList = &state->rootResource;

    x11wasm_browserDisplayInitialized = 1;
    BrowserInitScreens(state);
}
