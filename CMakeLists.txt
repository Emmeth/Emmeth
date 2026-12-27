cmake_minimum_required(VERSION 3.19)

project(Emmeth
    VERSION 0.2.0
    DESCRIPTION "Cross-platform Bible study software"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 6 auto-generators
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# --- Options ---
option(EMMETH_ENABLE_PDF "Enable PDF support (requires Qt6::Pdf)" OFF)

# Provides the BUILD_TESTING option (default ON) and enables CTest.
include(CTest)

# --- Find Qt 6 ---
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    PrintSupport
    Xml
    Svg
    LinguistTools
)

find_package(ZLIB REQUIRED)

if(EMMETH_ENABLE_PDF)
    find_package(Qt6 COMPONENTS Pdf PdfWidgets)
    if(NOT Qt6Pdf_FOUND)
        message(WARNING "Qt6::Pdf not found — building without PDF support")
        set(EMMETH_ENABLE_PDF OFF)
    endif()
endif()

# --- Sources ---
# Everything except main.cpp is built into a static library that is
# shared by the application and the tests.
set(EMMETH_SOURCES
    mainwindow.cpp
    mainwindow.h
    xmlreader.cpp
    xmlreader.h
    librarydialog.cpp
    librarydialog.h
    aboutDialog.cpp
    aboutDialog.h
    jsonparser.cpp
    jsonparser.h
    settingsdialog.cpp
    settingsdialog.h
    logindialog.cpp
    logindialog.h
    texteditor.cpp
    texteditor.h
    sqldatabase.cpp
    sqldatabase.h
    reference.cpp
    reference.h
    search.cpp
    search.h
    searchresultitem.cpp
    searchresultitem.h
    thememanager.cpp
    thememanager.h
    pathmanager.cpp
    pathmanager.h
    documentio.cpp
    documentio.h
    resourceregistry.cpp
    resourceregistry.h
    defaultbiblesettings.cpp
    defaultbiblesettings.h
    biblewindow.cpp
    biblepassage.cpp
    documentimporter.cpp
    documentexporter.cpp
    documentprinter.cpp
    printdialog.cpp
    printsettings.cpp
    wordbridge.cpp
    biblewindow.h
    biblepassage.h
    documentimporter.h
    documentexporter.h
    documentprinter.h
    printdialog.h
    printsettings.h
    wordbridge.h
    biblechooserdialog.cpp
    biblechooserdialog.h
    iconmanager.cpp
    iconmanager.h
    zoomcontroller.cpp
    zoomcontroller.h
    scriptfontsettings.cpp
    scriptfontsettings.h
)

# --- UI Forms ---
set(EMMETH_FORMS
    mainwindow.ui
)

# --- Resources ---
set(EMMETH_RESOURCES
    icons.qrc
    de-de.qrc
    en-us.qrc
    strings.qrc
    gpl.qrc
    files.qrc
)

# --- macOS bundle configuration ---
if(APPLE)
    set(MACOSX_BUNDLE_ICON_FILE moleskine.icns)
    set(EMMETH_ICON ${CMAKE_CURRENT_SOURCE_DIR}/moleskine.icns)
    set_source_files_properties(${EMMETH_ICON} PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
endif()

# --- Core library ---
qt_add_library(emmeth_core STATIC
    ${EMMETH_SOURCES}
    ${EMMETH_FORMS}
)
target_include_directories(emmeth_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(emmeth_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
    Qt6::Xml
    Qt6::Svg
    ZLIB::ZLIB
)

# Lucide icons (ISC/MIT, see assets/icons/lucide/LICENSE). qt_add_resources
# keeps the resources linked even though the library is static.
qt_add_resources(emmeth_core "lucide_icons"
    PREFIX "/icons/lucide"
    BASE "assets/icons/lucide"
    FILES
        assets/icons/lucide/book-open.svg
        assets/icons/lucide/book-plus.svg
        assets/icons/lucide/chevron-left.svg
        assets/icons/lucide/chevron-right.svg
        assets/icons/lucide/clipboard-paste.svg
        assets/icons/lucide/copy.svg
        assets/icons/lucide/file-plus.svg
        assets/icons/lucide/folder-open.svg
        assets/icons/lucide/printer.svg
        assets/icons/lucide/redo-2.svg
        assets/icons/lucide/save.svg
        assets/icons/lucide/scissors.svg
        assets/icons/lucide/search.svg
        assets/icons/lucide/settings.svg
        assets/icons/lucide/undo-2.svg
        assets/icons/lucide/zoom-in.svg
        assets/icons/lucide/zoom-out.svg
)

if(EMMETH_ENABLE_PDF)
    target_link_libraries(emmeth_core PUBLIC Qt6::Pdf Qt6::PdfWidgets)
    target_compile_definitions(emmeth_core PUBLIC EMMETH_HAS_PDF=1)
endif()

# --- Executable ---
qt_add_executable(Emmeth
    MACOSX_BUNDLE
    main.cpp
    ${EMMETH_RESOURCES}
    $<$<PLATFORM_ID:Darwin>:${EMMETH_ICON}>
)

target_link_libraries(Emmeth PRIVATE emmeth_core)

# --- Translations ---
set(TS_FILES
    translations/emmeth_de.ts
)
qt_add_translations(Emmeth
    TS_FILES ${TS_FILES}
    RESOURCE_PREFIX "/translations"
    LUPDATE_OPTIONS -no-obsolete
)

# --- macOS bundle properties ---
if(APPLE)
    set_target_properties(Emmeth PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.emmeth.app"
        MACOSX_BUNDLE_BUNDLE_NAME "Emmeth"
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
    )
endif()

# --- Windows resource file ---
if(WIN32)
    target_sources(Emmeth PRIVATE emmethapp.rc)
endif()

# --- Install ---
install(TARGETS Emmeth
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# --- Tests ---
# Qt Test executables registered with CTest. Every test runs on the
# offscreen platform, uses temporary directories and isolated QSettings
# (see tests/testsupport.h) and never scans the developer's library.
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    set(FIXTURES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

    function(emmeth_add_test name source)
        qt_add_executable(${name} ${source} tests/testsupport.h)
        target_link_libraries(${name} PRIVATE emmeth_core Qt6::Test)
        target_compile_definitions(${name} PRIVATE FIXTURES_DIR="${FIXTURES_DIR}"
                                                   ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
        set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE)
        add_test(NAME ${ARGN} COMMAND ${name})
        set_tests_properties(${ARGN} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;EMMETH_NO_LIBRARY_AUTODETECT=1"
            TIMEOUT 120
        )
    endfunction()

    emmeth_add_test(tst_xmlreader          tests/tst_xmlreader.cpp          XMLReaderTest)
    emmeth_add_test(tst_navigation         tests/tst_navigation.cpp         NavigationTest)
    emmeth_add_test(tst_biblewindow        tests/tst_biblewindow.cpp        BibleWindowTest)
    emmeth_add_test(tst_printexport        tests/tst_printexport.cpp        PrintExportTest)
    emmeth_add_test(tst_mainwindow         tests/tst_mainwindow.cpp         MainWindowTest)
    emmeth_add_test(tst_assets             tests/tst_assets.cpp             AssetsTest)
    emmeth_add_test(tst_documentsave       tests/tst_documentsave.cpp       DocumentSaveTest)
    emmeth_add_test(tst_htmlroundtrip      tests/tst_htmlroundtrip.cpp      HtmlRoundtripTest)
    emmeth_add_test(tst_pathmanager        tests/tst_pathmanager.cpp        PathManagerTest)
    emmeth_add_test(tst_thememanager       tests/tst_thememanager.cpp       ThemeManagerTest)
    emmeth_add_test(tst_zoom               tests/tst_zoom.cpp               ZoomTest)
    emmeth_add_test(tst_defaultbiblesettings tests/tst_defaultbiblesettings.cpp DefaultBibleSettingsTest)
    emmeth_add_test(tst_iconmanager        tests/tst_iconmanager.cpp        IconManagerTest)
    emmeth_add_test(tst_texteditor         tests/tst_texteditor.cpp         TextEditorTest)
    emmeth_add_test(tst_settings           tests/tst_settings.cpp           SettingsTest)
endif()
