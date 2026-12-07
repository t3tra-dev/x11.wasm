#ifndef X11_WASM_XTS_XT_ALLOC_ERROR_H
#define X11_WASM_XTS_XT_ALLOC_ERROR_H

#include <stdlib.h>
#include <string.h>

struct xts_allocation {
    struct xts_allocation *next;
};
static struct xts_allocation *xts_allocations;

/* XtNew(char) needs the very last allocation to fail. The oversized XtCalloc
 * in the original fixture can fail before the test ever reaches XtNew. */
static void xts_exhaust_heap(void)
{
    for (size_t size = 1u << 20; size >= sizeof(struct xts_allocation); size /= 2) {
        struct xts_allocation *block;
        while ((block = malloc(size)) != NULL) {
            block->next = xts_allocations;
            xts_allocations = block;
        }
    }
}

static void xts_release_heap(void)
{
    while (xts_allocations) {
        struct xts_allocation *block = xts_allocations;
        xts_allocations = block->next;
        free(block);
    }
}

static void _X_NORETURN xts_observe_alloc_error(String name, String type, String class,
                                                String message, String *args, Cardinal *count)
{
    (void)type;
    (void)class;
    (void)message;
    (void)args;
    (void)count;
    xts_release_heap();
    if (name && strcmp(name, "allocError") == 0) {
        /* Intrinsics 11.10 says fatal error handlers should not return.
         * libXt exits even if a handler returns. AVS also expects NULL. */
        tet_infoline("Observed allocError. Xt's fatal error handler cannot return to check NULL.");
        tet_result(TET_UNTESTED);
    }
    else {
        tet_infoline("Expected allocError from the allocation under test");
        tet_result(TET_FAIL);
    }
    xts_avs_exit(0);
}
#endif
