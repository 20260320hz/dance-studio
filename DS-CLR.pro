QT += core gui widgets multimedia multimediawidgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17
TEMPLATE = app
TARGET   = DS-CLR

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    videoplayerwidget.cpp

HEADERS += \
    mainwindow.h \
    videoplayerwidget.h

# macOS: app bundle + custom Info.plist for camera/microphone permissions
macx {
    QMAKE_INFO_PLIST = Info.plist
}

# Default rules for deployment
qnx:   target.path = /tmp/$${TARGET}/bin
!android:!ios: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
