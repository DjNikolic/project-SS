#include <stdio.h>
#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <cstdint>
#include <iomanip>
#include <fstream>

using namespace std;

extern int yyparse();
extern FILE* yyin;
// extern int yydebug;


typedef enum {
  CALL_FUN = 0,  // za CALL
  JUMP = 1, // za JMP 
  BRANCH = 2,  //za BEQ, BNE, BGT
  LOAD = 3,  // za LD 
  LOAD_USLOV = 4,  // za LD sa proveron uslova od 12b
  STORE = 5,  // za LD 
  STORE_USLOV = 6,  // za LD sa proveron uslova od 12b
  WORD_DIR = 7  // za WORD

} pomocniFleg;



typedef enum {
  HALT_kod = 0x00,  // prekida program
  INT_kod = 0x10,  // push status; push pc; cause = 4; status = status&(~0x1); pc = handle;

  CALL_REGDIRPOM_kod = 0x20,  // push pc; pc = gprA + gprB + D;
  CALL_MEM_REGDIRPOM_kod = 0x21,  // push pc; pc = MEM32[gprA + gprB + D];

  JMP_REGDIRPOM_kod = 0x30,  // pc = gprA + D;
  BEQ_REGDIRPOM_kod = 0x31,  // if... pc = gprA + D;
  BNE_REGDIRPOM_kod = 0x32,  // if... pc = gprA + D;
  BGT_REGDIRPOM_kod = 0x33,  // if... pc = gprA + D;
  JMP_MEM_REGDIRPOM_kod = 0x34,  // pc = MEM32[gprA + D];
  BEQ_MEM_REGDIRPOM_kod = 0x35,  // if... pc = MEM32[gprA + D];
  BNE_MEM_REGDIRPOM_kod = 0x36,  // if... pc = MEM32[gprA + D];
  BGT_MEM_REGDIRPOM_kod = 0x37,  // if... pc = MEM32[gprA + D];

  XCHG_kod = 0x40,  // temp = gprB; gprB = gprC; gprC = temp;

  ADD_kod = 0x50,  // gprA = gprB + gprC;
  SUB_kod = 0x51,  // gprA = gprB - gprC;
  MUL_kod = 0x52,  // gprA = gprB * gprC;
  DIV_kod = 0x53,  // gprA = gprB / gprC;

  NOT_kod = 0x60,  // gprA = ~gprB;
  AND_kod = 0x61,  // gprA = gprB & gprC;
  OR_kod = 0x62,  // gprA = gprB | gprC;
  XOR_kod = 0x63,  // gprA = gprB ^ gprC;

  SHL_kod = 0x70,  // gprA = gprB << gprC;
  SHR_kod = 0x71,  // gprA = gprB >> gprC;

  ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
  ST_MEM_REGINDPOM_POSTINK = 0x81,  // gprA = gprA + D; mem32[gprA] = gprC
  ST_MEM_REGINDPOM_kod = 0x82,  // MEM32[MEM32[gprA + gprB + D]] = gprC

  LD_REG_CSR_kod = 0x90,  // gprA = csrB
  LD_REG_REGDIRPOM_kod = 0x91,  // gprA = gprB + D
  LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
  LD_REG_MEM_POSTINK_kod = 0x93,  // gprA = MEM32[gprB]; gprB = gprB + D;
  LD_CSR_REG_kod = 0x94,  // csrA = gprB;
  LD_CSR_CSROR_kod = 0x95,  // csrA = csrB | D
  LD_CSR_REGINDPOM_kod = 0x96,  // csrA = MEM32[gprB + gprC + D];
  LD_CSR_REGIND_POSINK_kod = 0x97,  // csrA = MEM32[gprB]; gprB = gprB + D;
  
} kodInstrukcije;



class Assembler {
  private:


    struct Literal {
      int redniBroj;
      int vrednost = 0;
      string simbol = "";

      Literal(int rb, int v, string s): redniBroj(rb), vrednost(v), simbol(s){}

      Literal(int rb, string s): redniBroj(rb), simbol(s){}

      Literal(int rb, int v): redniBroj(rb), vrednost(v){}
    };


    struct NeizracunljivSimbol {
      string imeSekcije;
      string imeSimbola;
      int brojac;
      pomocniFleg fleg;
      int redniBrojUBazenu = 0;

      NeizracunljivSimbol(string i,string j, int b, pomocniFleg f): imeSekcije(i), imeSimbola(j), brojac(b), fleg(f) {}

      NeizracunljivSimbol(string i,string j, int b, pomocniFleg f, int r): imeSekcije(i), imeSimbola(j), brojac(b), fleg(f), redniBrojUBazenu(r) {}

    };


    struct Sekcija {
      string ime;
      int redniBrojSekcije;
      vector<uint8_t> kod;
      uint32_t brojac = 0;
      vector<NeizracunljivSimbol> tns;
      vector<Literal> bazenLiterala;
      vector<Literal> bazenSimbola;

      Sekcija(const string& n, int rb): ime(n), redniBrojSekcije(rb) { }
    };


    struct Simbol {
      string ime;
      int redniBrojSimbola;
      string imeSekcije;
      int redniBrojSekcije;
      uint32_t vrednost = 0;
      bool definisan;
      bool globalni;
      bool eksterni;
      vector<NeizracunljivSimbol> tns; 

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


    const char *inFileName, *outFileName;  
    map<string, Sekcija> tabelaSekcija;
    map<string, Simbol> tabelaSimbola;
    map<string, vector<RelokacioniRed>> tabelaRelokacionihTabela;    // dodao sam

    static Sekcija* trenutnaSekcija;
    static int brojSimbola;


  public:
    Assembler(const char *o, const char *i){
      outFileName = o;
      inFileName = i;

      tabelaSimbola.emplace("UND", Simbol("UND", "", -1, false, false, false)); // dodao sam sekciju u tabelu simbola
      tabelaSekcija.emplace("UND", Sekcija("UND", 0)); // napravio sam pocetnu sekciju
      trenutnaSekcija = &tabelaSekcija.find("UND")->second;   // postavio sam pocetnu sekciju za trenutnu sekciju
    }

    int GLOBAL_handler(vector<string>& );
    int EXTERN_handler(vector<string>& );
    int SECTION_handler(string);
    int SKIP_handler(int);
    int END_handler();
    int WORD_handler(vector<string>&);
    bool is_number(const string&);
    int LABEL_handler(string);

    void HALT_handler();
    void INT_handler();
    void IRET_handler();


    int CALL_handler(int, int, string, int);
    void RET_handler();
    int JMP_handler(int, int, string, int);
    int BEQ_handler(int, int, int, int, string, int);
    int BNE_handler(int, int, int, int, string, int);
    int BGT_handler(int, int, int, int, string, int);

    int BGT_handler();
    void PUSH_handler(int);
    void POP_handler(int);
    void XCHG_handler(int, int);

    void ADD_handler(int, int);
    void SUB_handler(int, int);
    void MUL_handler(int, int);
    void DIV_handler(int, int);

    void NOT_handler(int);
    void AND_handler(int, int);
    void OR_handler(int, int);
    void XOR_handler(int, int);

    void SHL_handler(int, int);
    void SHR_handler(int, int);
    int LD_handler(int, int, int, string, int);
    int ST_handler(int, int, int, string, int);
    void CSRRD_handler(int, int);
    void CSRWR_handler(int, int);

    void upisi_kod_a_b_c_d(kodInstrukcije, int, int, int, int); 
    void obradiOperandSimbol(string, pomocniFleg);
    void obradiOperandLiteral(int, pomocniFleg);
    void napraviRelokacioniRed(NeizracunljivSimbol);


    int prvi_prolaz(){
      // provere ulaznih argumenata kasnije
      FILE* inputFile = fopen(inFileName, "r");

      if(!inputFile){
        cout << "Greska - ulazni fajl nije moguce otvoriti" <<endl;
        return -1;
      }

      // lekser
      yyin = inputFile;

      // parser
      // yydebug = 1;
      yyparse();

      fclose(inputFile);
      return 0;      
    }


/*
    int temp_handler(int instruction, int lineCount){
      cout << instruction << " na liniji " << lineCount << endl;
      return 1;
    }
*/

};