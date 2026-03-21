set(TEST_SOURCES
  test_configsettings_load.cpp
  test_configsettings_save.cpp
  test_dockerdaemon_queue.cpp
  test_dockerdaemon_safety.cpp
  test_dockerdaemon_lifecycle.cpp
  test_trayitem_basic.cpp
  test_trayitem_menu.cpp
  test_trayitem_options.cpp
  test_dockerdaemon_trayfactory_injection.cpp
  test_dockerdaemon_injection.cpp
  test_trayitem_toggle_actions.cpp
  test_configsettings_autodock.cpp
  test_dockerdaemon_shouldautodock.cpp
  test_dockerdaemon_autodock_flags.cpp
  test_dockerdaemon_shortcut_retry.cpp
)

find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test Core Widgets DBus)

foreach(src IN LISTS TEST_SOURCES)
  get_filename_component(name ${src} NAME_WE)
  add_executable(${name} ${src})
  target_link_libraries(${name} WKDockerCore
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::DBus
    Qt${QT_VERSION_MAJOR}::Test)
  add_test(NAME ${name} COMMAND ${name})
endforeach()
