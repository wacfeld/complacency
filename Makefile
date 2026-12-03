# determine operating system
OS ?= $(shell echo %OS% 2>/dev/null)  # Fetch %OS% from Windows shell
ifeq ($(OS),Windows_NT)
    IS_WINDOWS:=1
else
    # Not Windows cmd.exe; check via `uname -s` (Unix-like shells)
    # Get OS name (e.g., Linux, Darwin)
    UNAME_S:=$(shell uname -s 2>/dev/null)

    # Detect Unix-like systems (Linux/macOS)
    ifeq ($(UNAME_S),Linux)
        IS_UNIX:=1
    else ifeq ($(UNAME_S),Darwin)  # macOS uses "Darwin"
        IS_UNIX:=1
    # Detect Windows subsystems (MINGW64, CYGWIN, etc.)
    else ifneq ($(filter MINGW%,$(UNAME_S)),)  # Git Bash/MinGW
        IS_WINDOWS:=1
    else ifneq ($(filter CYGWIN%,$(UNAME_S)),)  # Cygwin
        IS_WINDOWS:=1
    else
        # Fallback: Assume Unix-like if unrecognized
        IS_UNIX:=1
    endif
endif

# set operating-system specific flags/variables
ifeq ($(IS_WINDOWS),1)
	RES = app.res
	OSFLAGS = -Llib/win -Iinclude
	LIBDIR=lib/win
	LIBS=*.dll
else
	RES =
	OSFLAGS = -lm -Wl,-rpath='$$ORIGIN/'
	LIBDIR=lib/linux
	LIBS=*.so.0
endif

CC = gcc
CFLAGS = -MMD -Wall -Wshadow -Werror -lSDL3 -lSDL3_image -lSDL3_ttf -lSDL3_mixer ${OSFLAGS}
BUILDDIR=bin
EXEC = ${BUILDDIR}/complacency
OBJECTS = src/complacency.o src/render.o src/layout.o src/chart.o src/game.o src/input.o src/eval.o src/asset.o src/mysdl.o src/draw.o src/parse.o src/log.o src/dict.o src/decide.o src/config.o src/bmp.o src/results.o src/chartdir.o src/keybinds.o src/version.o src/commands.o src/lexer.o src/color.o
DEPENDS = ${OBJECTS:.o=.d}
${EXEC}: ${OBJECTS} ${RES}
	${CC} ${OBJECTS} ${RES} ${CFLAGS} -o ${EXEC}
	cp ${LIBDIR}/${LIBS} ${BUILDDIR}

-include ${DEPENDS}

.PHONY: clean
clean:
	rm ${OBJECTS} ${DEPENDS} ${EXEC} src/version.c ${RES} ${BUILDDIR}/${LIBS} 2> /dev/null || true

# get version number and store in version.c
VERSION := $(shell git describe)
.PHONY: src/version.c
src/version.c: src/version.c.template
	sed -e "s/VERSION/$(VERSION)/g" src/version.c.template > src/version.c

# on windows, give the executable an icon
.PHONY: app.res
app.res: app.rc
	windres app.rc -O coff -o app.res
