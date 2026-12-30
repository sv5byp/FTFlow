!linux {
# Windows x64 GNU build: link the binary RCC, rather than compiling millions
# of byte literals. Other toolchains retain Qt's standard resource compiler.
win32-g++:contains(QT_ARCH, x86_64) {
    SOURCES += $$PWD/embedded213.cpp
    isEmpty(QMAKE_RCC): QMAKE_RCC = $$[QT_HOST_BINS]/rcc.exe
    isEmpty(QMAKE_OBJCOPY): QMAKE_OBJCOPY = objcopy.exe
    ftflow_bundle213.target = build/upgrade213_blob.o
    ftflow_bundle213.depends = $$PWD/embedded213.pri $$PWD/bundle.qrc $$files($$PWD/payload/*, true)
    ftflow_bundle213.commands = $$QMAKE_RCC -binary -compress-algo zlib -compress 9 -threshold 0 $$PWD/bundle.qrc -o build/upgrade213.rcc && cd build && $$QMAKE_OBJCOPY -I binary -O pe-x86-64 -B i386:x86-64 --rename-section .data=.rdata,alloc,load,readonly,data,contents upgrade213.rcc upgrade213_blob.o
    QMAKE_EXTRA_TARGETS += ftflow_bundle213
    PRE_TARGETDEPS += build/upgrade213_blob.o
    LIBS += build/upgrade213_blob.o
} else {
    RESOURCES += $$PWD/bundle.qrc
}

}
