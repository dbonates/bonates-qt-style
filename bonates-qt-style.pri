# qmake: include(caminho/para/bonates-qt-style/bonates-qt-style.pri)
QT += widgets
INCLUDEPATH += $$PWD/src
HEADERS += $$PWD/src/panel_style.h $$PWD/src/panels.h \
           $$PWD/src/engines/main_style.h $$PWD/src/engines/alt_style.h $$PWD/src/engines/fonts.h
SOURCES += $$PWD/src/panel_style.cpp $$PWD/src/panels.cpp \
           $$PWD/src/engines/main_style.cpp $$PWD/src/engines/alt_style.cpp $$PWD/src/engines/fonts.cpp
RESOURCES += $$PWD/fonts/bonates_fonts.qrc
