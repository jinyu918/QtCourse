QT += widgets sql
CONFIG += c++17
TARGET = Clinic
TEMPLATE = app

msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += src/main.cpp src/database.cpp
HEADERS += src/database.h
RESOURCES += src/clinic.qrc
