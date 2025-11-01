#include <stdio.h>
#include <iostream>
#include "../inc/assembler.hpp"

using namespace std;

Assembler* assembler = nullptr;


int main(int argc, char* argv[]){

  if(argc != 4){
    cout << "Greska na ulazu se ocekuje 4 argumenta" << endl;
    return -1;
  }

  string temp = argv[1];
  if(temp != "-o"){
    cout << "Greska na ulazu, -o nije drugi argument" << endl;
    return -1;
  }

  assembler = new Assembler(argv[2], argv[3]);

  assembler->prvi_prolaz();

  return 0;
}