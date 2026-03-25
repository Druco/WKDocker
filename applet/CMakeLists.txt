cmake_minimum_required(VERSION 3.16)

project(WKDockerApp LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Core Widgets Gui)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets Gui DBus)

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)

include(GNUInstallDirs)

INCLUDE_DIRECTORIES(${Qt${QT_VERSION_MAJOR}Widgets_INCLUDE_DIRS})

# Build core library so tests can link against the same implementation
# Use STATIC library with -fPIC for linking into KCModule
add_library(WKDockerCore STATIC
  dockerdaemon.cpp
  constants.cpp
  trayitem.cpp
  configsettings.cpp
  logging.cpp
  appsettingsmanager.cpp
)
set_target_properties(WKDockerCore PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(WKDockerCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(WKDockerCore
  Qt${QT_VERSION_MAJOR}::Core
  Qt${QT_VERSION_MAJOR}::Widgets
  Qt${QT_VERSION_MAJOR}::DBus
)

# Build KCModule for KDE System Settings integration
# KCModule uses K_PLUGIN_FACTORY_WITH_JSON which handles its own MOC, disable AUTOMOC for it
add_subdirectory(kcm)

add_executable(WKDockerApp main.cpp)
target_link_libraries(WKDockerApp WKDockerCore)

# Default impl sources
target_sources(WKDockerCore PRIVATE
  defaultshortcutinvoker.cpp
  defaulttrayitemfactory.cpp
)

# Enable testing and add test directory if requested
include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()

install(TARGETS WKDockerApp
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Write the D-Bus service file at install time so the Exec= path reflects
# the chosen install prefix and bindir. When users perform a staged install
# with DESTDIR set (eg. DESTDIR="$PWD/stage" cmake --install ...), the
# install-time script will write into $ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/...
install(SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/cmake/install-dbus-service.cmake")

# Provide an uninstall target that removes files listed in the install manifest
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/uninstall.cmake.in"
               "${CMAKE_CURRENT_BINARY_DIR}/uninstall.cmake"
               @ONLY)
add_custom_target(uninstall
                  COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_BINARY_DIR}/uninstall.cmake"
                  COMMENT "Uninstall WKDockerApp (removes files from install_manifest.txt)")
