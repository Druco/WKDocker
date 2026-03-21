file(MAKE_DIRECTORY "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/dbus-1/services")

# Some CMake setups may not populate CMAKE_INSTALL_BINDIR in this context;
# fall back to "/bin" when the variable is empty so the generated Exec= is
# stable and points to the conventional bindir under the install prefix.
if(DEFINED CMAKE_INSTALL_BINDIR AND NOT "${CMAKE_INSTALL_BINDIR}" STREQUAL "")
  set(_wkdocker_bindir "${CMAKE_INSTALL_BINDIR}")
else()
  set(_wkdocker_bindir "/bin")
endif()

file(WRITE "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/dbus-1/services/org.andtru.wkdocker.service" "[D-BUS Service]\nName=org.andtru.wkdocker\nExec=${CMAKE_INSTALL_PREFIX}${_wkdocker_bindir}/WKDockerApp\n")
