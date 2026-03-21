PREFIX ?= /usr
DESTDIR ?=
BUILD_DIR ?= applet/build

.PHONY: all help build clean install uninstall \
	build-applet build-kwin_script \
	clean-applet clean-kwin_script \
	install-applet install-kwin_script \
	uninstall uninstall-applet uninstall-kwin_script

# Default target - build both components
all: build

help:
	@echo "Usage: make [target] - default target is 'build'"
	@echo ""
	@echo "Build targets:"
	@echo "  build              - build both applet and kwin_script"
	@echo "  build-applet       - build the daemon (cmake + make)"
	@echo "  build-kwin_script  - package the KWin script"
	@echo "  clean              - clean both components"
	@echo "  clean-applet       - clean applet build directory"
	@echo "  clean-kwin_script  - remove Docker.kwinscript"
	@echo ""
	@echo "Install targets:"
	@echo "  install              - install both components (requires root)"
	@echo "  install-applet       - install applet daemon (requires root)"
	@echo "  install-kwin_script  - install KWin script (requires root)"
	@echo ""
	@echo "Uninstall targets:"
	@echo "  uninstall                - uninstall both components"
	@echo "  uninstall-applet        - uninstall applet"
	@echo "  uninstall-kwin_script   - uninstall kwin_script"
	@echo ""
	@echo "Variables:"
	@echo "  PREFIX=$(PREFIX)     install prefix (default: /usr)"
	@echo "  DESTDIR=$(DESTDIR)   staging directory (default: empty)"
	@echo "  BUILD_DIR=$(BUILD_DIR) cmake build directory (default: applet/build)"

# Build both components
build: build-applet build-kwin_script

build-applet:
	@if [ ! -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
	  echo "Configuring applet in $(BUILD_DIR)..."; \
	  cmake -S applet -B "$(BUILD_DIR)"; \
	fi
	cmake --build "$(BUILD_DIR)" --parallel

build-kwin_script:
	$(MAKE) -C kwin_script Docker.kwinscript

# Clean both components
clean: clean-applet clean-kwin_script

clean-applet:
	rm -rf "$(BUILD_DIR)"

clean-kwin_script:
	rm -f kwin_script/Docker.kwinscript

# Install both components
install: install-applet install-kwin_script

install-applet:
	@if [ ! -f "$(BUILD_DIR)/cmake_install.cmake" ]; then \
	  echo "Applet not built. Run: make build-applet"; exit 1; \
	fi
	DESTDIR="$(DESTDIR)" PREFIX="$(PREFIX)" cmake --install "$(BUILD_DIR)"

install-kwin_script:
	$(MAKE) -C kwin_script install PREFIX="$(PREFIX)" DESTDIR="$(DESTDIR)"
	@echo "Verifying kwin_script install..."
	-mkdir -p "$(DESTDIR)$(PREFIX)/share/kwin/scripts" "$(DESTDIR)$(PREFIX)/share/icons/hicolor/128x128/apps"
	-unzip -o -d "$(DESTDIR)$(PREFIX)/share/kwin/scripts" kwin_script/Docker.kwinscript
	-cp -f applet/resources/images/kdocker.png "$(DESTDIR)$(PREFIX)/share/icons/hicolor/128x128/apps/WKDocker.png"

# Uninstall both components
uninstall: uninstall-applet uninstall-kwin_script

uninstall-applet:
	@if [ ! -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
	  echo "Applet build dir '$(BUILD_DIR)' not found or not configured. Run: cmake -S applet -B $(BUILD_DIR)"; exit 1; \
	fi
	DESTDIR="$(DESTDIR)" cmake --build "$(BUILD_DIR)" --target uninstall

uninstall-kwin_script:
	$(MAKE) -C kwin_script uninstall PREFIX="$(PREFIX)" DESTDIR="$(DESTDIR)"
