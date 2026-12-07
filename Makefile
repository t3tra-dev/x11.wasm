NINJA ?= ninja
NINJA_FILE ?= build.ninja
PLAYWRIGHT ?= npx playwright

.PHONY: all x11wasm lib browser typecheck typecheck-js compile_commands compile-commands protocol-sdk test-protocol test-xts test-xts-direct test-xts-x11 xt-sdk test-xt test-bundlers test clean

all: browser compile_commands

x11wasm lib:
	$(NINJA) -f $(NINJA_FILE) x11wasm

browser:
	$(NINJA) -f $(NINJA_FILE) browser

typecheck typecheck-js:
	$(NINJA) -f $(NINJA_FILE) typecheck_js

compile_commands compile-commands:
	$(NINJA) -f $(NINJA_FILE) compile_commands

protocol-sdk:
	$(NINJA) -f $(NINJA_FILE) protocol-sdk

xt-sdk:
	$(NINJA) -f $(NINJA_FILE) xt-sdk

test-xt:
	$(NINJA) -f $(NINJA_FILE) xt-test
	$(PLAYWRIGHT) test -c test/xt/playwright.config.cjs

test-bundlers:
	$(NINJA) -f $(NINJA_FILE) npm-sdk
	mkdir -p build/npm-test
	bash npm/pack.sh 0.0.0-test build/npm-test
	node test/bundlers/test.mjs build/npm-test/x11.wasm-0.0.0-test.tgz

test-protocol:
	$(NINJA) -f $(NINJA_FILE) protocol-test
	$(PLAYWRIGHT) test -c test/protocol/playwright.config.js

test-xts-x11:
	$(MAKE) test-xts XTS_CATEGORIES="$(basename $(notdir $(filter-out test/xts-direct/intrinsics.txt,$(wildcard test/xts-direct/*.txt))))"

test-xts-direct: test-xts

test-xts: x11wasm
ifeq ($(strip $(XTS_CATEGORIES)),)
	$(NINJA) -f $(NINJA_FILE) build/xt-direct-client/lib/libXt.a
else ifneq ($(filter intrinsics,$(XTS_CATEGORIES)),)
	$(NINJA) -f $(NINJA_FILE) build/xt-direct-client/lib/libXt.a
endif
	@test -n "$(XTS_SRC)" || { echo "Set XTS_SRC to the XTS source directory" >&2; exit 1; }
	python3 tools/build-xts-direct.py --xts-src "$(XTS_SRC)" $(foreach category,$(XTS_CATEGORIES),--category $(category))
	$(PLAYWRIGHT) test -c test/xts-direct/playwright.config.cjs

test: browser
	$(PLAYWRIGHT) test -c playwright.config.js

clean:
	$(NINJA) -f $(NINJA_FILE) -t clean
