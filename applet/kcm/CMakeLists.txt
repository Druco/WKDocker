cmake_minimum_required(VERSION 3.16)

# Use AUTOMOC for KCModule (like reference kcm_kwin4_genericscripted)
# This allows moc to see Q_INTERFACES(KPluginFactory) properly

find_package(KF6 QUIET COMPONENTS 
    ConfigWidgets 
    KCMUtils 
)

if(KF6_FOUND)
    message(STATUS "Building KCModule for KF6")
    
    # Source files - moc generated automatically via #include "moc_*.cpp" in .cpp files
    set(configmodule_SRCS
        configmodule.cpp
        appsettingsmodel.cpp
    )

    add_library(kcm_wkdocker MODULE ${configmodule_SRCS})

    target_link_libraries(kcm_wkdocker
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::DBus
        KF6::ConfigWidgets
        KF6::KCMUtils
        KF6::CoreAddons
        WKDockerCore
    )

    # Enable AUTOMOC for this target - processes Q_OBJECT, Q_INTERFACES, etc.
    set_target_properties(kcm_wkdocker PROPERTIES
        AUTOMOC ON
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        PREFIX ""
    )

    install(TARGETS kcm_wkdocker DESTINATION ${KDE_INSTALL_PLUGINDIR}/kwin/effects/configs)
    
    # Install KCModule desktop file for System Settings discovery
    install(FILES kcm_wkdocker.desktop DESTINATION ${KDE_INSTALL_DATADIR}/applications)
else()
    message(STATUS "KF6 not found - KCModule will not be built")
endif()