
FILES := $(shell cd $(dir $(firstword $(MAKEFILE_LIST))) && find WKDocker -type f | sed 's|^\./||')

PREFIX ?= /usr
DESTDIR ?=
INSTALL_DIR := $(DESTDIR)$(PREFIX)/share/kwin/scripts
# Try multiple standard KDE icon locations, fall back gracefully
ICON_SOURCE_1 := /usr/share/icons/HighContrast/48x48/actions/window-minimize.png
ICON_SOURCE_2 := /usr/share/icons/breeze/actions/48/window-minimize.svg
ICON_SOURCE_3 := /usr/share/icons/oxygen/48x48/actions/window-minimize.png
ICON_DIR := $(DESTDIR)$(PREFIX)/share/icons/hicolor/128x128/apps
ICON_FILE := $(ICON_DIR)/WKDocker.png

# Helper to find first existing icon
ICON_SOURCE := $(strip $(if $(wildcard $(ICON_SOURCE_1)),$(ICON_SOURCE_1),\
	$(if $(wildcard $(ICON_SOURCE_2)),$(ICON_SOURCE_2),\
	$(if $(wildcard $(ICON_SOURCE_3)),$(ICON_SOURCE_3),))))

.PHONY: Docker.kwinscript install
Docker.kwinscript: ${FILES}
	rm -f $@
	zip -r $@ WKDocker

install: Docker.kwinscript
	mkdir -p "${INSTALL_DIR}"
	# Remove previous install to make install idempotent
	rm -rf "${INSTALL_DIR}/WKDocker"
	unzip -q -d "${INSTALL_DIR}" Docker.kwinscript
	# Install icon for system settings (if icon source exists)
ifneq ($(ICON_SOURCE),)
	mkdir -p "${ICON_DIR}"
	cp -f "${ICON_SOURCE}" "${ICON_FILE}"
endif

.PHONY: uninstall
uninstall:
	# Remove the installed script directory
	rm -rf "${INSTALL_DIR}/WKDocker"
	rm -f "${ICON_FILE}"
