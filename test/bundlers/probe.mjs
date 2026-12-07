// Runs in Chromium against a server created by the bundled public API.
export async function probeServers(enable) {
  const servers = await globalThis.startServers(enable);
  return servers.map((server) => {
    const connection = server.openConnection();
    function exchange(packet) {
      if (!connection.write(new Uint8Array(packet.buffer))) throw Error("X11 write failed");
      const bytes = new Uint8Array(connection.pending);
      if (connection.readInto(bytes) !== bytes.length) throw Error("Incomplete X11 reply");
      return new DataView(bytes.buffer);
    }
    function request(major, minor, size) {
      const packet = new DataView(new ArrayBuffer(size));
      packet.setUint8(0, major);
      packet.setUint8(1, minor);
      packet.setUint16(2, size / 4, true);
      return packet;
    }
    const setup = new DataView(new ArrayBuffer(12));
    setup.setUint8(0, 108);
    setup.setUint16(2, 11, true);
    if (exchange(setup).getUint8(0) !== 1) throw Error("X11 setup failed");

    const listing = exchange(request(99, 0, 4));  // ListExtensions
    const extensions = [];
    let offset = 32;
    for (let i = 0; i < listing.getUint8(1); ++i) {
      const length = listing.getUint8(offset++);
      extensions.push(new TextDecoder().decode(new Uint8Array(listing.buffer, offset, length)));
      offset += length;
    }
    const query = request(98, 0, 16);  // QueryExtension
    query.setUint16(4, 5, true);
    new Uint8Array(query.buffer, 8).set(new TextEncoder().encode("SHAPE"));
    const info = exchange(query);
    const present = info.getUint8(8) !== 0;
    const opcode = present ? info.getUint8(9) : 131;  // SHAPE opcode in v0.2.2

    // Observe a direct client's rectangular window and its map event over the wire.
    const display = server.openDisplay();
    const win = display.createWindow({ width: 29, height: 17 });
    const attributes = request(2, 0, 16); // ChangeWindowAttributes
    attributes.setUint32(4, win.id, true);
    attributes.setUint32(8, 1 << 11, true); // CWEventMask
    attributes.setUint32(12, 1 << 17, true); // StructureNotifyMask
    if (exchange(attributes).byteLength) throw Error("Could not select StructureNotifyMask");
    win.map();
    const geometry = request(14, 0, 8);
    geometry.setUint32(4, win.id, true);
    const observed = exchange(geometry);
    if (observed.byteLength !== 64 || observed.getUint8(0) !== 19 ||
        observed.getUint32(8, true) !== win.id || observed.getUint8(32) !== 1) {
      throw Error("Missing MapNotify or GetGeometry reply");
    }
    const size = [observed.getUint16(48, true), observed.getUint16(50, true)];
    const version = exchange(request(opcode, 0, 4));
    let shape;
    if (present) {
      if (version.getUint8(0) !== 1) throw Error("SHAPE QueryVersion failed");
      const set = request(opcode, 1, 24); // Set bounding shape to one rectangle.
      set.setUint32(8, win.id, true);
      for (const [i, value] of [2, 3, 9, 4].entries()) set.setUint16(16 + 2 * i, value, true);
      if (exchange(set).byteLength) throw Error("SHAPE Rectangles failed");
      const get = request(opcode, 8, 12); // GetRectangles
      get.setUint32(4, win.id, true);
      const rects = exchange(get);
      if (rects.getUint8(0) !== 1 || rects.getUint32(8, true) !== 1) {
        throw Error("Expected one bounding rectangle");
      }
      shape = {
        version: [version.getUint16(8, true), version.getUint16(10, true)],
        rect: [32, 34, 36, 38].map(i => rects.getUint16(i, true)),
      };
    } else {
      if (version.getUint8(0) !== 0 || version.getUint8(10) !== opcode) {
        throw Error("Disabled SHAPE accepted an extension request");
      }
      shape = { error: version.getUint8(1) };
    }
    connection.close();
    win.destroy();
    display.close();
    return { extensions: extensions.sort(), size, shape };
  });
}
