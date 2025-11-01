#include <stdio.h>
#include <iostream>
#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <sys/mman.h>
#include <iomanip>


using namespace std;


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


class Emulator{

  struct Sekcija{
    uint32_t adresa;
    uint32_t brojac;
    vector<uint8_t> kod;
  };

  const char* inFileName;
  vector<Sekcija> sekcije;

  void* memorija;
  uint32_t gpr[16];
  uint32_t csr[3];
  bool radi;

  public:

    Emulator(const char *i){
      inFileName = i;
    };

    void emulator_start();
    void obrada_sledece_naredbe();

};