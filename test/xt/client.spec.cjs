const { test, expect } = require("@playwright/test");

test("an Xt shell processes timers, alternate inputs, signals and events on a second display", async ({ page }) => {
  await page.goto("/");
  const observed = await page.evaluate(async () => {
    const { createX11Server } = await import("/core.js");
    const { default: createClient } = await import("/xt-test.mjs");
    const server = await createX11Server();
    const client = await server.connectClient(createClient);
    const peer = await server.connectClient(createClient);
    const shell = client._xt_open();
    if (!shell) return { shell };

    const extensions = client._xt_extension_count();
    const run = name => client.ccall(name, "number", [], [], { async: true });
    client._xt_arm_input();
    const timer = run("xt_timer");
    const firstWrite = await new Promise(resolve => setTimeout(() => resolve(client._xt_write_input()), 0));
    const timerOnly = await timer;
    const pendingInput = await run("xt_wait_input");

    client._xt_arm_input();
    const input = run("xt_wait_input");
    const secondWrite = await new Promise(resolve => setTimeout(() => resolve(client._xt_write_input()), 0));
    const waitedInput = await input;

    const signal = run("xt_wait_signal");
    setTimeout(() => client._xt_notice(), 0);
    const signalSeen = await signal;

    const property = run("xt_wait_property");
    const sent = await new Promise(resolve => setTimeout(() => resolve(peer._xt_change_property(shell)), 0));
    const received = await property;
    client._xt_close();
    return { extensions, firstWrite, timerOnly, pendingInput, secondWrite, waitedInput, signalSeen, sent, received };
  });
  expect(observed).toEqual({
    extensions: 0, firstWrite: 1, timerOnly: 1, pendingInput: 1, secondWrite: 1, waitedInput: 2, signalSeen: 1, sent: 1, received: 1,
  });
});
