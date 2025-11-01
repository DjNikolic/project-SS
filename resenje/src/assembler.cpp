#include "../inc/assembler.hpp"

    Assembler::Sekcija* Assembler::trenutnaSekcija = nullptr;
    int Assembler::brojSimbola = 0;


    
    int Assembler::GLOBAL_handler(vector<string>& lista_simbola){
        for(const auto& simbol: lista_simbola){

            auto temp = tabelaSimbola.find(simbol);
                
            if(temp == tabelaSimbola.end()){    // simbol ne postoji u tabeli simbola
                tabelaSimbola.emplace(simbol, Simbol(simbol, "UND", 0, false, true, false));
            } 
            else {  // simbol postoji u tabeli simbola
                if(temp->second.eksterni == true){
                    cout << "GRESKA U ASEMBLIRANJU - globalni simbol je vec definisan u tabeli simbola kao eksterni simbol" << endl;
                    return -1;
                }
                temp->second.globalni = true;
            }
        }
        return 0;
    }



    int Assembler::EXTERN_handler(vector<string>& lista_simbola){
        for(const auto& simbol: lista_simbola){

            auto temp = tabelaSimbola.find(simbol);
                
            if(temp == tabelaSimbola.end()){    // simbol ne postoji u tabeli simbola
                tabelaSimbola.emplace(simbol, Simbol(simbol, "UND", 0, false, false, true));
            } 
            else {  // simbol postoji u tabeli simbola
                if(temp->second.definisan == true){
                    cout << "GRESKA U ASEMBLIRANJU - eksterni simbol je definisan u ulaznom fajlu" << endl;
                    return -1;
                }
                if(temp->second.globalni == true){
                    cout << "GRESKA U ASEMBLIRANJU - eksterni simbol je vec definisan u tabeli simbola kao globalni simbol" << endl;
                    return -2;
                }
                temp->second.eksterni = true;
            }
        }
        return 0;
    }



    int Assembler::SECTION_handler(string ime){
        auto temp = tabelaSekcija.find(ime);

        if(temp == tabelaSekcija.end()){ // dodajemo novu sekciju

            auto simbol = tabelaSimbola.emplace(ime, Simbol(ime, "", -1, false, false, false)); // dodao sam sekciju u tabelu simbola
            auto sekcija = tabelaSekcija.emplace(ime, Sekcija(ime, simbol.first->second.redniBrojSimbola)); // dodao sam sekciju u tabelu sekcija
            trenutnaSekcija = &(sekcija.first->second);
        }
        else {
            cout << "GRESKA U ASEMBLIRANJU - sekcija sa datim nazivom je vec definisana u ovom fajlu" << endl;
            return -1;
        }
        return 0;
    }



    int Assembler::WORD_handler(vector<string>& lista){
        int broj = 0;

        for(const auto& iterator: lista){

            if(is_number(iterator)){
                // ovde da napisem vrednost tog literala u little endidanu na fiksno 4B samo sto int moram obrnuto da napisem   
                broj = stoi(iterator);  
            } 
            else {
                auto temp = tabelaSimbola.find(iterator);     
                broj = 0;

                if(temp == tabelaSimbola.end()){
                    tabelaSimbola.emplace(iterator, Simbol(iterator, "UND", 0, false, false, false));
                    temp = tabelaSimbola.find(iterator);
                }
                temp->second.tns.emplace_back(NeizracunljivSimbol(trenutnaSekcija->ime, temp->second.ime, trenutnaSekcija->brojac, WORD_DIR));
            }

            for(int i = 0; i < 4; i++){
                trenutnaSekcija->kod.push_back((broj >> (8*i)) & 0xFF);
            }
            trenutnaSekcija->brojac+=4;
        }
        return 0;
    }



    bool Assembler::is_number(const string& s){
        if(s.empty()) return false;
        if(s[0] != '-' && s[0] != '+' && !isdigit(s[0])) return false;
        for(int i = 1; i < s.size(); i++){
            if(!isdigit(s[i])) return false;
        }
        return true;
    }



    int Assembler::SKIP_handler(int broj){
        for(int i = 0; i < broj; i++){

            trenutnaSekcija->kod.push_back(0x00);
        }        
        trenutnaSekcija->brojac+= broj;
        return 0;
    }



    int Assembler::LABEL_handler(string l){
        auto temp = tabelaSimbola.find(l);

        if(temp == tabelaSimbola.end()) {   // dodajemo novi simbol u tabelu simbola
            tabelaSimbola.emplace(l, Simbol(l, trenutnaSekcija->ime, trenutnaSekcija->redniBrojSekcije, true, false, false));
            tabelaSimbola[l].vrednost = trenutnaSekcija->brojac;
        }
        else {
            if(temp->second.definisan){
                cout << "GRESKA U ASEMBLIRANJU - simbol je vec definisan" << endl;
                return -1;
            }
            if(temp->second.eksterni){
                cout << "GRESKA U ASEMBLIRANJU - simbol je proglasen eksternim" << endl;
                return -2;
            }
            temp->second.definisan = true;
            temp->second.imeSekcije = trenutnaSekcija->ime;
            temp->second.redniBrojSekcije = trenutnaSekcija->redniBrojSekcije;
            temp->second.vrednost = trenutnaSekcija->brojac;  
        }
        return 0;
    }

 

    int Assembler::END_handler(){
        bool greska = false;

        // ovo je provera da li su svi simboli definisani
        for (auto &iterator: tabelaSimbola){
            auto &simbol = iterator.second;
            if(!simbol.definisan && !simbol.eksterni && !simbol.tns.empty()){
                cout << "GRESKA U ASEMBLIRANJU - simbol " + simbol.ime + " nije definisan niti eksterni a koristi se !" << endl;
                greska = true;
            }
        }
        if(greska){
            return -1;
        }

        // za upis ofseta za literale u instrukcijama
        for(auto &iterator: tabelaSekcija){
            auto &sek = iterator.second;
            for(auto &tnsElement: sek.tns){
                //int offset = sek.brojac + (4 * tnsElement.redniBrojUBazenu) - tnsElement.brojac - 12;
                int offset = sek.brojac + (4 * tnsElement.redniBrojUBazenu) - tnsElement.brojac - 4; 
                /*
                sek.kod[tnsElement.brojac+2] = offset & 0xFF;
                sek.kod[tnsElement.brojac+3] = (offset >> 8) & 0xFF;
                */
                sek.kod[tnsElement.brojac] = offset & 0xFF; //D7..D0
                sek.kod[tnsElement.brojac+1] = (sek.kod[tnsElement.brojac+1] & 0xF0) | ((offset >> 8) & 0x0F);  // c | D11..D8
            }
            sek.tns.clear();
        }

        // za upis ofseta za simbole u instrukcijama i WORD_DIR naredbi
        for(auto &iterator: tabelaSimbola){
            auto &simbol = iterator.second;

            for(auto &tnsElement: simbol.tns){

                cout << "Zakrpavam simbol " << tnsElement.imeSimbola 
                        << " u sekciji " << tnsElement.imeSekcije 
                        << " na offsetu " << tnsElement.brojac 
                        << " redni broj " << tnsElement.redniBrojUBazenu << endl;

                auto sekcija = tabelaSekcija.find(tnsElement.imeSekcije);

                if(tnsElement.fleg == WORD_DIR || tnsElement.fleg == LOAD || tnsElement.fleg == STORE){
                    napraviRelokacioniRed(tnsElement);
                }
                else if(tnsElement.fleg == LOAD_USLOV || tnsElement.fleg == STORE_USLOV){
                    // NAKNADNOOO !
                    auto temp = tabelaSimbola.find(tnsElement.imeSimbola);
                    if(temp->second.definisan == false){
                        cout << "GRESKA U ASEMBLIRANJU - simbol " + tnsElement.imeSimbola + " nije definisan u ovom fajlu !" << endl;
                        return -2;
                    }
                    if(temp->second.vrednost >= 4096){
                        cout << "GRESKA U ASEMBLIRANJU - simbol " + tnsElement.imeSimbola + " se ne moze napisati u 12 bita !" << endl;
                        return -2;
                    }
                    sekcija->second.kod[tnsElement.brojac] = temp->second.vrednost & 0xFF; //D7..D0
                    sekcija->second.kod[tnsElement.brojac+1] = (sekcija->second.kod[tnsElement.brojac+1] & 0xF0) | ((temp->second.vrednost >> 8) & 0x0F);  // c | D11..D8   
                }
                else {  // CALL_FUN, JUMP, BRANCH
                    if(simbol.definisan){
                        if(tnsElement.imeSekcije == simbol.imeSekcije){
                            // za pc relativno adresiranje u sekciji
                            int offset = simbol.vrednost - tnsElement.brojac - 4;   // nisam siguran da li je tacna racunica

                            auto sek2 = tabelaSekcija.find(simbol.imeSekcije);
                            // OVO MORAM DA POPRAVIM
                            /*
                            sek2->second.kod[tnsElement.brojac+2] = offset& 0xFF;
                            sek2->second.kod[tnsElement.brojac+3] = (offset >> 8) & 0xFF;
                            */
                            sek2->second.kod[tnsElement.brojac] = offset& 0xFF; //D7..D0
                            sek2->second.kod[tnsElement.brojac+1] = (sek2->second.kod[tnsElement.brojac+1] & 0xF0) | ((offset>> 8) & 0x0F);  // c | D11..D8  
                            // prepravljamo i kod
                            kodInstrukcije noviKod = (kodInstrukcije)sek2->second.kod[tnsElement.brojac+3];
                            if(noviKod == CALL_MEM_REGDIRPOM_kod){
                                sek2->second.kod[tnsElement.brojac+3] = CALL_REGDIRPOM_kod;
                            }
                            else if(noviKod == JMP_MEM_REGDIRPOM_kod){
                                sek2->second.kod[tnsElement.brojac+3] = JMP_REGDIRPOM_kod;
                            }
                            else if(noviKod == BEQ_MEM_REGDIRPOM_kod){
                                sek2->second.kod[tnsElement.brojac+3] = BEQ_REGDIRPOM_kod;
                            }
                            else if(noviKod == BNE_MEM_REGDIRPOM_kod){
                                sek2->second.kod[tnsElement.brojac+3] = BNE_REGDIRPOM_kod;
                            }
                            else if(noviKod == BGT_MEM_REGDIRPOM_kod){
                                sek2->second.kod[tnsElement.brojac+3] = BGT_REGDIRPOM_kod;
                            }               
                        } 
                        else{
                            napraviRelokacioniRed(tnsElement);
                        }  
                    }
                    else{
                        napraviRelokacioniRed(tnsElement);
                    }       
                }
            }
            simbol.tns.clear();        
        }

        // UPIS U BINARNI FAJL
        ofstream out(outFileName, ios::out | ios::binary);

        //tabela simbola                            
        int brojRedova = tabelaSimbola.size();
        out.write((char*)&brojRedova, sizeof(brojRedova));  // upisali smo broj redova tabele simbola

        for(auto &iterator: tabelaSimbola){
            Simbol simbol = iterator.second;
            string imeSimbola = iterator.first;
            int imeSimbolaLenght = imeSimbola.length();
            out.write((char*) &imeSimbolaLenght, sizeof(imeSimbolaLenght)); // upisao sam duzinu imena
            out.write(imeSimbola.c_str(), imeSimbolaLenght); // upisao sam ime simbola

            out.write((char*) &simbol.redniBrojSimbola, sizeof(simbol.redniBrojSimbola)); 
            string imeSekcije = simbol.imeSekcije;
            int imeSekcijeLength = imeSekcije.size();
            out.write((char*) &imeSekcijeLength, sizeof(imeSekcijeLength)); // upisao sam duzinu imena sekcije
            out.write(imeSekcije.c_str(), imeSekcijeLength); // upisao sam ime sekcije

            out.write((char*) &simbol.redniBrojSekcije, sizeof(simbol.redniBrojSekcije)); 
            out.write((char*) &simbol.vrednost, sizeof(simbol.vrednost)); 
            out.write((char*) &simbol.definisan, sizeof(simbol.definisan)); 
            out.write((char*) &simbol.globalni, sizeof(simbol.globalni)); 
            out.write((char*) &simbol.eksterni, sizeof(simbol.eksterni)); 
        }

        // tabela sekcija
        brojRedova = tabelaSekcija.size();
        out.write((char*)&brojRedova, sizeof(brojRedova));  // upisali smo broj redova tabele sekcija

        for(auto &iterator: tabelaSekcija){
            Sekcija sekcija = iterator.second;
            string imeSekcije = iterator.first;
            int imeSekcijeLenght = imeSekcije.length();
            out.write((char*) &imeSekcijeLenght, sizeof(imeSekcijeLenght)); // upisao sam duzinu imena
            out.write(imeSekcije.c_str(), imeSekcijeLenght); // upisao sam ime sekcije

            out.write((char*) &sekcija.redniBrojSekcije, sizeof(sekcija.redniBrojSekcije));  
            int brojac = sekcija.brojac + 4* sekcija.bazenLiterala.size()+ 4* sekcija.bazenSimbola.size();
            out.write((char*) &brojac, sizeof(brojac)); 
        }

        // kod sekcija
        brojRedova = tabelaSekcija.size();
        out.write((char*)&brojRedova, sizeof(brojRedova));  // upisali smo broj redova tabele sekcija

        for(auto &iterator: tabelaSekcija){
            Sekcija sekcija = iterator.second;
            string imeSekcije = iterator.first;
            int imeSekcijeLenght = imeSekcije.length();
            out.write((char*) &imeSekcijeLenght, sizeof(imeSekcijeLenght)); // upisao sam duzinu imena
            out.write(imeSekcije.c_str(), imeSekcijeLenght); // upisao sam ime sekcije
 
            int brojac = sekcija.brojac + 4* sekcija.bazenLiterala.size() + 4* sekcija.bazenSimbola.size();
            out.write((char*) &brojac, sizeof(brojac)); 
            for(int i = 0 ; i < sekcija.brojac ; i++){
                out.write((char*) &sekcija.kod[i], 1); // upisao sam kod sekcije
            }
            for(auto &lit: sekcija.bazenLiterala){
                out.write((char*) &lit.vrednost, 4); // upisao sam bazen literala
            }
            for(int i = 0 ; i < sekcija.bazenSimbola.size() ; i++){
                uint32_t z = 0;
                out.write((char*) &z, 4); // upisao sam bazen konstanti
            }
        }

        // kod relokacionih zapisa
        brojRedova = tabelaRelokacionihTabela.size();
        out.write((char*)&brojRedova, sizeof(brojRedova));  // upisali smo broj redova tabele relokacionih redova

        for(auto &iterator: tabelaRelokacionihTabela){
            vector<RelokacioniRed> relokacionaTabela = iterator.second;
            string imeSekcije = iterator.first;

            int imeSekcijeLenght = imeSekcije.length();
            out.write((char*) &imeSekcijeLenght, sizeof(imeSekcijeLenght)); // upisao sam duzinu imena
            out.write(imeSekcije.c_str(), imeSekcijeLenght); // upisao sam ime sekcije

            int brojRelokacionihRedova = relokacionaTabela.size();
            out.write((char*) &brojRelokacionihRedova, sizeof(brojRelokacionihRedova));

            for(auto &relokacioniRed: relokacionaTabela){
                out.write((char*) &relokacioniRed.offset, sizeof(relokacioniRed.offset)); 
                 
                out.write((char*) &relokacioniRed.redniBrojSimbola, sizeof(relokacioniRed.redniBrojSimbola));
                int size = relokacioniRed.imeSimbola.size();
                out.write((char*) &size, sizeof(size)); // upisao sam duzinu imena
                out.write(relokacioniRed.imeSimbola.c_str(), size);

                out.write((char*) &relokacioniRed.addend, sizeof(relokacioniRed.addend));
            }
        }
        out.close();
        return 0;
    }



    void Assembler::HALT_handler(){
        upisi_kod_a_b_c_d(HALT_kod, 0, 0, 0, 0);
    }

    void Assembler::INT_handler(){
        upisi_kod_a_b_c_d(INT_kod, 0, 0, 0, 0);
    }
    
    void Assembler::IRET_handler(){
        // pop pc; pop status;
        // instrukcija procesora koja to radi
        //LD_REG_MEM_POSTINK_kod = 0x93,  // gprA = MEM32[gprB]; gprB = gprB + D;
        // obrnuo sam
        upisi_kod_a_b_c_d(LD_CSR_REGIND_POSINK_kod, 0, 14, 0, 4);  //pop status;
        upisi_kod_a_b_c_d(LD_REG_MEM_POSTINK_kod, 15, 14, 0, 4);  //pop pc;
        
    }
 
    int Assembler::CALL_handler(int op_t, int op_l, string op_s, int op_r){
        if(op_t == 3){  // <literal>
            // push pc; pc = literal;
            // instrukcija procesora koja to radi
            // CALL_MEM_REGDIRPOM_kod = 0x21,  // push pc; pc = MEM32[gprA + gprB + D];
            obradiOperandLiteral(op_l, CALL_FUN);
            upisi_kod_a_b_c_d(CALL_MEM_REGDIRPOM_kod, 15, 0, 0, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do literala
        }
        else if (op_t == 4){    // <simbol>
            // push pc; pc = simbol;
            // instrukcija procesora koja to radi
            // CALL_MEM_REGDIRPOM_kod = 0x21,  // push pc; pc = MEM32[gprA + gprB + D];
            obradiOperandSimbol(op_s, CALL_FUN);
            upisi_kod_a_b_c_d(CALL_MEM_REGDIRPOM_kod, 15, 0, 0, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do simbola
        }
        else {
            cout << "GRESKA U ASEMBLIRANJU - nedozvoljeno adresiranje operanda za operaciju skoka" <<endl;
            return -1;
        }
        return 0;
    }

    void Assembler::RET_handler(){
        // pop pc;
        // instrukcija procesora koja to radi
        //LD_REG_MEM_POSTINK_kod = 0x93,  // gprA = MEM32[gprB]; gprB = gprB + D;
        upisi_kod_a_b_c_d(LD_REG_MEM_POSTINK_kod, 15, 14, 0, 4);
    }

    int Assembler::JMP_handler(int op_t, int op_l, string op_s, int op_r){
        if(op_t == 3){  // <literal>
            // pc = operand;
            // instrukcija procesora koja to radi
            // JMP_MEM_REGDIRPOM_kod = 0x34,  // pc = MEM32[gprA + D];
            obradiOperandLiteral(op_l, JUMP);
            upisi_kod_a_b_c_d(JMP_MEM_REGDIRPOM_kod, 15, 0, 0, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do literala
        }
        else if (op_t == 4){    // <simbol>
            // push pc; pc = simbol;
            // instrukcija procesora koja to radi
            // JMP_MEM_REGDIRPOM_kod = 0x34,  // pc = MEM32[gprA + D];
            obradiOperandSimbol(op_s, JUMP);
            upisi_kod_a_b_c_d(JMP_MEM_REGDIRPOM_kod, 15, 0, 0, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do simbola
        }
        else {
            cout << "GRESKA U ASEMBLIRANJU - nedozvoljeno adresiranje operanda za operaciju skoka" <<endl;
            return -1;
        }
        return 0;
    }

    int Assembler::BEQ_handler(int reg1, int reg2, int op_t, int op_l, string op_s, int op_r){
        if(op_t == 3){  // <literal>
            // pc = operand;
            // instrukcija procesora koja to radi
            // BEQ_MEM_REGDIRPOM_kod = 0x35,  // if... pc = MEM32[gprA + D];
            obradiOperandLiteral(op_l, BRANCH);
            upisi_kod_a_b_c_d(BEQ_MEM_REGDIRPOM_kod, 15, reg1, reg2, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do literala
        }
        else if (op_t == 4){    // <simbol>
            // push pc; pc = simbol;
            // instrukcija procesora koja to radi
            // BEQ_MEM_REGDIRPOM_kod = 0x35,  // if... pc = MEM32[gprA + D];
            obradiOperandSimbol(op_s, BRANCH);
            upisi_kod_a_b_c_d(BEQ_MEM_REGDIRPOM_kod, 15, reg1, reg2, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do simbola
        }
        else {
            cout << "GRESKA U ASEMBLIRANJU - nedozvoljeno adresiranje operanda za operaciju skoka" <<endl;
            return -1;
        }
        return 0;
    }

    int Assembler::BNE_handler(int reg1, int reg2, int op_t, int op_l, string op_s, int op_r){
        if(op_t == 3){  // <literal>
            // pc = operand;
            // instrukcija procesora koja to radi
            // BNE_MEM_REGDIRPOM_kod = 0x36,  // if... pc = MEM32[gprA + D];
            obradiOperandLiteral(op_l, BRANCH);
            upisi_kod_a_b_c_d(BNE_MEM_REGDIRPOM_kod, 15, reg1, reg2, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do literala
        }
        else if (op_t == 4){    // <simbol>
            // push pc; pc = simbol;
            // instrukcija procesora koja to radi
            // BNE_MEM_REGDIRPOM_kod = 0x36,  // if... pc = MEM32[gprA + D];
            obradiOperandSimbol(op_s, BRANCH);
            upisi_kod_a_b_c_d(BNE_MEM_REGDIRPOM_kod, 15, reg1, reg2, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do simbola
        }
        else {
            cout << "GRESKA U ASEMBLIRANJU - nedozvoljeno adresiranje operanda za operaciju skoka" <<endl;
            return -1;
        }
        return 0;
    }

    int Assembler::BGT_handler(int reg1, int reg2, int op_t, int op_l, string op_s, int op_r){
        if(op_t == 3){  // <literal>
            // pc = operand;
            // instrukcija procesora koja to radi
            // BGT_MEM_REGDIRPOM_kod = 0x37,  // if... pc = MEM32[gprA + D];
            obradiOperandLiteral(op_l, BRANCH);
            upisi_kod_a_b_c_d(BGT_MEM_REGDIRPOM_kod, 15, reg1, reg2, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do literala
        }
        else if (op_t == 4){    // <simbol>
            // push pc; pc = simbol;
            // instrukcija procesora koja to radi
            // BGT_MEM_REGDIRPOM_kod = 0x37,  // if... pc = MEM32[gprA + D];
            obradiOperandSimbol(op_s, BRANCH);
            upisi_kod_a_b_c_d(BGT_MEM_REGDIRPOM_kod, 15, reg1, reg2, 0); // ovde ce kasnije kroz zakrpu da dodje d kao offset do simbola
        }
        else {
            cout << "GRESKA U ASEMBLIRANJU - nedozvoljeno adresiranje operanda za operaciju skoka" <<endl;
            return -1;
        }
        return 0;
    }

    void Assembler::PUSH_handler(int reg){
        // sp = sp - 4; MEM32[SP] = gpr;
        // instrukcija procesora koja to radi
        //ST_MEM_REGINDPOM_POSTINK = 0x81,  // gprA = gprA + D; mem32[gprA] = gprC
        upisi_kod_a_b_c_d(ST_MEM_REGINDPOM_POSTINK, 14, 0, reg, 0xFFC);
    }

    void Assembler::POP_handler(int reg){
        // reg = MEM32[reg14]; reg14 = reg14 + 4;
        // instrukcija procesora koja to radi
        //LD_REG_MEM_POSTINK_kod = 0x93,  // gprA = MEM32[gprB]; gprB = gprB + D;
        upisi_kod_a_b_c_d(LD_REG_MEM_POSTINK_kod, reg, 14, 0, 4);
    }

    void Assembler::XCHG_handler(int regS, int regD){
        // temp = gprD; gprD = gprS; gprS = temp;
        // instrukcija procesora koja to radi
        // XCHG_kod = 0x40,  // temp = gprB; gprB = gprC; gprC = temp;
        upisi_kod_a_b_c_d(XCHG_kod, 0, regD, regS, 0);
    }

    void Assembler::ADD_handler(int regS, int regD){
        // gprD = gprD + gprS;
        // instrukcija procesora koja to radi
        // ADD_kod = 0x50,  // gprA = gprB + gprC;
        upisi_kod_a_b_c_d(ADD_kod, regD, regD, regS, 0);
    }

    void Assembler::SUB_handler(int regS, int regD){
        // gprD = gprD - gprS;
        // instrukcija procesora koja to radi
        // SUB_kod = 0x51,  // gprA = gprB - gprC;
        upisi_kod_a_b_c_d(SUB_kod, regD, regD, regS, 0);
    }

    void Assembler::MUL_handler(int regS, int regD){
        // gprD = gprD * gprS;
        // instrukcija procesora koja to radi
        // MUL_kod = 0x52,  // gprA = gprB * gprC;
        upisi_kod_a_b_c_d(MUL_kod, regD, regD, regS, 0);
    }

    void Assembler::DIV_handler(int regS, int regD){
        // gprD = gprD / gprS;
        // instrukcija procesora koja to radi
        // DIV_kod = 0x53,  // gprA = gprB / gprC;
        upisi_kod_a_b_c_d(DIV_kod, regD, regD, regS, 0);
    }

    void Assembler::NOT_handler(int reg){
        // gpr = ~gpr;
        // instrukcija procesora koja to radi
        // NOT_kod = 0x60,  // gprA = ~gprB;
        upisi_kod_a_b_c_d(NOT_kod, reg, reg, 0, 0);
    }

    void Assembler::AND_handler(int regS, int regD){
        // gprD = gprD & gprS;
        // instrukcija procesora koja to radi
        // AND_kod = 0x61,  // gprA = gprB & gprC;
        upisi_kod_a_b_c_d(AND_kod, regD, regD, regS, 0);
    }

    void Assembler::OR_handler(int regS, int regD){
        // gprD = gprD | gprS;
        // instrukcija procesora koja to radi
        // OR_kod = 0x62,  // gprA = gprB | gprC;
        upisi_kod_a_b_c_d(OR_kod, regD, regD, regS, 0);
    }

    void Assembler::XOR_handler(int regS, int regD){
        // gprD = gprD ^ gprS;
        // instrukcija procesora koja to radi
        // XOR_kod = 0x63,  // gprA = gprB ^ gprC;
        upisi_kod_a_b_c_d(XOR_kod, regD, regD, regS, 0);
    }

    void Assembler::SHL_handler(int regS, int regD){
        // gprD = gprD << gprS;
        // instrukcija procesora koja to radi
        // SHL_kod = 0x70,  // gprA = gprB << gprC;
        upisi_kod_a_b_c_d(SHL_kod, regD, regD, regS, 0);
    }

    void Assembler::SHR_handler(int regS, int regD){
        // gprD = gprD >> gprS;
        // instrukcija procesora koja to radi
        // SHR_kod = 0x71,  // gprA = gprB >> gprC;
        upisi_kod_a_b_c_d(SHR_kod, regD, regD, regS, 0);
    }
    
    int Assembler::LD_handler(int reg, int op_t, int op_l, string op_s, int op_r){
        if(op_t == 1){  // $<literal>
            // gpr = literal;
            // instrukcija procesora koja to radi
            // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
            obradiOperandLiteral(op_l, LOAD);
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, 15, 0, 0); // zakrpice se D
        }
        else if (op_t == 2){    // &<simbol>
            // gpr = simbol;
            // instrukcija procesora koja to radi
            // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
            obradiOperandSimbol(op_s, LOAD);
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, 15, 0, 0); // zakrpice se D
        }
        else if(op_t == 3){  // <literal> - ovim bih trebao da sam napisao kod kako treba
            // gpr = MEM32[literal];
            // instrukcija procesora koja to radi
            // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
            obradiOperandLiteral(op_l, LOAD);
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, 15, 0, 0); // zakrpice se D
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, reg, 0, 0); // D ce ostati 0
        }
        else if (op_t == 4){    // <simbol>
            // gpr = MEM32[simbol];
            // instrukcija procesora koja to radi
            // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
            obradiOperandSimbol(op_s, LOAD);
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, 15, 0, 0); // zakrpice se D
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, reg, 0, 0); // D ce ostati 0
        }
        else if(op_t == 5){  // <gpr> registarsko direktno 
            // gpr = op_r;
            // instrukcija procesora koja to radi
            // LD_REG_REGDIRPOM_kod = 0x91,  // gprA = gprB + D
            upisi_kod_a_b_c_d(LD_REG_REGDIRPOM_kod, reg, op_r, 0, 0); // D ce ostati 0
        }
        else if (op_t == 6){    // MEM[<gpr>]
            // gpr = MEM32[op_r];
            // instrukcija procesora koja to radi
            // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, op_r, 0, 0); // D ce ostati 0
        }
        else if(op_t == 7){  // MEM[<gpr> + literal]
            if(op_l < 4096){
                // gpr = MEM32[op_r + literal];
                // instrukcija procesora koja to radi
                // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
                upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, op_r, 0, op_l);
            }
            else{
                cout << "GRESKA U ASEMBLIRANJU - literal se ne moze napisati na menje od 12b" <<endl;
                return -1;
            }    
        }
        else if (op_t == 8){    // MEM[<gpr> + simbol]
            // gpr = MEM32[op_r + simbol];
            // instrukcija procesora koja to radi
            // LD_REG_REGINDPOM_kod = 0x92,  // gprA = MEM32[gprB + gprC + D]
            obradiOperandSimbol(op_s, LOAD_USLOV);
            upisi_kod_a_b_c_d(LD_REG_REGINDPOM_kod, reg, op_r, 0, 0); // zakrpice se D
            // provere cu na kraju koda odraditi za definisanost i za manje od 12b
        }
        return 0;
    }

    int Assembler::ST_handler(int reg, int op_t, int op_l, string op_s, int op_r){
        if(op_t == 1){  // $<literal>
            // literal = gpr;
            // instrukcija procesora koja to radi
            // ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
            obradiOperandLiteral(op_l, STORE);
            upisi_kod_a_b_c_d(ST_MEM_REGDIRPOM_kod, 15, 0, reg, 0); // zakrpice se D
        }
        else if (op_t == 2){    // $<simbol>
            // simbol = gpr;
            // instrukcija procesora koja to radi
            // ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
            obradiOperandSimbol(op_s, STORE);
            upisi_kod_a_b_c_d(ST_MEM_REGDIRPOM_kod, 15, 0, reg, 0); // zakrpice se D
        }
        else if(op_t == 3){  // <literal>
            // MEM32[literal] = gpr;
            // instrukcija procesora koja to radi
            // ST_MEM_REGINDPOM_kod = 0x82,  // MEM32[MEM32[gprA + gprB + D]] = gprC
            obradiOperandLiteral(op_l, STORE);
            upisi_kod_a_b_c_d(ST_MEM_REGINDPOM_kod, 15, 0, reg, 0); // zakrpice se D
        }
        else if (op_t == 4){    // <simbol>
            // MEM32[simbol] = gpr;
            // instrukcija procesora koja to radi
            // ST_MEM_REGINDPOM_kod = 0x82,  // MEM32[MEM32[gprA + gprB + D]] = gprC
            obradiOperandSimbol(op_s, STORE);
            upisi_kod_a_b_c_d(ST_MEM_REGINDPOM_kod, 15, 0, reg, 0); // zakrpice se D
        }
        else if(op_t == 5){  // <gpr> registarsko direktno
            // MEM32[op_r] = gpr
            // instrukcija procesora koja to radi
        /* 
           // ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
            upisi_kod_a_b_c_d(ST_MEM_REGDIRPOM_kod, op_r, 0, reg, 0); // D ce ostati 0
        */
            // LD_REG_REGDIRPOM_kod = 0x91,  // gprA = gprB + D
            upisi_kod_a_b_c_d(LD_REG_REGDIRPOM_kod, op_r, reg, 0, 0); // D ce ostati 0*/
        }
        else if (op_t == 6){    // MEM[<gpr>]
            // MEM32[op_r] = gpr
            // instrukcija procesora koja to radi
            // ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
            upisi_kod_a_b_c_d(ST_MEM_REGDIRPOM_kod, op_r, 0, reg, 0); // D ce ostati 0
        }
        else if(op_t == 7){  // MEM[<gpr> + literal]
            if(op_l < 4096){
                // MEM32[op_r + literal] = gpr
                // instrukcija procesora koja to radi
                // ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
                upisi_kod_a_b_c_d(ST_MEM_REGDIRPOM_kod, op_r, 0, reg, op_l); // D ce ostati 0
            }
            else{
                cout << "GRESKA U ASEMBLIRANJU - literal se ne moze napisati na menje od 12b" <<endl;
                return -1;
            }    
        }
        else if (op_t == 8){    // MEM[<gpr> + simbol]
            // MEM32[op_r + simbol] = gpr
            // instrukcija procesora koja to radi
            // ST_MEM_REGDIRPOM_kod = 0x80,  // MEM32[gprA + gprB + D] = gprC
            obradiOperandSimbol(op_s, STORE_USLOV);
            upisi_kod_a_b_c_d(ST_MEM_REGDIRPOM_kod, op_r, 0, reg, 0); // zakrpice se D
            // provere cu na kraju koda odraditi za definisanost i za manje od 12b
        }
        return 0;
    }

    void Assembler::CSRRD_handler(int regS, int regD){
        // gpr = csr
        // instrukcija procesora koja to radi
        // LD_REG_CSR_kod = 0x90,  // gprA = csrB
        upisi_kod_a_b_c_d(LD_REG_CSR_kod, regD, regS, 0, 0);
    }

    void Assembler::CSRWR_handler(int regS, int regD){
        // csr = gpr
        // instrukcija procesora koja to radi
        // LD_CSR_REG_kod = 0x94,  // csrA = gprB;
        upisi_kod_a_b_c_d(LD_CSR_REG_kod, regD, regS, 0, 0);
    }



    void Assembler::upisi_kod_a_b_c_d(kodInstrukcije kod, int a, int b , int c,int d){

        uint8_t temp =  (d & 0xFF);
        trenutnaSekcija->kod.push_back(temp);  // D7..D0
        trenutnaSekcija->brojac++;
        
        temp = ((c << 4) & 0xF0) | ((d >> 8) & 0x0F);  // regC | D11..D8
        trenutnaSekcija->kod.push_back(temp);
        trenutnaSekcija->brojac++;
        
        temp =  ((a << 4) & 0xF0) | (b & 0x0F);  // regA | regB
        trenutnaSekcija->kod.push_back(temp);
        trenutnaSekcija->brojac++;
        
        temp = kod;
        trenutnaSekcija->kod.push_back(temp);  // kod
        trenutnaSekcija->brojac++;
    }



    void Assembler::obradiOperandLiteral(int literal, pomocniFleg fleg){
        bool postoji = false;
        int redniBroj = 0;

        for(auto &temp: trenutnaSekcija->bazenLiterala){
            if(temp.simbol == "" && temp.vrednost == literal){
                postoji = true;
                redniBroj = temp.redniBroj;
                break;
            }
        }

        if(postoji == false){
            redniBroj = trenutnaSekcija->bazenLiterala.size();
            //trenutnaSekcija->bazenLiterala.emplace_back(Literal(redniBroj, literal));
            trenutnaSekcija->bazenLiterala.push_back(Literal(redniBroj, literal));
        }

        //trenutnaSekcija->tns.emplace_back(NeizracunljivSimbol(trenutnaSekcija->ime, "", trenutnaSekcija->brojac, fleg, redniBroj));   
        trenutnaSekcija->tns.push_back(NeizracunljivSimbol(trenutnaSekcija->ime, "", trenutnaSekcija->brojac, fleg, redniBroj)); 
    }



    void Assembler::obradiOperandSimbol(string simbol, pomocniFleg fleg){
        auto iterator = tabelaSimbola.find(simbol);

        // dodali smo simbol u tabelu simbola ako se nije javio do sada tamo
        if(iterator == tabelaSimbola.end()){    // dodajemo simbol
            auto temp = tabelaSimbola.emplace(simbol, Simbol(simbol, "UND", 0, false, false, false));
            iterator = tabelaSimbola.find(simbol);
        }

        bool postoji = false;
        int redniBroj = 0;

        for(auto &temp2: trenutnaSekcija->bazenSimbola){
            if(temp2.simbol == simbol){
                postoji = true;
                redniBroj = temp2.redniBroj;
                break;
            }
        }

        if(postoji == false){
            redniBroj = trenutnaSekcija->bazenSimbola.size();
            //trenutnaSekcija->bazenSimbola.emplace_back(Literal(redniBroj, simbol));
            trenutnaSekcija->bazenSimbola.push_back(Literal(redniBroj, simbol));
        }

        //iterator->second.tns.emplace_back(NeizracunljivSimbol(trenutnaSekcija->ime, simbol, trenutnaSekcija->brojac, fleg, redniBroj));     
        iterator->second.tns.push_back(NeizracunljivSimbol(trenutnaSekcija->ime, simbol, trenutnaSekcija->brojac, fleg, redniBroj));     
    }



    void Assembler::napraviRelokacioniRed(NeizracunljivSimbol ns){
        auto simbol = tabelaSimbola.find(ns.imeSimbola);
        auto sekcija = tabelaSekcija.find(ns.imeSekcije);

        // ovo sam dodao - za smanjenje relokacionih polja
        if(ns.fleg != WORD_DIR){
            auto relTabela = tabelaRelokacionihTabela.find(ns.imeSekcije);

            if(relTabela != tabelaRelokacionihTabela.end()){
                for(auto &red : relTabela->second){
                    if(simbol->second.ime == red.imeSimbola && (simbol->second.globalni || simbol->second.eksterni)){
                        int offset = sekcija->second.brojac + 4 * (sekcija->second.bazenLiterala.size() + ns.redniBrojUBazenu) - ns.brojac - 4; 
                        sekcija->second.kod[ns.brojac] = offset & 0xFF; //D7..D0
                        sekcija->second.kod[ns.brojac+1] = (sekcija->second.kod[ns.brojac+1] & 0xF0) | ((offset >> 8) & 0x0F);  // c | D11..D8
                        return;
                    }
                    else if(simbol->second.imeSekcije == red.imeSimbola && (!simbol->second.globalni && !simbol->second.eksterni)){
                        int offset = sekcija->second.brojac + 4 * (sekcija->second.bazenLiterala.size() + ns.redniBrojUBazenu) - ns.brojac - 4; 
                        sekcija->second.kod[ns.brojac] = offset & 0xFF; //D7..D0
                        sekcija->second.kod[ns.brojac+1] = (sekcija->second.kod[ns.brojac+1] & 0xF0) | ((offset >> 8) & 0x0F);  // c | D11..D8
                        return;
                    }
                }
            }
        }

        RelokacioniRed temp;

        // ovo je za WORD_DIR
        if(ns.fleg == WORD_DIR){
            if(simbol->second.globalni || simbol->second.eksterni){
                temp.redniBrojSimbola = simbol->second.redniBrojSimbola;
                temp.imeSimbola = simbol->second.ime;
                temp.addend = 0;
                temp.offset = sekcija->second.brojac;
            }
            else{
                temp.redniBrojSimbola = simbol->second.redniBrojSekcije;
                temp.imeSimbola = simbol->second.imeSekcije;
                temp.addend = sekcija->second.brojac;
                temp.offset = 0;
            }
            tabelaRelokacionihTabela[ns.imeSekcije].push_back(temp);
            return;
        }

        //ovo je za LOAD

        int redniBroj = 0;

        for(auto &temp2: sekcija->second.bazenSimbola){
            if(temp2.simbol == ns.imeSimbola){
                redniBroj = temp2.redniBroj;
                int offset = sekcija->second.brojac + 4 * (sekcija->second.bazenLiterala.size() + ns.redniBrojUBazenu) - ns.brojac - 4; 
                // ovo moram da popravim
                /*
                sekcija->second.kod[ns.brojac+2] = offset & 0xFF;
                sekcija->second.kod[ns.brojac+3] = (offset >> 8) & 0xFF;
                */
                sekcija->second.kod[ns.brojac] = offset & 0xFF; //D7..D0
                sekcija->second.kod[ns.brojac+1] = (sekcija->second.kod[ns.brojac+1] & 0xF0) | ((offset >> 8) & 0x0F);  // c | D11..D8
                break;
            }
        }

        if(simbol->second.globalni || simbol->second.eksterni){
            temp.redniBrojSimbola = simbol->second.redniBrojSimbola;
            temp.imeSimbola = simbol->second.ime;
            temp.addend = 0;
            temp.offset = sekcija->second.brojac + 4*(sekcija->second.bazenLiterala.size() + redniBroj);
        }
        else{
            temp.redniBrojSimbola = simbol->second.redniBrojSekcije;
            temp.imeSimbola = simbol->second.imeSekcije;
            temp.addend = sekcija->second.brojac + 4*(sekcija->second.bazenLiterala.size() + redniBroj);
            temp.offset = 0;
        }
        tabelaRelokacionihTabela[ns.imeSekcije].push_back(temp);
    }


  