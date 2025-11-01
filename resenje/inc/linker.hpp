#include <stdio.h>
#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <algorithm>

using namespace std;

struct AdresaSekcija{
  string sekcija;
  uint32_t adresa;
};

class Linker {


    struct Sekcija {
      string ime;
      int redniBrojSekcije;
      vector<uint8_t> kod;  // kod + bazen literala + bazen simbola
      uint32_t brojac = 0;  // brojac sa bazenom literala i bazenom simbola posle njega
      // nisam jos siguran totalno da li mi trebaju
      uint32_t adresa = 0;

      Sekcija(const string& n, int rb): ime(n), redniBrojSekcije(rb) { }

      Sekcija(): ime(""), redniBrojSekcije(-1) { }
    };


     struct Simbol {
      string ime;
      int redniBrojSimbola;
      string imeSekcije;
      int redniBrojSekcije;
      uint32_t vrednost = 0; // za sada je int
      bool definisan;
      bool globalni;
      bool eksterni;

      Simbol(const string& n, const string& s, int rbs, bool d, bool g, bool e)
      : ime(n), imeSekcije(s), redniBrojSekcije(rbs), definisan(d), globalni(g), eksterni(e) {
        redniBrojSimbola = brojSimbola;
        brojSimbola++;
      }

      Simbol()
      : ime(""), imeSekcije(""), redniBrojSekcije(-1), definisan(false), globalni(false), eksterni(false) {}
    };


    struct RelokacioniRed{    // dodao sam
      int offset;
      int redniBrojSimbola;
      string imeSimbola;
      int addend;
    };


    struct Informacija{    
      uint32_t adresa = 0;
      uint32_t velicina = 0;
      map< string, uint32_t> ofsetiSekcija; // veza izmedju fajla i ofseta

      Informacija(string fajl, int size){
        ofsetiSekcija.emplace(fajl, velicina);
        velicina+= size;
      }
      Informacija(): adresa(0), velicina(0){}
    };


    vector<const char*> inFileNames;
    const char* outFileName;
    vector<AdresaSekcija> adreseSekcija;
    map <string, map<string, Simbol>> tabelaSimbolaPoFajlovima;
    map <string, map<string, Sekcija>> tabelaSekcijaPoFajlovima;
    map <string, map<string, vector<RelokacioniRed>>> tabelaRelokacionihTabelaPoFajlovima;


    map <string, Simbol> novaTabelaSimbola;
    map <string, Sekcija> novaTabelaSekcija;

    map <string, Informacija> mapiraneSekcije;

    static int brojSimbola;
    static uint32_t trenutnaAdresa;
    static bool error;

    public:

    Linker(vector<const char*> i, const char *o, vector<AdresaSekcija> a){
      inFileNames = i;
      outFileName = o;
      adreseSekcija = a;

      novaTabelaSimbola.emplace("UND", Simbol("UND", "", -1, true, false, false)); // dodao sam sekciju u tabelu simbola
      novaTabelaSekcija.emplace("UND", Sekcija("UND", 0)); // napravio sam pocetnu sekciju
    };

    void linker_start();

    void obrada_tabele_sekcija();
    void obrada_tabele_simbola();
    void obrada_relokacionih_tabela();
    void kreiranje_tekstualnog_fajla();

    void kratak_ispis();

};