# Native installer plus a standalone PC setup host.
PYTHON := python3
LOADER ?= $(if $(wildcard third_party/ps5-webkit-remote-loader/installer/common/common.mk),third_party/ps5-webkit-remote-loader,../..)
INSTALLER_COMMON := $(LOADER)/installer/common
include $(INSTALLER_COMMON)/common.mk
SDK := /opt/ps5-payload-sdk
CC := $(SDK)/bin/prospero-clang
STRIP := $(SDK)/bin/prospero-strip
TARGET := $(SDK)/target
CFLAGS := -Os -Wall -ffunction-sections -fdata-sections -Iinclude -I$(INSTALLER_COMMON) -I$(TARGET)/include
LDFLAGS := -Wl,--gc-sections
LIBS := $(TARGET)/lib/libmicrohttpd.a -L$(TARGET)/lib -lpthread \
        -lSceNetCtl -lSceUserService -lSceSystemService -lSceAppInstUtil
SRCS := src/main.c src/http_server.c src/app_background.c src/app_close.c $(INSTALLER_COMMON_SRCS)
ELF := installer.elf
CLOSE_ELF := close_card.elf

# One version per make invocation, including dirty-tree builds.
ifndef BUILD_VERSION
BUILD_VERSION := $(shell $(PYTHON) tools/gen_version.py --print)
endif
export BUILD_VERSION

ifndef BUILD_TITLE
BUILD_TITLE := $(shell $(PYTHON) tools/gen_version.py --title)
endif

# Modular autoloader page carrying autoloader.js (selection orchestrator),
# Wobkot Relapse, autoload.js, autoload.elf, and elfldr.elf.
# All assets are cached individually via AppCache or served via HTTP.
ELFLDR_TAG ?= $(shell git -C third_party/ps5-elfldr describe --tags --always 2>/dev/null || echo v0.27-b57d0e9)
ELFLDR_VIRTUAL := shared/elfldr-ps5-$(ELFLDR_TAG).elf
APP_PAGE := build/autoloader/index.html
HOST_PAGE := build/host/index.html
STAGE := frontend/dist
REGISTRY := include/file_registry.h include/file_registry.c
ICONS := assets/icon0.png assets/icon.ico
# BC7 DDS for the home screen; committed, so the build needs no encoder.
BACKGROUND := assets/pic0.dds
INSTALLER_LOGO := frontend/installer-page/logo.png
HOST_PAYLOAD ?= $(ELF)
PAYLOAD_TAG ?= $(shell git -C third_party/ps5-unified-autoloader describe --tags --always 2>/dev/null || echo v0.1.6-e7093cd)
AUTOLOAD_PAYLOAD_VIRTUAL ?= ps5-unified-autoloader-$(PAYLOAD_TAG).elf

# Payload sent right after the exploit. HyperHEN by default; override for a
# different ELF, for example: make page PAYLOAD_BIN=build/deps/autoload.elf
PAYLOAD_BIN ?= build/deps/hyperhen.elf
PAYLOAD_NAME ?= $(notdir $(PAYLOAD_BIN))
HOST_PAYLOAD_VIRTUAL ?= $(if $(filter-out installer.elf,$(notdir $(HOST_PAYLOAD))),$(notdir $(HOST_PAYLOAD)),relapse-autoloader-installer_v$(BUILD_VERSION).elf)

# Optional cache-repair hardware test builds; use make clean all when changing.
SIMULATE ?= 0
ifneq ($(SIMULATE),0)
CFLAGS += -DINSTALLER_SIMULATE_CACHE_CORRUPTION=$(SIMULATE)
endif

all: $(ELF) $(CLOSE_ELF)

version:
	$(PYTHON) tools/gen_version.py

print-version:
	@echo $(BUILD_VERSION)

test:
	$(PYTHON) tools/test_modular_build.py
	node tools/test_elfldr_check.js
	node tools/test_autoload_payload.js
	node tools/test_installer.js
	node tools/test_selection_flow.js

# Run on Linux or in the SDK container; PS5 services are stubbed.
test-native:
	$(PYTHON) $(LOADER)/tools/installer_common_test.py

icons: $(ICONS) $(INSTALLER_LOGO)
assets/icon0.png: assets/icon.svg tools/gen_icons.py
	$(PYTHON) tools/gen_icons.py
assets/icon.ico: assets/icon0.png
	@test -f $@ || $(PYTHON) tools/gen_icons.py
# Regenerate the home-screen DDS from assets/background.jpg (numpy + Pillow).
pic0:
	$(PYTHON) tools/gen_pic0_dds.py

assets/logo.png: assets/icon-source.png tools/gen_icons.py
	$(PYTHON) tools/gen_icons.py
$(INSTALLER_LOGO): assets/logo.png
	cp $< $@

payload-deps:
	./tools/download_deps.sh

# Modular autoloader page directory carrying autoloader.js first, the Wobkot
# Relapse exploit second, and autoload.js/target ELF last.
page: payload-deps $(CLOSE_ELF)
	@mkdir -p build/autoloader
	$(PYTHON) tools/build_modular_page.py \
	    --output-dir build/autoloader \
	    --loader-dir $(LOADER) \
	    --title "$(BUILD_TITLE)" \
	    --version $(BUILD_VERSION) \
	    --elfldr-name $(notdir $(ELFLDR_VIRTUAL)) \
	    --elfldr-bin build/deps/elfldr.elf \
	    --payload-name $(PAYLOAD_NAME) \
	    --payload-bin $(PAYLOAD_BIN) \
	    --close-elf-name close_card.elf \
	    --close-elf-bin $(CLOSE_ELF)

registry: version page $(INSTALLER_LOGO)
	rm -rf $(STAGE)
	@mkdir -p $(STAGE)/app/$(BUILD_VERSION)
	cp frontend/installer-page/index.html frontend/installer-page/style.css $(INSTALLER_LOGO) $(STAGE)/
	cp assets/background.jpg $(STAGE)/background.jpg
	cp frontend/pointer/index.html $(STAGE)/app/index.html
	cp -R build/autoloader/. $(STAGE)/app/$(BUILD_VERSION)/
	@echo "$(BUILD_VERSION)" > $(STAGE)/VERSION
	$(PYTHON) tools/gen_file_registry.py $(STAGE) $(word 1,$(REGISTRY)) $(word 2,$(REGISTRY))

$(ELF): registry icons $(BACKGROUND) $(SRCS) $(wildcard include/*.h) $(INSTALLER_COMMON_HEADERS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(SRCS) include/file_registry.c $(LIBS)
	$(STRIP) $@

$(CLOSE_ELF): src/close_card.c $(wildcard include/*.h)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< -lSceUserService
	$(STRIP) $@

# The setup host embeds the modular autoloader and installer ELF for PC serving.
host: $(HOST_PAYLOAD) payload-deps assets/icon.ico $(CLOSE_ELF)
	@mkdir -p build/host
	$(PYTHON) tools/build_modular_page.py \
	    --output-dir build/host \
	    --loader-dir $(LOADER) \
	    --title "$(BUILD_TITLE)" \
	    --version $(BUILD_VERSION) \
	    --elfldr-name $(notdir $(ELFLDR_VIRTUAL)) \
	    --elfldr-bin build/deps/elfldr.elf \
	    --payload-name $(HOST_PAYLOAD_VIRTUAL) \
	    --payload-bin $(HOST_PAYLOAD) \
	    --close-elf-name close_card.elf \
	    --close-elf-bin $(CLOSE_ELF)
	$(PYTHON) $(LOADER)/tools/build_host.py \
	    --dir build/host \
	    --version $(BUILD_VERSION) --name "RELAPSE AUTOLOADER BY L92" --output relapse-autoloader-host.py

dev: page
	$(PYTHON) -m http.server 8123 --bind 127.0.0.1 --directory build/autoloader

clean:
	rm -rf $(STAGE) build/autoloader build/host
	rm -f $(ELF) $(CLOSE_ELF) $(REGISTRY) include/wkali_version.h relapse-autoloader-host.py

.PHONY: all version print-version test test-native icons pic0 payload-deps page registry host dev clean
