NINJA ?= ninja
NINJA_FILE ?= build.ninja
PLAYWRIGHT ?= npx playwright

.PHONY: all x11wasm lib browser typecheck typecheck-js compile_commands compile-commands protocol-sdk test-protocol test-xts test-xts-direct test clean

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

test-protocol:
	$(NINJA) -f $(NINJA_FILE) protocol-test
	$(PLAYWRIGHT) test -c test/protocol/playwright.config.js

test-xts-direct: x11wasm
	@test -n "$(XTS_SRC)" || { echo "Set XTS_SRC to the XTS source directory" >&2; exit 1; }
	python3 tools/build-xts-direct.py --xts-src "$(XTS_SRC)" $(foreach category,$(XTS_CATEGORIES),--category $(category))
	$(PLAYWRIGHT) test -c test/xts-direct/playwright.config.cjs

test-xts:
	@test -n "$(XTS_SRC)" && test -n "$(XTS_BUILD)" || \
	  { echo "Set XTS_SRC and XTS_BUILD to the XTS source and build directories" >&2; exit 1; }
	$(NINJA) -f ninja/wire-coverage.ninja
	mkdir -p build/xts
	node tools/xts-display.cjs --tcp --font-dir "$(XTS_SRC)/xts5/fonts" --profile build/xts/server.profraw \
	  python3 tools/xts-results.py --baseline "$(XTS_SRC)" "$(XTS_BUILD)" --output build/xts
	llvm-profdata merge -sparse build/xts/server.profraw -o build/xts/server.profdata
	llvm-cov report build/wire-coverage/x11-server.wasm \
	  -instr-profile=build/xts/server.profdata src/libX11/Wire*.c > build/xts/wire-coverage.txt
	cat build/xts/wire-coverage.txt

test: browser
	$(PLAYWRIGHT) test -c playwright.config.js

clean:
	$(NINJA) -f $(NINJA_FILE) -t clean
