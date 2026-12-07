// Emscripten resolves SIDE_MODULE symbols in the server's shared namespace.
Module['installX11WasmExtension'] = function (symbol) {
  const installer = resolveGlobalSymbol(symbol).sym;
  if (typeof installer !== 'function') throw new Error('Missing extension installer: ' + symbol);
  return installer();
};
