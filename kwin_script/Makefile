
FILES := $(shell cd $(dir $(firstword $(MAKEFILE_LIST))) && find WKDocker -type f | sed 's|^\./||')

PREFIX ?= /usr
DESTDIR ?=
INSTALL_DIR := $(DESTDIR)$(PREFIX)/share/kwin/scripts
ICON_SOURCE := ../applet/resources/images/kdocker.png
ICON_DIR := $(DESTDIR)$(PREFIX)/share/icons/hicolor/128x128/apps
ICON_FILE := $(ICON_DIR)/WKDocker.png

.PHONY: Docker.kwinscript install
Docker.kwinscript: ${FILES}
	rm -f $@
	zip -r $@ WKDocker

install: Docker.kwinscript
	mkdir -p "${INSTALL_DIR}"
	# Remove previous install to make install idempotent
	rm -rf "${INSTALL_DIR}/WKDocker"
	unzip -q -d "${INSTALL_DIR}" Docker.kwinscript

	# Install desktop icon for the script (hicolor theme)
	mkdir -p "${ICON_DIR}"
	cp -f "${ICON_SOURCE}" "${ICON_FILE}"

.PHONY: uninstall
uninstall:
	# Remove the installed script directory and icon
	rm -rf "${INSTALL_DIR}/WKDocker"
	rm -f "${ICON_FILE}"
