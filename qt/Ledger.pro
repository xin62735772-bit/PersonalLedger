QT += core gui widgets sql
CONFIG += c++17
TEMPLATE = app
TARGET = Ledger

SOURCES += \
    src/main.cpp \
    src/database.cpp \
    src/models.cpp \
    src/widgets.cpp \
    src/pages.cpp \
    src/mainwindow.cpp

HEADERS += \
    src/database.h \
    src/models.h \
    src/widgets.h \
    src/pages.h \
    src/mainwindow.h \
    src/extras.h

RESOURCES += resources/resources.qrc

win32 {
    CONFIG += windows
}
