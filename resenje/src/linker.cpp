  #include "linker.hpp"



  int Linker::brojSimbola = 0;
  uint32_t Linker::trenutnaAdresa = 0;
  bool Linker::error = false;



  void Linker::linker_start(){
    for(auto &imeFajla :inFileNames){

      // otvaramo fajl za citanje
      ifstream in(imeFajla, ios::binary);

      // citamo tabelu simbola
      int brojRedova;
      in.read((char*)&brojRedova, sizeof(brojRedova));
      
      map <string, Simbol> tabelaSimbola; 
      for(int i = 0; i < brojRedova; i++){
        Simbol simbol;

        int imeSimbolaLength;
        in.read((char*) &imeSimbolaLength, sizeof(imeSimbolaLength));
        simbol.ime.resize(imeSimbolaLength);
        in.read(&simbol.ime[0], imeSimbolaLength);
        in.read((char*) &simbol.redniBrojSimbola, sizeof(simbol.redniBrojSimbola));

        int imeSekcijeLength;
        in.read((char*) &imeSekcijeLength, sizeof(imeSekcijeLength));
        simbol.imeSekcije.resize(imeSekcijeLength);
        in.read(&simbol.imeSekcije[0], imeSekcijeLength);
        in.read((char*) &simbol.redniBrojSekcije, sizeof(simbol.redniBrojSekcije)); 
        in.read((char*) &simbol.vrednost, sizeof(simbol.vrednost)); 
        in.read((char*) &simbol.definisan, sizeof(simbol.definisan)); 
        in.read((char*) &simbol.globalni, sizeof(simbol.globalni)); 
        in.read((char*) &simbol.eksterni, sizeof(simbol.eksterni)); 

        tabelaSimbola.emplace(simbol.ime, std::move(simbol));
      }
      tabelaSimbolaPoFajlovima.emplace(imeFajla, std::move(tabelaSimbola));

      // citamo tabelu sekcija
      in.read((char*)&brojRedova, sizeof(brojRedova));
      
      map <string, Sekcija> tabelaSekcija; 
      for(int i = 0; i < brojRedova; i++){
        Sekcija sekcija;

        int imeSekcijeLength;
        in.read((char*) &imeSekcijeLength, sizeof(imeSekcijeLength));
        sekcija.ime.resize(imeSekcijeLength);
        in.read(&sekcija.ime[0], imeSekcijeLength);

        in.read((char*) &sekcija.redniBrojSekcije, sizeof(sekcija.redniBrojSekcije));
        in.read((char*) &sekcija.brojac, sizeof(sekcija.brojac)); 
        //in.read((char*) &sekcija.sizeBazenaLiterala, sizeof(sekcija.sizeBazenaLiterala)); // ne treba mi vrv

        tabelaSekcija.emplace(sekcija.ime, std::move(sekcija));
      }
      tabelaSekcijaPoFajlovima.emplace(imeFajla, std::move(tabelaSekcija));

      // citamo kod sekcija
      in.read((char*)&brojRedova, sizeof(brojRedova));

      for(int i = 0; i < brojRedova; i++){
        int imeSekcijeLength;
        in.read((char*) &imeSekcijeLength, sizeof(imeSekcijeLength));
        string imeSekcije;
        imeSekcije.resize(imeSekcijeLength);
        in.read(&imeSekcije[0], imeSekcijeLength);

        int brojac;
        in.read((char*) &brojac, sizeof(brojac));

        auto temp = tabelaSekcijaPoFajlovima.find(imeFajla);
        auto temp2 = temp->second.find(imeSekcije);
        Sekcija &sekcija = temp2->second;

        sekcija.kod.resize(brojac);
        in.read((char*) sekcija.kod.data(), brojac);
      }

      // ucitavamo relokacione tabele
      in.read((char*)&brojRedova, sizeof(brojRedova));

      map<string, vector<RelokacioniRed>> tabelaRelokacionihTabela;
      
      for(int i = 0; i < brojRedova; i++){
        int imeSekcijeLength;
        in.read((char*) &imeSekcijeLength, sizeof(imeSekcijeLength));
        string imeSekcije;
        imeSekcije.resize(imeSekcijeLength);
        in.read(&imeSekcije[0], imeSekcijeLength);
        
        int brojac;
        in.read((char*) &brojac, sizeof(brojac));

        vector<RelokacioniRed> relokacionaTabela;
        for(int j = 0; j < brojac; j++){
          RelokacioniRed relokacioniRed;
          in.read((char*) &relokacioniRed.offset, sizeof(relokacioniRed.offset)); 
          
          in.read((char*) &relokacioniRed.redniBrojSimbola, sizeof(relokacioniRed.redniBrojSimbola));
          int size = 0;
          in.read((char*) &size, sizeof(size)); // upisao sam duzinu imena
          relokacioniRed.imeSimbola.resize(size);
          in.read(&relokacioniRed.imeSimbola[0], size); 
          in.read((char*) &relokacioniRed.addend, sizeof(relokacioniRed.addend));

          relokacionaTabela.push_back(std::move(relokacioniRed));
        }
        tabelaRelokacionihTabela.emplace(imeSekcije, std::move(relokacionaTabela));
        tabelaRelokacionihTabelaPoFajlovima.emplace(imeFajla, std::move(tabelaRelokacionihTabela));
      }
      in.close();
    }

    obrada_tabele_sekcija();

    if(!error){
      obrada_tabele_simbola();
    }

    if(!error){
      obrada_relokacionih_tabela();
    }

    kreiranje_tekstualnog_fajla();
  }


  void Linker::obrada_tabele_sekcija(){
    for(auto &iterator: tabelaSekcijaPoFajlovima){
      for(auto &iterator2: iterator.second){
        auto temp = novaTabelaSekcija.find(iterator2.first);

        if(temp == novaTabelaSekcija.end()){  // ne postoji u tabeli sekcija ova sekcija
            novaTabelaSimbola.emplace(iterator2.first, Simbol(iterator2.first, "", -1, true, false, false));
            auto temp2 = novaTabelaSimbola.find(iterator2.first);
            novaTabelaSekcija.emplace(iterator2.first, Sekcija(iterator2.first, temp2->second.redniBrojSimbola));
            temp = novaTabelaSekcija.find(iterator2.first); 
        } 

        // nasao sam red tabeleSekcija koja mi treba
        auto temp5 = tabelaSekcijaPoFajlovima.find(iterator.first);
        auto &tabelaSekcija = temp5->second;
        auto temp6 = tabelaSekcija.find(iterator2.first);

        //dodajem kod unutar tabeleSekcija- samo prepis
        temp->second.kod.resize(temp->second.brojac + temp6->second.brojac);
        for(int i = 0; i < temp6->second.brojac; i++){
          temp->second.kod[temp->second.brojac+i] = temp6->second.kod[i];
        }

        //ispravljam offsete spoejnih sekcija
        auto &info = mapiraneSekcije[iterator2.first];
        uint32_t stariOfset = info.velicina;
        info.ofsetiSekcija[iterator.first] = stariOfset;
        info.velicina += temp6->second.brojac;
        temp->second.brojac += temp6->second.brojac;
      }
    }

    // trebalo bi ovde da imam gotovu novu tabelu sekcija sa stvarnom velicinom bez koda
    // dodajemo adrese sada
    for(auto &iterator: adreseSekcija){
      auto temp = novaTabelaSekcija.find(iterator.sekcija);
      if(temp != novaTabelaSekcija.end()){
        temp->second.adresa = iterator.adresa;
        auto mapiranaSekcija = mapiraneSekcije.find(iterator.sekcija);
        mapiranaSekcija->second.adresa = iterator.adresa;
      }
    }
    for(auto &iterator: novaTabelaSekcija){
      if(iterator.second.adresa == 0){
        iterator.second.adresa = trenutnaAdresa;
        trenutnaAdresa+= iterator.second.brojac;
        auto mapiranaSekcija = mapiraneSekcije.find(iterator.first);
        mapiranaSekcija->second.adresa = iterator.second.adresa;
      }
    }

    // provera da li se preklapaju sekcije!
    for(auto iterator1 = novaTabelaSekcija.begin(); iterator1 != novaTabelaSekcija.end() ; ++iterator1){
      for(auto iterator2 = next(iterator1); iterator2 != novaTabelaSekcija.end() ; ++iterator2){

          uint32_t start1 = iterator1->second.adresa;
          uint32_t end1 = iterator1->second.adresa + iterator1->second.brojac;
          uint32_t start2 = iterator2->second.adresa;
          uint32_t end2 = iterator2->second.adresa + iterator2->second.brojac;

          if((start1 < end2) && (start2 < end1)){
            cout << "GRESKA U LINKOVANJU - sekcije " << iterator1->first << " i " << iterator2->first << " se preklapaju!" << endl;
            error = true;
            return;
          }
      }
    }
  }



  void Linker::obrada_tabele_simbola(){
    vector<Simbol> nedefinisaniSimboli;

    for(auto &iterator: tabelaSimbolaPoFajlovima){
      for(auto &iterator2: iterator.second){
        Simbol &simbol = iterator2.second;
        string imeSimbola = iterator2.first;

        if(simbol.redniBrojSekcije != -1){  // ne treba mi simbol koji je sekcija
          if(simbol.globalni){
            auto temp = novaTabelaSimbola.find(imeSimbola);
            if(temp != novaTabelaSimbola.end()){
              cout << "GRESKA U LINKOVANJU - simbol " << imeSimbola << " je u vise fajlova definisan kao globalni simbol!" << endl;
              error = true;
              return;
            }
            else{
              auto temp2 = novaTabelaSekcija.find(simbol.imeSekcije); // zbog rednog broja sekcije
              Sekcija &sekcija = temp2->second;
              novaTabelaSimbola.emplace(imeSimbola, Simbol(imeSimbola, simbol.imeSekcije, sekcija.redniBrojSekcije, true, true, false));
              // treba da dodamo i pravu vrednost simbolu
              temp = novaTabelaSimbola.find(imeSimbola);

              auto info = mapiraneSekcije.find(simbol.imeSekcije);
              auto info2 = info->second.ofsetiSekcija.find(iterator.first);
              auto ofset = info2->second;

              temp->second.vrednost = simbol.vrednost + info->second.adresa + ofset; // trebalo bi da sam dodao i vrednost ovim
            }
          }
          else if (simbol.eksterni){
            nedefinisaniSimboli.push_back(simbol);
          }
        }
      }
    }

    // trebalo bi ovde da imam tabelu simbola sa sekcijama na startu nje i globalnim simbolima posle toga
    // a eksterni simboli su u vektoru
    for(auto &temp: nedefinisaniSimboli){
      auto temp2 = novaTabelaSimbola.find(temp.ime);
      if(temp2 == novaTabelaSimbola.end()){
        cout << "GRESKA U LINKOVANJU - eksterni simbol" << temp.ime << " nije definisan nigde kao globalni fajl!" << endl;
        error = true;
      }
    }
    nedefinisaniSimboli.clear();
  }



  void Linker::obrada_relokacionih_tabela(){
    for(auto &iterator: tabelaRelokacionihTabelaPoFajlovima){
      for(auto &iterator2: iterator.second){
        for(auto &red: iterator2.second){

            auto temp = mapiraneSekcije.find(red.imeSimbola);
              if(temp != mapiraneSekcije.end()){  // simbol je sekcija - sredjujemo addend
                // ovde moramo ovaj adend da saberem sa pomerajem u sekciji ako se data sekcija zalepi na drugu, jer ne pocinje vise od 0
                red.addend += temp->second.ofsetiSekcija[iterator.first];
              }
            
            // sredio sam ofset sekcije
            int offset = red.offset + mapiraneSekcije[iterator2.first].ofsetiSekcija[iterator.first];
            
            uint32_t prepravka = novaTabelaSimbola[red.imeSimbola].vrednost + red.addend;

            for(int i = 0; i < 4; i++){
              novaTabelaSekcija[iterator2.first].kod[offset + i] = ((prepravka >> (8*i)) & 0xFF);
            }
        }
      }
    }
  }



  void Linker::kreiranje_tekstualnog_fajla(){
    ofstream out("pomocni.hex");
    
    struct Segment {
      uint32_t adresa;
      uint32_t brojac;
      vector<uint8_t> kod;
    };

    vector<Segment> segmenti;

    for(auto &iterator: novaTabelaSekcija){
      if(iterator.second.brojac == 0){
        continue;
      }

      Segment s;
      s.adresa = iterator.second.adresa;
      s.brojac = iterator.second.brojac;
      s.kod = iterator.second.kod;
      segmenti.push_back(s);
    }

    sort(segmenti.begin(), segmenti.end(), [](const Segment& a, const Segment& b){ return a.adresa < b.adresa; });


    uint32_t adresa = 0;
    bool prvi = true;
    int osam = 0;

    for(auto& seg: segmenti){
      int i = 0;
      while(i < seg.brojac){

        if(prvi || adresa != seg.adresa + i || osam == 8){
          if(!prvi){
            out << "\n";
          }
          out << setw(4) << setfill('0') << hex << (seg.adresa + i) << ": ";
          adresa = seg.adresa + i;
          prvi = false;
          osam = 0;
        }

        out << setw(2) << setfill('0') << hex << seg.kod[i] << " ";

        adresa++;
        i++;
        osam++;
      }
    }
    out.close();

    ofstream out_bin(outFileName, ios::out | ios::binary);

    int brojRedova = segmenti.size();
    out_bin.write((char*)&brojRedova, sizeof(brojRedova));

    for(auto& seg: segmenti){
      out_bin.write((char*)&seg.adresa, sizeof(seg.adresa));
      out_bin.write((char*)&seg.brojac, sizeof(seg.brojac));
      for(int i = 0; i < seg.brojac; i++){
        out_bin.write((char*)&seg.kod[i], 1);
      }
    }
    out_bin.close();
  }



  void Linker::kratak_ispis(){
    cout << "\n===== UCITANI PODACI IZ .o FAJLOVA =====\n";

    for (auto& fajl : tabelaSimbolaPoFajlovima) {
        cout << "\n>> Fajl: " << fajl.first << "\n";

        // --- TABELA SIMBOLA ---
        cout << "  Tabela simbola:\n";
        for (auto& s : fajl.second) {
            const Simbol& sym = s.second;
            cout << "    " << sym.ime
                << " | sekcija=" << sym.redniBrojSekcije
                << " | vrednost=" << sym.vrednost
                << " | def=" << sym.definisan
                << " | glob=" << sym.globalni
                << " | ext=" << sym.eksterni
                << "\n";
        }

        // --- TABELA SEKCIJA ---
        cout << "  Tabela sekcija:\n";
        auto& sekcije = tabelaSekcijaPoFajlovima[fajl.first];
        for (auto& s : sekcije) {
            const Sekcija& sek = s.second;
            cout << "    " << sek.ime
                << " | id=" << sek.redniBrojSekcije
                << " | velicina=" << sek.brojac
                << "\n";
        }

        // --- KOD SEKCIJA ---
        cout << "  Kod sekcija (hex):\n";
        for (auto& s : sekcije) {
            const Sekcija& sek = s.second;
            cout << "    [" << sek.ime << "] ";
            for (int b : sek.kod) {
                cout << std::hex << (int)b << " ";
            }
            cout << std::dec << "\n";
        }

        // --- RELOKACIONE TABELE ---
        cout << "  Relokacione tabele:\n";
        auto& relTabFajl = tabelaRelokacionihTabelaPoFajlovima[fajl.first];
        for (auto& s : relTabFajl) {
            cout << "    Sekcija: " << s.first << "\n";
            for (const RelokacioniRed& r : s.second) {
                cout << "      offset=" << r.offset
                    << " | simbol=" << r.redniBrojSimbola
                    << " | imeSimbola=" << r.imeSimbola
                    << " | addend=" << r.addend
                    << "\n";
            }
        }
    }

    // --- NOVA TABELA SEKCIJA ---
    cout << "  Nova tabela sekcija:\n";
    for (auto& s : novaTabelaSekcija) {
        const Sekcija& sek = s.second;
        cout << "    " << sek.ime
            << " | id=" << sek.redniBrojSekcije
            << std::hex
            << " | velicina=" << sek.brojac
            << " | adresa=" << sek.adresa
            << std::dec
            << "\n";


                // --- KOD SEKCIJA ---
            cout << "  Kod sekcija (hex):\n";
            cout << "    [" << sek.ime << "] ";
            for (int b : sek.kod) {
                cout << std::hex << (int)b << " ";
            }
            cout << std::dec << "\n";
    }

    // --- NOVA TABELA SIMBOLA ---
    cout << "  Nova tabela simbola:\n";
    for (auto& s : novaTabelaSimbola) {
        const Simbol& sim = s.second;
        cout << "    " << sim.ime
            << " | id=" << sim.redniBrojSimbola
            << " | sekcija=" << sim.imeSekcije
            << " | idSekcije=" << sim.redniBrojSekcije
            << std::hex
            << " | vrednost=" << sim.vrednost
            << std::dec
            << " | def/glob/ekst=" << sim.definisan  <<"/"<< sim.globalni <<"/" << sim.eksterni
            << "\n";
    }
  }

  

