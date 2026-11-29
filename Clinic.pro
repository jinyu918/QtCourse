QT += widgets sql network
CONFIG += c++17
TARGET = Clinic
TEMPLATE = app

msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += src/main.cpp src/database.cpp src/accounts.cpp src/window.cpp src/patients.cpp src/patienteditor.cpp src/sexdelegate.cpp
HEADERS += src/database.h src/accounts.h src/window.h src/patients.h src/patienteditor.h src/sexdelegate.h
RESOURCES += src/clinic.qrc
