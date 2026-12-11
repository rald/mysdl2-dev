game.exe: game.c gl2d.c gl2d.h
	gcc game.c gl2d.c -o game.exe \
	-I. -I../SDL2/include -I../SDL2/include/SDL2 \
	-L. -L../SDL2/bin -L../SDL2/lib \
	-lmingw32 -lSDL2main -lSDL2 -mwindows

clean:
	rm -f game.exe
