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

# --- Find Qt 6 ---
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Sql
    PrintSupport
    Xml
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
