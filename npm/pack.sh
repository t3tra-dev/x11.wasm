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
mkdir -p "$stage/lib" "$stage/js" "$stage/protocol" "$stage/extensions" "$stage/xt/direct"
cp build/emscripten/libx11wasm{,-core}.a "$stage/lib/"
for feature in big-requests shape xinput xtest screensaver x11-wasm; do
    cp "build/emscripten/libx11wasm-$feature.a" "$stage/lib/"
    cp build/browser/extensions/"$feature".{js,d.ts,wasm} "$stage/extensions/"
done
cp build/browser/extensions/descriptor.{js,d.ts} "$stage/extensions/"
cp build/emscripten/js/emscripten/library.js build/emscripten/js/browser/dom.js "$stage/js/"
cp build/browser/{index,core,client}.{js,d.ts} build/browser/x11-{server,core}.{mjs,wasm} "$stage/"
cp -R build/xt-client/{include,lib,licenses} "$stage/xt/"
cp -R build/xt-direct-client/{include,lib} "$stage/xt/direct/"
cp -R build/protocol-client/include build/protocol-client/lib build/protocol-client/licenses "$stage/protocol/"
cp src/protocol-client/device.js "$stage/protocol/"

cd "$stage"
npm pkg set "version=$version" "gitHead=$revision"
npm pack --ignore-scripts --pack-destination "$output"
