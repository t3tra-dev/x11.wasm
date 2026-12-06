#include "XlibInt.h"

EMSCRIPTEN_KEEPALIVE int
X11WasmTestSetHostAccessControl(int configured)
{
    unsigned char hostAddressOne[4] = {192, 0, 2, 33};
    unsigned char hostAddressTwo[16] = {
	0x20, 0x01, 0x0d, 0xb8, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x42
    };
    XHostAddress hosts[2];
    int result;

    BrowserInitDisplay();
    BrowserResetHostAccessControl();
    if (!configured) {
	return Success;
    }

    memset(hosts, 0, sizeof(hosts));
    hosts[0].family = FamilyInternet;
    hosts[0].length = (int)sizeof(hostAddressOne);
    hosts[0].address = (char *)hostAddressOne;
    hosts[1].family = FamilyInternet6;
    hosts[1].length = (int)sizeof(hostAddressTwo);
    hosts[1].address = (char *)hostAddressTwo;

    result = XDisableAccessControl(&x11wasm_browserDisplay.display);
    if (result != Success) {
	return result;
    }
    return XAddHosts(&x11wasm_browserDisplay.display, hosts, 2);
}
