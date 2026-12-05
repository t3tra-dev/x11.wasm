// @ts-check

/**
 * Resize the emulated screen and viewport while the OS window is fullscreen.
 * @param {import('@playwright/test').CDPSession} session
 * @param {number} width
 * @param {number} height
 */
async function resizeFullscreenViewport(session, width, height) {
  await session.send("Emulation.setDeviceMetricsOverride", {
    width, height, screenWidth: width, screenHeight: height, deviceScaleFactor: 1, mobile: false,
  });
}

module.exports = { resizeFullscreenViewport };
