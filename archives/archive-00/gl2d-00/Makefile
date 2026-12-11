game.exe: game.c gl2d.c
	gcc game.c gl2d.c -o game.exe \
	-I. -I../SDL2/include -I../SDL2/include/SDL2 \
	-L. -L../SDL2/bin \
	-lSDL2

clean:
	rm game.exe

