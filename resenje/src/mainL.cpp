#include <stdio.h>
#include <iostream>
#include <vector>
#include <string>
#include <regex>
#include "../inc/linker.hpp"

using namespace std;



int main(int argc, char* argv[]){

  const char*  outputFile;
  vector<const char*> inputFiles;
  bool hex = false;
  vector<AdresaSekcija> adrese;

  regex placeRegex("-place=([a-zA-Z_][a-zA-Z0-9_]*)@0x([0-9A-Fa-f]+)");
  string arg;

  if(argc < 5){
    cout << "Greska na ulazu se ocekuju barem 5 argumenata" << endl;
    return -1;
  }

  for(int i = 1; i < argc; i++){
    arg = argv[i];

    if(arg == "-o"){
      if(i + 1 < argc){
        outputFile = argv[i+1];
        i++;
      }
      else{
        cout << "Greska - na ulazu se iza -o ocekuje naziv fajla" << endl;
        return -2;
      }
    }
    else if(arg == "-hex"){
      hex = true;
    }
    else if(arg== "-relocatable"){
      cout << "Greska - ne treba se ovo pojaviti za nivo A" << endl;
      return -3;
    } 
    else if(arg.rfind("-place=", 0) == 0){
      smatch match;
        if (regex_match(arg, match, placeRegex)) {
            AdresaSekcija temp;
            temp.sekcija = match[1];
            temp.adresa = stoul(match[2], nullptr, 16);
            adrese.push_back(temp);
        }
    }
    else{
      inputFiles.push_back(argv[i]);
    }
  }

  if(hex == false){
    cout << "Greska - nemamo -hex" << endl;
    return -4;
  }

  Linker linker(inputFiles, outputFile, adrese);

  linker.linker_start();

}