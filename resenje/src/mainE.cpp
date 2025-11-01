#include <stdio.h>
#include <iostream>
#include <vector>
#include <string>
#include <regex>
#include "../inc/emulator.hpp"

using namespace std;

int main(int argc, char* argv[]){

  if(argc != 2){
    cout << "Greska na ulazu se ocekuju 2 argumenta" << endl;
    return -1;
  }

  Emulator emulator(argv[1]);

  emulator.emulator_start();

  return 0;
}