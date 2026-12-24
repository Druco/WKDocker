FILES       = WKDocker/contents/code/main.js WKDocker/metadata.json
INSTALL_DIR = /usr/share/kwin/scripts

all: Docker.kwinscript

Docker.kwinscript: ${FILES}
	rm -f $@
	cd WKDocker && zip -r ../$@ contents metadata.json

# System-wide install (run with sudo)
install: Docker.kwinscript
	mkdir -p ${INSTALL_DIR}/WKDocker
	cp -r WKDocker/. ${INSTALL_DIR}/WKDocker/

# Per-user install/upgrade (no sudo). Don't combine with 'install':
# a copy in ~/.local/share/kwin/scripts overrides the system one.
install-user: Docker.kwinscript
	kpackagetool6 --type=KWin/Script -u Docker.kwinscript 2>/dev/null || \
	kpackagetool6 --type=KWin/Script -i Docker.kwinscript

clean:
	rm -f Docker.kwinscript

.PHONY: all install install-user clean
