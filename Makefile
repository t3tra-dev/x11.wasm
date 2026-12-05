NINJA ?= ninja
NINJA_FILE ?= build.ninja
PLAYWRIGHT ?= npx playwright

.PHONY: all x11wasm lib browser typecheck typecheck-js compile_commands compile-commands protocol-sdk test-protocol test clean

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

test: browser
	$(PLAYWRIGHT) test -c playwright.config.js

clean:
	$(NINJA) -f $(NINJA_FILE) -t clean
