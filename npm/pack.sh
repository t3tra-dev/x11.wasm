#!/usr/bin/env bash
# Run from the built release checkout. Write the npm tarball to an existing directory.
set -euo pipefail

version=${1:?expected a release version}
output=$(cd "${2:?expected an output directory}" && pwd)
packaging=$(cd "$(dirname "$0")" && pwd)
revision=$(git rev-parse HEAD)
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT

cp "$packaging/package.template.json" "$stage/package.json"
cp "$packaging/README.md" "$stage/"
cp -R LICENSE LICENSES THIRD_PARTY_NOTICES.md include "$stage/"
mkdir "$stage/lib" "$stage/js" "$stage/protocol"
cp build/emscripten/libx11wasm.a "$stage/lib/"
cp build/emscripten/js/emscripten/library.js build/emscripten/js/browser/dom.js "$stage/js/"
cp build/browser/{index.js,index.d.ts,x11-server.mjs,x11-server.wasm} "$stage/"
cp -R build/protocol-client/include build/protocol-client/lib build/protocol-client/licenses "$stage/protocol/"
cp src/protocol-client/device.js "$stage/protocol/"

cd "$stage"
npm pkg set "version=$version" "gitHead=$revision"
npm pack --ignore-scripts --pack-destination "$output"
