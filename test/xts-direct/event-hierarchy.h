/* The final sentinel in the upstream XSendEvent type table is excluded by
 * its core-event tests. XGE is outside the direct ABI's event range. */
#if defined(T_XSendEvent) && !defined(GenericEvent)
#define GenericEvent 35
#endif
