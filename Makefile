PREFIX ?= /usr
DESTDIR ?=
BUILD_DIR ?= applet/build

.PHONY: help uninstall uninstall-applet uninstall-kwin_script

help:
	@echo "Usage: make [target]"
	@echo "Targets:"
	@echo "  uninstall                - uninstall both components"
	@echo "  uninstall-applet        - uninstall applet (requires BUILD_DIR)"
	@echo "  uninstall-kwin_script   - uninstall kwin_script"

uninstall: uninstall-applet uninstall-kwin_script

uninstall-applet:
	@if [ ! -f "$(BUILD_DIR)/CMakeCache.txt" ]; then \
	  echo "Applet build dir '$(BUILD_DIR)' not found or not configured. Run: cmake -S applet -B $(BUILD_DIR)"; exit 1; \
	fi
	@DESTDIR="$(DESTDIR)" cmake --build "$(BUILD_DIR)" --target uninstall

uninstall-kwin_script:
	@$(MAKE) -C kwin_script uninstall PREFIX="$(PREFIX)" DESTDIR="$(DESTDIR)"
