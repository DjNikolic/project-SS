  #include "../inc/emulator.hpp"



  void Emulator::emulator_start(){
    // ubacujemo podatke iz ulaznog fajla u memoriju
    uint64_t temp = 1;
    uint64_t size = (temp << 32);
    memorija = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1 , 0);
    if(memorija == MAP_FAILED){
      cout << "INICIJALIZACIJA MEMORIJE NIJE USPELA"<<endl;
      return;
    }

    ifstream in(inFileName, ios::binary);

    int brojRedova;
    in.read((char*)&brojRedova, sizeof(brojRedova));

    for(int red = 0; red < brojRedova; red++){
      // citam sekciju
      Sekcija s;
      in.read((char*)&s.adresa, sizeof(s.adresa));
      in.read((char*)&s.brojac, sizeof(s.brojac));
      s.kod.resize(s.brojac);
      in.read((char*) s.kod.data(), s.brojac);

      cout << "NOVA SEKCIJA:" << hex << s.adresa << " " << s.brojac << endl;

      // upisujem je u memoriju
      for(uint32_t i = 0; i < s.brojac; i++){
        char* temp2 = ((char*)(memorija) + s.adresa + i);
        *temp2 = s.kod[i];
      }
    } 
  
    in.close();

    //inicijalizujemo sve sto nam treba - registre itd
    for(int i = 0; i <14; i++){
      gpr[i] = 0;
    }
    gpr[14] = 0xFFFFFF00; // sp
    gpr[15] = 0x40000000; // pc
    csr[0] &= ~(0x1 << 2); // 
    radi = true;

    while(radi){
      obrada_sledece_naredbe();
    }

    cout << "-----------------------------------------------------------------" << endl;
    cout << "Emulated processor executed halt instruction " << endl;
    cout << "Emulated processor state:  ";
    for(int i = 0; i < 16; i++){
      if(i%4 == 0){
        cout << endl;
      }
      cout  << "r" << dec << setw(1) << i << "=0x" << hex << setw(8) << setfill('0') << gpr[i] << "   ";
    }
    cout << endl;
    
    /*cout << "-----------------------------------------------------------------" << endl;
    for(int i = 0; i < 7; i++){
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + 0x00000030 + 4*i);
      cout  << "v" << dec << setw(1) << i+1 << " = " << dec << *adresa << "   "<<endl;
    }
    cout << endl;*/
    
  }



  void Emulator::obrada_sledece_naredbe(){
    uint32_t* adresaNaredbe = (uint32_t*)((char*)(memorija) + gpr[15]);
    uint32_t naredba = *adresaNaredbe;

    uint8_t temp = naredba >> 24;
    kodInstrukcije kod = (kodInstrukcije) temp;
    int a = (naredba >> 20) & 0x0000000F;
    int b = (naredba >> 16) & 0x0000000F;
    int c = (naredba >> 12) & 0x0000000F;
    int d = naredba & 0x00000FFF;

    if(d & 0x800){  // ovo je poslednji bit
      d -= 0x1000;
    }
    
    //cout << endl;
    //cout << "ADRESA: "<< hex << gpr[15] << " KOD: " << hex << kod << " a = " << a << " / b =  " << b << " / c = " << c << " / d = " << hex << d << " " << dec << d << endl;
    gpr[15]+=4;

    if(kod == HALT_kod){

      radi = false;
    }
    else if(kod == INT_kod){

      // obrnuo sam redosled
      // push pc;
      gpr[14] -= 4;
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[14]);
      *adresa = gpr[15];

      // push status;
      gpr[14] -= 4;
      adresa = (uint32_t*)((char*)(memorija) + gpr[14]);
      *adresa = csr[0];

      // cause = 4;
      csr[2] = 4;

      // status = status&(~0x1)
      csr[0] &= ~(0x1 << 2);

      //pc = handle;
      gpr[15] = csr[1];
    }
    else if(kod == CALL_REGDIRPOM_kod){

      // push pc;
      gpr[14] -= 4;
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[14]);
      *adresa = gpr[15];

      //pc = gprA + gprB + D;
      gpr[15] = gpr[a] + gpr[b] + d;
    }
    else if(kod == CALL_MEM_REGDIRPOM_kod){

      // push pc;
      gpr[14] -= 4;
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[14]);
      *adresa = gpr[15];

      // pc = MEM32[gprA + gprB + D];
      adresa = (uint32_t*)((char*)(memorija) + gpr[a] + gpr[b] + d);
      gpr[15] = *adresa;
    }
    else if(kod == JMP_REGDIRPOM_kod){

      // pc = gprA + D;
      gpr[15] = gpr[a] + d;
    }
    else if(kod == BEQ_REGDIRPOM_kod){

      // if... pc = gprA + D;
      if(gpr[b] == gpr[c]){
        gpr[15] = gpr[a] + d;
      } 
    }
    else if(kod == BNE_REGDIRPOM_kod){

      // if... pc = gprA + D;
      if(gpr[b] != gpr[c]){
        gpr[15] = gpr[a] + d;
      }   
    }
    else if(kod == BGT_REGDIRPOM_kod){

      // if... pc = gprA + D;
      if(gpr[b] > gpr[c]){
        gpr[15] = gpr[a] + d;
      }  
    }
    else if(kod == JMP_MEM_REGDIRPOM_kod){

      // pc = MEM32[gprA + D];
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] + d);
      gpr[15] = *adresa; 
    }
    else if(kod == BEQ_MEM_REGDIRPOM_kod){

      // if... pc = MEM32[gprA + D];      
      if(gpr[b] == gpr[c]){
        uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] + d);
        gpr[15] = *adresa;  
      } 
    }
    else if(kod == BNE_MEM_REGDIRPOM_kod){

      // if... pc = MEM32[gprA + D];      
      if(gpr[b] != gpr[c]){
        uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] + d);
        gpr[15] = *adresa;  
      }  
    }
    else if(kod == BGT_MEM_REGDIRPOM_kod){

      // if... pc = MEM32[gprA + D];      
      if(gpr[b] > gpr[c]){
        uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] + d);
        gpr[15] = *adresa;  
      }  
    }
    else if(kod == XCHG_kod){

      // temp = gprB; 
      int pom = gpr[b];

      // gprB = gprC;
      gpr[b] = gpr[c];

      // gprC = temp; 
      gpr[c] = pom;     
    }
    else if(kod == ADD_kod){

      // gprA = gprB + gprC;
      gpr[a] = gpr[b] + gpr[c];    
    }
    else if(kod == SUB_kod){

      // gprA = gprB - gprC;
      gpr[a] = gpr[b] - gpr[c];    
    }
    else if(kod == MUL_kod){

      // gprA = gprB * gprC;
      gpr[a] = gpr[b] * gpr[c];    
    }
    else if(kod == DIV_kod){

      // gprA = gprB / gprC;
      gpr[a] = gpr[b] / gpr[c];    
    }
    else if(kod == NOT_kod){

      // gprA = ~gprB;
      gpr[a] = ~gpr[b];    
    }
    else if(kod == AND_kod){

      // gprA = gprB & gprC;
      gpr[a] = gpr[b] & gpr[c];    
    }
    else if(kod == OR_kod){

      // gprA = gprB | gprC;
      gpr[a] = gpr[b] | gpr[c];    
    }
    else if(kod == XOR_kod){

      // gprA = gprB ^ gprC;
      gpr[a] = gpr[b] ^ gpr[c];    
    }
    else if(kod == SHL_kod){

      // gprA = gprB << gprC;
      if(gpr[c] == 0){
        //napravicemo prekid jer se deli nulom
      }
      gpr[a] = gpr[b] << gpr[c];    
    }
    else if(kod == SHR_kod){

      // gprA = gprB >> gprC;
      gpr[a] = gpr[b] >> gpr[c];    
    }
    else if(kod == ST_MEM_REGDIRPOM_kod){

      // MEM32[gprA + gprB + D] = gprC
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] +gpr[b] + d);
      *adresa = gpr[c];  
    }
    else if(kod == ST_MEM_REGINDPOM_POSTINK){
  
      // gprA = gprA + D; 
      gpr[a] += d;

      // mem32[gprA] = gprC
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a]);
      *adresa = gpr[c];  
    }
    else if(kod == ST_MEM_REGINDPOM_kod){

      // MEM32[MEM32[gprA + gprB + D]] = gprC
     /* uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] +gpr[b] + d);
      uint32_t* adresa2 = (uint32_t*)((char*)(memorija) + *adresa);
      *adresa2 = gpr[c];*/
      uint32_t pom = gpr[a] + gpr[b] + d;
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[a] +gpr[b] + d);
      uint32_t pom2 = *adresa;
      uint32_t* adresa2 = (uint32_t*)((char*)(memorija) + *adresa);
      *adresa2 = gpr[c];
      //cout << "za store: pom = " << hex << pom << " / pom2 = " << pom2 << endl << " / gpr = " << hex<< gpr[c] << endl;
    }

    else if(kod == LD_REG_CSR_kod){

      // gprA = csrB
      gpr[a] = csr[b];
    }
    else if(kod == LD_REG_REGDIRPOM_kod){

      // gprA = gprB + D
      gpr[a] = gpr[b] + d;
    }
    else if(kod == LD_REG_REGINDPOM_kod){

      // gprA = MEM32[gprB + gprC + D]
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[b] + gpr[c] + d);
      gpr[a] = *adresa;
    
      //cout << "DOHVACENA VRENDNOST: " << hex << gpr[a] << endl;
    }
    else if(kod == LD_REG_MEM_POSTINK_kod){

      // gprA = MEM32[gprB]; 
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[b]);
      gpr[a] = *adresa;

      //gprB = gprB + D;
      gpr[b] += d;
    }
    else if(kod == LD_CSR_REG_kod){

      // csrA = gprB;
      csr[a] = gpr[b];
    }
    else if(kod == LD_CSR_CSROR_kod){

      // csrA = csrB | D
      csr[a] = csr[b] | d;
    }
    else if(kod == LD_CSR_REGINDPOM_kod){

      // csrA = MEM32[gprB + gprC + D];
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[b] + gpr[c] + d);
      csr[a] = *adresa;
    }
    else if(kod == LD_CSR_REGIND_POSINK_kod){

      // csrA = MEM32[gprB];
      uint32_t* adresa = (uint32_t*)((char*)(memorija) + gpr[b]);
      csr[a] = *adresa;

      // gprB = gprB + D;
      gpr[b] += d;
    }

  }

     