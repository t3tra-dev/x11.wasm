/* Declarations from the upstream input fixtures used by these programs. */
const char *modifiername(int);

#ifdef T_XGetModifierMapping
struct valname { int val; const char *name; };
typedef struct {
    Window oroot;
    int ox, oy;
    Window nroot;
    int nx, ny;
} PointerPlace;
PointerPlace *warppointer(Display *, Window, int, int);
#endif
