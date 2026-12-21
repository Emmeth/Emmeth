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
option(BUILD_TESTING "Build tests" ON)

enable_testing()

# --- Find Qt 6 ---
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    PrintSupport
    Xml
    Svg
)

if(EMMETH_ENABLE_PDF)
    find_package(Qt6 COMPONENTS Pdf PdfWidgets)
    if(NOT Qt6Pdf_FOUND)
        message(WARNING "Qt6::Pdf not found — building without PDF support")
        set(EMMETH_ENABLE_PDF OFF)
    endif()
endif()

# --- Sources ---
set(EMMETH_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    xmlreader.cpp
    xmlreader.h
    bookstore.cpp
    bookstore.h
    aboutDialog.cpp
    aboutDialog.h
    jsonparser.cpp
    jsonparser.h
    settingsdialog.cpp
    settingsdialog.h
    logindialog.cpp
    logindialog.h
    library.cpp
    library.h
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
    biblewindow.h
    biblechooserdialog.cpp
    biblechooserdialog.h
    iconmanager.cpp
    iconmanager.h
    zoomcontroller.cpp
    zoomcontroller.h
)

# --- UI Forms ---
set(EMMETH_FORMS
    mainwindow.ui
    bookstore.ui
)

# --- Resources ---
set(EMMETH_RESOURCES
    icons.qrc
    de-de.qrc
    en-us.qrc
    strings.qrc
    gpl.qrc
    files.qrc
    lucide.qrc
)

# --- macOS bundle configuration ---
if(APPLE)
    set(MACOSX_BUNDLE_ICON_FILE moleskine.icns)
    set(EMMETH_ICON ${CMAKE_CURRENT_SOURCE_DIR}/moleskine.icns)
    set_source_files_properties(${EMMETH_ICON} PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources"
    )
endif()

# --- Executable ---
qt_add_executable(Emmeth
    MACOSX_BUNDLE
    ${EMMETH_SOURCES}
    ${EMMETH_FORMS}
    ${EMMETH_RESOURCES}
    $<$<PLATFORM_ID:Darwin>:${EMMETH_ICON}>
)

# --- Link libraries ---
target_link_libraries(Emmeth PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::PrintSupport
    Qt6::Xml
    Qt6::Svg
)

if(EMMETH_ENABLE_PDF)
    target_link_libraries(Emmeth PRIVATE Qt6::Pdf Qt6::PdfWidgets)
    target_compile_definitions(Emmeth PRIVATE EMMETH_HAS_PDF=1)
endif()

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
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    set(FIXTURES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")

    # XMLReader tests
    qt_add_executable(tst_xmlreader
        tests/tst_xmlreader.cpp
        xmlreader.cpp
        xmlreader.h
    )
    target_link_libraries(tst_xmlreader PRIVATE
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Xml Qt6::Test
    )
    target_compile_definitions(tst_xmlreader PRIVATE FIXTURES_DIR="${FIXTURES_DIR}")
    add_test(NAME XMLReaderTest COMMAND tst_xmlreader)

    # ThemeManager tests
    qt_add_executable(tst_thememanager
        tests/tst_thememanager.cpp
        thememanager.cpp
        thememanager.h
    )
    target_link_libraries(tst_thememanager PRIVATE
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test
    )
    add_test(NAME ThemeManagerTest COMMAND tst_thememanager)

    # Document save tests
    qt_add_executable(tst_documentsave
        tests/tst_documentsave.cpp
    )
    target_link_libraries(tst_documentsave PRIVATE
        Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test
    )
    add_test(NAME DocumentSaveTest COMMAND tst_documentsave)

    # Settings tests
    qt_add_executable(tst_settings
        tests/tst_settings.cpp
    )
    target_link_libraries(tst_settings PRIVATE
        Qt6::Core Qt6::Test
    )
    add_test(NAME SettingsTest COMMAND tst_settings)

    # Navigation tests (GUI stub)
    qt_add_executable(tst_navigation
        tests/tst_navigation.cpp
    )
    target_link_libraries(tst_navigation PRIVATE
        Qt6::Core Qt6::Test
    )
    add_test(NAME NavigationTest COMMAND tst_navigation)

    # TextEditor tests (GUI stub)
    qt_add_executable(tst_texteditor
        tests/tst_texteditor.cpp
    )
    target_link_libraries(tst_texteditor PRIVATE
        Qt6::Core Qt6::Test
    )
    add_test(NAME TextEditorTest COMMAND tst_texteditor)
endif()
