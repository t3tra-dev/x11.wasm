#ifndef X11WASM_XIDEVICE_H
#define X11WASM_XIDEVICE_H

#include "XiInt.h"

enum { BrowserXIButtons = 5, BrowserXIAxes = 2 };

void BrowserXIDeviceSetKey(XID id, unsigned int code, int down);
void BrowserXIDeviceSetButton(XID id, unsigned int physical, int down);
void BrowserXIDeviceSetPosition(XID id, int x, int y, Time time);
int BrowserXICoreAxis(int output);
int BrowserXIDeviceAxis(XID id, int axis);
int BrowserXIDeviceMode(XID id);
int BrowserXIDeviceResolution(XID id, int axis);
Window BrowserXIDeviceFocus(XID id);
Window BrowserXIDeviceRawFocus(XID id);
void BrowserXIDeviceRevertFocus(Window window);
void BrowserXIDeviceSnapshot(XID id, XDeviceStateNotifyEvent *event);
unsigned int BrowserXIDeviceModifiers(XID id);
unsigned int BrowserXIDeviceKeyModifiers(XID id, unsigned int keycode);
unsigned int BrowserXIDeviceButton(XID id, unsigned int physical);
unsigned int BrowserXIDeviceButtonState(XID id);
void BrowserXIDeviceReset(void);

/* Keyboard and pointer mappings move with the physical device. */
int BrowserXIDeviceKeyDown(XID id, unsigned int key);
int BrowserXIDeviceButtonDown(XID id, unsigned int physical);
void BrowserXIResetDeviceMaps(void);
void BrowserXISwitchDeviceMaps(XID oldCore, XID newCore);
void BrowserXIDeviceMappingNotify(XID id, int request, int first, int count);

#endif

