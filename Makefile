# Build the game with MSYS2 (UCRT64) gcc + raylib.
#   mingw32-make        build cannae.exe
#   mingw32-make run    build and start the game
#   mingw32-make clean  delete cannae.exe and the copied DLLs

CC     = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LIBS   = -lraylib -lopengl32 -lgdi32 -lwinmm

SRC    = src/main.c src/grid.c src/unit.c src/formation.c src/battle.c src/draw.c
HDR    = src/grid.h src/unit.h src/formation.h src/battle.h src/draw.h

# raylib comes as a DLL; copy it (and glfw, which it uses) next to the game
# so cannae.exe also starts with a double-click.
MSYS_BIN = C:/msys64/ucrt64/bin
DLLS     = libraylib.dll glfw3.dll

all: cannae.exe $(DLLS)

cannae.exe: $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LIBS)

$(DLLS):
	cp $(MSYS_BIN)/$@ $@

run: all
	./cannae.exe

clean:
	rm -f cannae.exe $(DLLS)

.PHONY: all run clean
