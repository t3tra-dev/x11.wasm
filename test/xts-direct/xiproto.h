#if defined(T_ChangeKeyboardDevice) || defined(T_ChangePointerDevice)
void xts_send_change_core(int client, xReq *request);
#define Send_XInput_Req xts_send_change_core
#endif
