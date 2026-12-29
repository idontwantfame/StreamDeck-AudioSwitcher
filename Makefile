SHELL := /bin/bash

PLUGIN_ID := com.fredemmott.audiooutputswitch.sdPlugin
BUILD_DIR ?= build
STAGE_ROOT ?= $(BUILD_DIR)/stage
STAGE_DIR := $(STAGE_ROOT)/$(PLUGIN_ID)
DIST_DIR ?= dist
PACKAGE_NAME ?= com.fredemmott.audiooutputswitch.streamDeckPlugin
PACKAGE_PATH := $(DIST_DIR)/$(PACKAGE_NAME)

CMAKE ?= cmake
CTEST ?= ctest
BUILD_TYPE ?= Release
GENERATOR ?=

CMAKE_CONFIGURE_ARGS := -S . -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=$(BUILD_TYPE) -DCMAKE_INSTALL_PREFIX="$(abspath $(STAGE_DIR))"
ifneq ($(strip $(GENERATOR)),)
	CMAKE_CONFIGURE_ARGS += -G "$(GENERATOR)"
endif

.PHONY: help check-tools check-platform configure build install package clean test

help:
	@echo "Targets:"
	@echo "  make configure   Configure CMake into $(BUILD_DIR)"
	@echo "  make build       Build plugin binaries and assets"
	@echo "  make install     Install into $(STAGE_DIR)"
	@echo "  make package     Create $(PACKAGE_PATH)"
	@echo "  make clean       Remove build and dist outputs"
	@echo "  make test        Run ctest from $(BUILD_DIR)"
	@echo ""
	@echo "Variables:"
	@echo "  BUILD_TYPE=Release|Debug (default: Release)"
	@echo "  GENERATOR=<CMake generator, e.g. Ninja>"
	@echo "  BUILD_DIR=<build dir> (default: build)"

check-tools:
	@command -v $(CMAKE) >/dev/null || (echo "error: '$(CMAKE)' not found in PATH"; exit 1)

check-platform:
	@case "$$(uname -s)" in \
		Darwin|MINGW*|MSYS*|CYGWIN*|Windows_NT) ;; \
		*) echo "error: unsupported platform '$$(uname -s)'"; \
		   echo "       build this plugin on Windows or macOS (not Linux/WSL)."; \
		   exit 1 ;; \
	esac

configure: check-tools check-platform
	$(CMAKE) $(CMAKE_CONFIGURE_ARGS)

build: configure
	$(CMAKE) --build $(BUILD_DIR) --config $(BUILD_TYPE)

install: build
	rm -rf "$(STAGE_DIR)"
	$(CMAKE) --install $(BUILD_DIR) --config $(BUILD_TYPE)

package: install
	mkdir -p "$(DIST_DIR)"
	$(CMAKE) -E chdir "$(STAGE_ROOT)" $(CMAKE) -E tar cf "$(abspath $(PACKAGE_PATH))" --format=zip "$(PLUGIN_ID)"
	@echo "Created package: $(PACKAGE_PATH)"

test: build
	$(CTEST) --test-dir $(BUILD_DIR) -C $(BUILD_TYPE) --output-on-failure

clean:
	rm -rf "$(BUILD_DIR)" "$(DIST_DIR)"
