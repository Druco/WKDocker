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
add_library(WKDockerCore STATIC
  dockerdaemon.cpp
  constants.cpp
  trayitem.cpp
  configsettings.cpp
  resources/resources.qrc
)
target_include_directories(WKDockerCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(WKDockerCore
  Qt${QT_VERSION_MAJOR}::Core
  Qt${QT_VERSION_MAJOR}::Widgets
  Qt${QT_VERSION_MAJOR}::DBus
)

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
set(DBUS_EXECUTABLE "${CMAKE_INSTALL_FULL_BINDIR}/WKDockerApp")
configure_file(dbus-service/org.andtru.wkdocker.service.in
               ${CMAKE_CURRENT_BINARY_DIR}/org.andtru.wkdocker.service
               @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.andtru.wkdocker.service
         DESTINATION ${KDE_INSTALL_DBUSSERVICEDIR})
