#ifndef X11_WASM_WIRE_INT_H
#define X11_WASM_WIRE_INT_H

#include "XlibInt.h"
#include <X11/Xproto.h>
#include <X11Wasm/Wire.h>

typedef struct {
    unsigned char *data;
    size_t start, end, capacity;
} WireBuffer;

struct X11WasmWire {
    struct X11WasmWire *next;
    Display *display;
    unsigned long clientId;
    WireBuffer input, output;
    unsigned long sequence;
    uint64_t discardBytes;
    int bigRequests;
    uint32_t base;
    int ready, msb, failed, requestError, closePending;
    unsigned char opcode, minor;
    int delayTimer;
    double resumeTime;
};

uint16_t WireU16(const X11WasmWire *, const unsigned char *);
uint32_t WireU32(const X11WasmWire *, const unsigned char *);
void WirePut16(const X11WasmWire *, unsigned char *, uint16_t);
void WirePut32(const X11WasmWire *, unsigned char *, uint32_t);
int WireAppend(WireBuffer *, const void *, size_t);
unsigned char *WirePacket(X11WasmWire *, size_t);
unsigned char *WireReply(X11WasmWire *, size_t);
unsigned char *WireReplyBeforeEvents(X11WasmWire *, size_t);
void WireError(X11WasmWire *, int, uint32_t);
int WireEvent(X11WasmWire *, unsigned char *, XEvent *, int);
int WireXIWriteEvent(X11WasmWire *, const XEvent *);
void WireXISendEvent(X11WasmWire *, const unsigned char *, size_t);
void WireDrainEvents(X11WasmWire *);
void WireDispatch(X11WasmWire *, const unsigned char *, size_t);
int WireNewID(X11WasmWire *, uint32_t);

/* Offsets are byte offsets in the core protocol encoding. */
#define U16(offset) WireU16(w, p + (offset))
#define I16(offset) ((int16_t)U16(offset))
#define U32(offset) WireU32(w, p + (offset))
#define PUT16(offset, value) WirePut16(w, reply + (offset), (value))
#define PUT32(offset, value) WirePut32(w, reply + (offset), (value))
int WireTail(X11WasmWire *, size_t, size_t, size_t, size_t);
char *WireString(const unsigned char *, size_t);
void WireIDs(X11WasmWire *, const unsigned long *, unsigned, unsigned);
int WireValues(X11WasmWire *, const unsigned char *, size_t, size_t, uint32_t, unsigned,
               uint32_t *);
unsigned char *WireXIReply(X11WasmWire *, size_t);
void WireXIStatus(X11WasmWire *, int);
void WireXI(X11WasmWire *, const unsigned char *, size_t);
void WireXIState(X11WasmWire *, const unsigned char *, size_t);
void WireFonts(X11WasmWire *, const unsigned char *, size_t);
void WireColors(X11WasmWire *, const unsigned char *, size_t);
void WireXTest(X11WasmWire *, const unsigned char *, size_t);
int WireDelayRequest(X11WasmWire *, uint32_t);
void WireControl(X11WasmWire *, const unsigned char *, size_t);
void WireShape(X11WasmWire *, const unsigned char *, size_t);
void WireShapeEvent(X11WasmWire *, unsigned char *, XEvent *, int);
void WireGraphics(X11WasmWire *, const unsigned char *, size_t);
#endif
