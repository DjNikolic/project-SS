flex: 
	flex -o lexer.cpp ./misc/flex.l 
bison: 
	bison -d -o bison.tab.cpp ./misc/bison.y 
compileA: 
	g++ -o ./tests/assembler lexer.cpp bison.tab.cpp "./src/assembler.cpp" "./src/mainA.cpp" -I./inc -lfl 

compileL: 
	g++ -o ./tests/linker "./src/linker.cpp" "./src/mainL.cpp" -I./inc -lfl 

compileE:
	g++ -o ./tests/emulator "./src/emulator.cpp" "./src/mainE.cpp" -I./inc -lfl 
	
clean: 
	rm -f bison.tab.cpp bison.tab.hpp lexer.cpp

run: flex bison compileA compileL compileE clean 