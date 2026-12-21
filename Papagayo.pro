#-------------------------------------------------
#
# Project created by QtCreator 2014-06-03T18:13:04
#
#-------------------------------------------------

QT       += core gui multimedia network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = Papagayo
TEMPLATE = app

# version shown in About and given to the final version (zip, installer)
PAPAGAYO_VERSION = 3.0
DEFINES += PAPAGAYO_VERSION_NUMBER=$$PAPAGAYO_VERSION


SOURCES += src/main.cpp \
	src/updatecheck.cpp \
    src/mainwindow.cpp \
    src/lipsyncdoc.cpp \
    src/waveformview.cpp \
    src/mouthview.cpp \
    src/audioextractor.cpp \
    src/breakdowndialog.cpp \
    src/frenchbreakdown.cpp \
    src/romancebreakdown.cpp \
    src/minitimeline.cpp \
    src/uilanguage.cpp \
    src/helpwindow.cpp \
    src/theme.cpp \
    src/mouthdock.cpp \
    src/mp3decoder.cpp \
    src/personaldictionary.cpp \
    src/personaldictionarydialog.cpp \
    src/autosync.cpp \
    src/voiceisolator.cpp

INCLUDEPATH += src

# the sources contain accented characters (UTF-8); MinGW and Clang read UTF-8 by default
msvc: QMAKE_CXXFLAGS += /utf-8

win32 {

# libsndfile is provided pre-built for Windows (32 and 64-bit)
contains(QT_ARCH, x86_64) {
	SNDFILE_DIR = $$PWD/libsndfile_1.0.25/x64
} else {
	SNDFILE_DIR = $$PWD/libsndfile_1.0.25/Win32
}
INCLUDEPATH += $$SNDFILE_DIR/include

# the default web browser, for the user guide (AssocQueryString)
LIBS += -lshlwapi

win32-g++ {
	# MinGW (the compiler installed with Qt) links directly against the DLL
	LIBS += $$SNDFILE_DIR/bin/libsndfile-1.dll
} else {
	# Visual Studio uses the import library
	LIBS += -L$$SNDFILE_DIR/lib -llibsndfile-1
}

# copy libsndfile-1.dll next to Papagayo.exe after each build,
# otherwise the program does not start
CONFIG(debug, debug|release) {
	EXE_DIR = $$OUT_PWD/debug
} else {
	EXE_DIR = $$OUT_PWD/release
}
QMAKE_POST_LINK += $$QMAKE_COPY $$shell_quote($$shell_path($$SNDFILE_DIR/bin/libsndfile-1.dll)) $$shell_quote($$shell_path($$EXE_DIR))

# AUTOMATIC SYNCHRONIZATION (Vosk): the small listening program papagayo-vosk.exe is compiled
# (plain C, with the same compiler) into the "vosk" folder next to Papagayo.exe, with libvosk.dll
# and its own runtime DLLs (vosk/win64). They stay in their folder: they differ from Qt's.
NL = $$escape_expand(\\n\\t)
VOSK_OUT = $$shell_path($$EXE_DIR/vosk)
win32-g++ {
	QMAKE_POST_LINK += $$NL if not exist \"$$VOSK_OUT\" mkdir \"$$VOSK_OUT\"
	QMAKE_POST_LINK += $$NL $$QMAKE_CC -O2 -municode -static -o \"$$VOSK_OUT\\papagayo-vosk.exe\" \"$$shell_path($$PWD/vosk/papagayo-vosk.c)\"
	QMAKE_POST_LINK += $$NL copy /y \"$$shell_path($$PWD/vosk/win64)\\*.*\" \"$$VOSK_OUT\" >nul
}

# VOICE ISOLATION (before synchronizing): the small program papagayo-vocals.exe is compiled the same
# way into the "vocals" folder, with onnxruntime.dll (ONNX Runtime, MIT, Microsoft: vocals/win64).
VOCALS_OUT = $$shell_path($$EXE_DIR/vocals)
win32-g++ {
	QMAKE_POST_LINK += $$NL if not exist \"$$VOCALS_OUT\" mkdir \"$$VOCALS_OUT\"
	QMAKE_POST_LINK += $$NL $$QMAKE_CC -O2 -municode -static -I\"$$shell_path($$PWD/vocals/include)\" -o \"$$VOCALS_OUT\\papagayo-vocals.exe\" \"$$shell_path($$PWD/vocals/papagayo-vocals.c)\"
	QMAKE_POST_LINK += $$NL copy /y \"$$shell_path($$PWD/vocals/win64)\\*.*\" \"$$VOCALS_OUT\" >nul
}

# FINAL VERSION (Release only): after each Release build, the folder
#   Version-finale\Papagayo   (in the project folder)
# receives everything Papagayo needs on a PC without Qt: Papagayo.exe, libsndfile,
# the Qt and MinGW DLLs (windeployqt), the examples, the license and a read-me.
# It is also zipped (Papagayo-<version>-portable.zip), and if Inno Setup (6 or 7) is
# installed, the installer Papagayo-<version>-installation.exe is made too.
CONFIG(release, debug|release) {
	PG_VERSION = $$PAPAGAYO_VERSION
	FINAL_ROOT = $$shell_path($$PWD/Version-finale)
	FINAL_DIR = $$shell_path($$PWD/Version-finale/Papagayo)
	WINDEPLOYQT = $$shell_path($$[QT_INSTALL_BINS]/windeployqt.exe)
	# Inno Setup 6 or 7, installed for the user (AppData, the default) or for everyone (Program Files)
	PG_ISS = $$shell_path($$PWD/win/papagayo_installeur.iss)
	NL = $$escape_expand(\n\t)
	QMAKE_POST_LINK += $$NL @echo === Papagayo: final version in $$FINAL_DIR ===
	QMAKE_POST_LINK += $$NL if exist \"$$FINAL_DIR\" rmdir /s /q \"$$FINAL_DIR\"
	QMAKE_POST_LINK += $$NL mkdir \"$$FINAL_DIR\"
	QMAKE_POST_LINK += $$NL copy /y \"$$shell_path($$EXE_DIR/Papagayo.exe)\" \"$$FINAL_DIR\" >nul
	QMAKE_POST_LINK += $$NL copy /y \"$$shell_path($$SNDFILE_DIR/bin/libsndfile-1.dll)\" \"$$FINAL_DIR\" >nul
	QMAKE_POST_LINK += $$NL \"$$WINDEPLOYQT\" --release --no-system-d3d-compiler --no-opengl-sw \"$$FINAL_DIR\Papagayo.exe\"
	QMAKE_POST_LINK += $$NL xcopy /e /i /y /q \"$$shell_path($$PWD/installer/Papagayo/Tutorial Files)\" \"$$FINAL_DIR\Exemples\" >nul
	QMAKE_POST_LINK += $$NL copy /y \"$$shell_path($$PWD/LICENSE)\" \"$$FINAL_DIR\LICENSE.txt\" >nul
	QMAKE_POST_LINK += $$NL copy /y \"$$shell_path($$PWD/win/LISEZMOI.txt)\" \"$$FINAL_DIR\" >nul
	QMAKE_POST_LINK += $$NL xcopy /e /i /y /q \"$$VOSK_OUT\" \"$$FINAL_DIR\\vosk\" >nul
	QMAKE_POST_LINK += $$NL xcopy /e /i /y /q \"$$VOCALS_OUT\" \"$$FINAL_DIR\\vocals\" >nul
	QMAKE_POST_LINK += $$NL if exist \"$$FINAL_ROOT\Papagayo-$$PG_VERSION-portable.zip\" del /q \"$$FINAL_ROOT\Papagayo-$$PG_VERSION-portable.zip\"
	QMAKE_POST_LINK += $$NL cd /d \"$$FINAL_ROOT\" && tar -a -c -f \"Papagayo-$$PG_VERSION-portable.zip\" Papagayo
	QMAKE_POST_LINK += $$NL if exist \"%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe\" (\"%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe\" /Q /DMyAppVersion=$$PG_VERSION \"$$PG_ISS\") else if exist \"C:\Program Files (x86)\Inno Setup 6\ISCC.exe\" (\"C:\Program Files (x86)\Inno Setup 6\ISCC.exe\" /Q /DMyAppVersion=$$PG_VERSION \"$$PG_ISS\") else if exist \"%LOCALAPPDATA%\Programs\Inno Setup 7\ISCC.exe\" (\"%LOCALAPPDATA%\Programs\Inno Setup 7\ISCC.exe\" /Q /DMyAppVersion=$$PG_VERSION \"$$PG_ISS\") else if exist \"C:\Program Files\Inno Setup 7\ISCC.exe\" (\"C:\Program Files\Inno Setup 7\ISCC.exe\" /Q /DMyAppVersion=$$PG_VERSION \"$$PG_ISS\") else if exist \"C:\Program Files (x86)\Inno Setup 7\ISCC.exe\" (\"C:\Program Files (x86)\Inno Setup 7\ISCC.exe\" /Q /DMyAppVersion=$$PG_VERSION \"$$PG_ISS\") else echo Inno Setup not found: no installer, portable zip only
	QMAKE_POST_LINK += $$NL @echo === Papagayo: final version ready ===
}

} else {

SOURCES += \
    libsndfile_1.0.19/aiff.c \
    libsndfile_1.0.19/alaw.c \
    libsndfile_1.0.19/au.c \
    libsndfile_1.0.19/audio_detect.c \
    libsndfile_1.0.19/avr.c \
    libsndfile_1.0.19/broadcast.c \
    libsndfile_1.0.19/caf.c \
    libsndfile_1.0.19/chunk.c \
    libsndfile_1.0.19/command.c \
    libsndfile_1.0.19/common.c \
    libsndfile_1.0.19/dither.c \
    libsndfile_1.0.19/double64.c \
    libsndfile_1.0.19/dwd.c \
    libsndfile_1.0.19/dwvw.c \
    libsndfile_1.0.19/file_io.c \
    libsndfile_1.0.19/flac.c \
    libsndfile_1.0.19/float32.c \
    libsndfile_1.0.19/gsm610.c \
    libsndfile_1.0.19/htk.c \
    libsndfile_1.0.19/ima_adpcm.c \
    libsndfile_1.0.19/ima_oki_adpcm.c \
    libsndfile_1.0.19/interleave.c \
    libsndfile_1.0.19/ircam.c \
    libsndfile_1.0.19/macbinary3.c \
    libsndfile_1.0.19/macos.c \
    libsndfile_1.0.19/mat4.c \
    libsndfile_1.0.19/mat5.c \
    libsndfile_1.0.19/mpc2k.c \
    libsndfile_1.0.19/ms_adpcm.c \
    libsndfile_1.0.19/nist.c \
    libsndfile_1.0.19/ogg.c \
    libsndfile_1.0.19/paf.c \
    libsndfile_1.0.19/pcm.c \
    libsndfile_1.0.19/pvf.c \
    libsndfile_1.0.19/raw.c \
    libsndfile_1.0.19/rf64.c \
    libsndfile_1.0.19/rx2.c \
    libsndfile_1.0.19/sd2.c \
    libsndfile_1.0.19/sds.c \
    libsndfile_1.0.19/sndfile.c \
    libsndfile_1.0.19/strings.c \
    libsndfile_1.0.19/svx.c \
    libsndfile_1.0.19/txw.c \
    libsndfile_1.0.19/ulaw.c \
    libsndfile_1.0.19/voc.c \
    libsndfile_1.0.19/vox_adpcm.c \
    libsndfile_1.0.19/w64.c \
    libsndfile_1.0.19/wav_w64.c \
    libsndfile_1.0.19/wav.c \
    libsndfile_1.0.19/wve.c \
    libsndfile_1.0.19/xi.c \
    libsndfile_1.0.19/G72x/g72x.c \
    libsndfile_1.0.19/G72x/g721.c \
    libsndfile_1.0.19/G72x/g723_16.c \
    libsndfile_1.0.19/G72x/g723_24.c \
    libsndfile_1.0.19/G72x/g723_40.c \
    libsndfile_1.0.19/GSM610/add.c \
    libsndfile_1.0.19/GSM610/code.c \
    libsndfile_1.0.19/GSM610/decode.c \
    libsndfile_1.0.19/GSM610/gsm_create.c \
    libsndfile_1.0.19/GSM610/gsm_decode.c \
    libsndfile_1.0.19/GSM610/gsm_destroy.c \
    libsndfile_1.0.19/GSM610/gsm_encode.c \
    libsndfile_1.0.19/GSM610/gsm_option.c \
    libsndfile_1.0.19/GSM610/long_term.c \
    libsndfile_1.0.19/GSM610/lpc.c \
    libsndfile_1.0.19/GSM610/preprocess.c \
    libsndfile_1.0.19/GSM610/rpe.c \
    libsndfile_1.0.19/GSM610/short_term.c \
    libsndfile_1.0.19/GSM610/table.c \
    libsndfile_1.0.19/g72x_src.c

HEADERS += \
    libsndfile_1.0.19/common.h \
    libsndfile_1.0.19/config.h \
    libsndfile_1.0.19/ima_oki_adpcm.h \
    libsndfile_1.0.19/sf_unistd.h \
    libsndfile_1.0.19/sfconfig.h \
    libsndfile_1.0.19/sfendian.h \
    libsndfile_1.0.19/sndfile.h \
    libsndfile_1.0.19/test_main.h \
    libsndfile_1.0.19/wav_w64.h \
    libsndfile_1.0.19/G72x/g72x_priv.h \
    libsndfile_1.0.19/G72x/g72x.h \
    libsndfile_1.0.19/GSM610/config.h \
    libsndfile_1.0.19/GSM610/gsm.h \
    libsndfile_1.0.19/GSM610/gsm610_priv.h \

INCLUDEPATH += libsndfile_1.0.19

}

HEADERS += src/mainwindow.h \
	src/updatecheck.h \
    src/lipsyncdoc.h \
    src/waveformview.h \
    src/audioextractor.h \
    src/mouthview.h \
    src/pg_config.h \
    src/breakdowndialog.h \
    src/frenchbreakdown.h \
    src/romancebreakdown.h \
    src/minitimeline.h \
    src/uilanguage.h \
    src/helpwindow.h \
    src/theme.h \
    src/mouthdock.h \
    src/mp3decoder.h \
    src/personaldictionary.h \
    src/personaldictionarydialog.h \
    src/minimp3/minimp3.h \
    src/minimp3/minimp3_ex.h \
    src/autosync.h \
    src/voiceisolator.h

FORMS += src/mainwindow.ui \
    src/breakdowndialog.ui

OTHER_FILES += \
    ToDo.txt

RESOURCES += \
    rsrc/help.qrc \
    rsrc/papagayo.qrc

ICON = mac/papagayo.icns

QMAKE_INFO_PLIST = mac/Info.plist

RC_FILE = win/papagayo.rc

OBJECTIVE_SOURCES +=

# interface translations (View > Language): the .ts files are translated with
# Qt Linguist, then compiled to .qm by lrelease and built into the program
TRANSLATIONS = \
    translations/papagayo_fr.ts \
    translations/papagayo_es.ts \
    translations/papagayo_it.ts \
    translations/papagayo_de.ts \
    translations/papagayo_uk.ts \
    translations/papagayo_pt_BR.ts \
    translations/papagayo_nl.ts
