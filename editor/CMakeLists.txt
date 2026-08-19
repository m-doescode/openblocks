qt_standard_project_setup()

qt_add_executable(openblocks-editor)
target_link_libraries(openblocks-editor PRIVATE openblocks::core Qt6::Widgets Qt6::OpenGLWidgets qscintilla::qscintilla miniaudio QCursorConstraints)
target_include_directories(openblocks-editor PRIVATE src)

target_sources(openblocks-editor PRIVATE
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/mainwindow.ui
    src/mainglwidget.h
    src/mainglwidget.cpp
    src/placedocument.h
    src/placedocument.cpp
    src/undohistory.h
    src/undohistory.cpp
    src/panes/explorerview.h
    src/panes/explorerview.cpp
    src/panes/explorermodel.h
    src/panes/explorermodel.cpp
    src/panes/propertiesview.h
    src/panes/propertiesview.cpp
    src/panes/outputtextview.h
    src/panes/outputtextview.cpp
    src/script/scriptdocument.h
    src/script/scriptdocument.cpp
    src/script/commandedit.h
    src/script/commandedit.cpp
    src/aboutdialog.ui
    src/aboutdialog.h
    src/aboutdialog.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/src/license.cpp
)

install(TARGETS openblocks-editor RUNTIME)

if(WIN32)
    # Copy libraries used by Windows
    install(FILES $<TARGET_RUNTIME_DLLS:openblocks-editor> DESTINATION ${CMAKE_INSTALL_BINDIR})
    include(deploywin)
endif()

# License file

file(READ ${CMAKE_SOURCE_DIR}/LICENSE OB_LICENSE_TEXT)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/src/license.cpp.in ${CMAKE_CURRENT_BINARY_DIR}/src/license.cpp @ONLY)