#ifndef X11_WASM_XTS_XPROTO_H
#define X11_WASM_XTS_XPROTO_H
/* The public XTS protocol header declares XI helper parameters even when
 * INPUTEXTENSION is disabled. Core protocol tests need only the opaque type. */
typedef struct _XDevice XDevice;
void protostartup(void);
void protocleanup(void);
#endif
