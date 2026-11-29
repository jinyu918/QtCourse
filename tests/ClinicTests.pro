QT += testlib widgets sql network
CONFIG += testcase console c++17
TARGET = ClinicTests
TEMPLATE = app

msvc: QMAKE_CXXFLAGS += /utf-8

SRC = ../src
INCLUDEPATH += $$SRC
SOURCES += clinic_test.cpp $$SRC/database.cpp $$SRC/accounts.cpp $$SRC/window.cpp \
    $$SRC/patients.cpp $$SRC/patienteditor.cpp $$SRC/sexdelegate.cpp
HEADERS += $$SRC/patients.h
RESOURCES += $$SRC/clinic.qrc
