%{
  #include "./inc/assembler.hpp"
  #include <string>
  #include <vector>
  #include <iostream>

  using namespace std;

  int yylex();
  void yyerror(const char*s){
    cerr << "GRESKA PRI PARSIRANJU";
  }
  int operand_tip = -1;
  int operand_literal = -1;
  int operand_reg = -1;
  const char* operand_simbol = "";


  extern Assembler* assembler;

%}

// %debug

%union {
  int ival;
  char* sval;
  void* slist;  // lista simbola
}

%type <slist> lista_simbola
%type <slist> lista_simbola_ili_literala
%type <ival> literal
%type <sval> operand


%token <ival> GPR CSR LITERAL_DEC LITERAL_HEX
%token <sval> SYMBOL LABEL


%token GLOBAL EXTERN SECTION WORD SKIP END


%token HALT INT IRET CALL RET JMP BEQ BNE BGT
%token PUSH POP XCHG ADD SUB MUL DIV NOT AND
%token OR XOR SHL SHR LD ST CSRRD CSRWR


%token ZAREZ TACKA DVOTACKA PROCENAT PLUS MINUS
%token DOLAR UGLASTA_OTVORENA UGLASTA_ZATVORENA


%token END_LINE


// fali mi ovde pre samih definicija nesto


%%


program:  novi_redovi program
          |
          program linija novi_redovi
          |
          program linija
          |
          linija novi_redovi
          |
          linija;
          

novi_redovi: novi_redovi END_LINE
              |
              END_LINE;




linija: LABEL
        {
          assembler->LABEL_handler($1);
        }
        |
        LABEL operacija
        {
          assembler->LABEL_handler($1);
        }
        |
        operacija;


operacija: direktiva
            |
            naredba;





direktiva: GLOBAL lista_simbola
            {
              assembler->GLOBAL_handler(*(vector<string>*)$2);
            }
            |
            EXTERN lista_simbola
            {
              assembler->EXTERN_handler(*(vector<string>*)$2);
            }
            |
            SECTION SYMBOL
            {
              assembler->SECTION_handler($2);
            }
            |
            WORD lista_simbola_ili_literala
            {
              assembler->WORD_handler(*(vector<string>*)$2);
            }
            |
            SKIP literal
            {
              assembler->SKIP_handler($2);
            }
            |
            END
            {
                assembler->END_handler();
            };


lista_simbola: lista_simbola ZAREZ SYMBOL
                {
                  auto vec = (vector<string>*)$1;
                  vec->push_back($3);
                  $$ = vec;
                }
                |
                SYMBOL
                {
                  auto vec = new vector<string>();
                  vec->push_back($1);
                  $$ = vec;
                };


lista_simbola_ili_literala: lista_simbola_ili_literala ZAREZ literal
                            {
                              char buf[32];
                              sprintf(buf, "%d", $3);
                              auto vec = (vector<string>*)$1;
                              vec->push_back(string(buf));
                              $$ = vec; 
                            }
                            |
                            lista_simbola_ili_literala ZAREZ SYMBOL
                            {
                              auto vec = (vector<string>*)$1;
                              vec->push_back($3);
                              $$ = vec;
                            }
                            |
                            literal
                            {
                              char buf[32];
                              sprintf(buf, "%d", $1);
                              auto vec = new vector<string>();
                              vec->push_back(string(buf));
                              $$ = vec;   
                            }
                            |
                            SYMBOL
                            {
                              auto vec = new vector<string>();
                              vec->push_back($1);
                              $$ = vec;
                            };


literal: LITERAL_DEC
          |
          LITERAL_HEX;




naredba: HALT
          {
            assembler->HALT_handler();
          }
          |
          INT
          {
            assembler->INT_handler();
          }
          |
          IRET
          {
            assembler->IRET_handler();
          }
          |
          CALL operand
          {
            assembler->CALL_handler(operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          RET
          {
            assembler->RET_handler();
          }
          |
          JMP operand
          {
            assembler->JMP_handler(operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          BEQ GPR ZAREZ GPR ZAREZ operand
          {
            assembler->BEQ_handler($2, $4, operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          BNE GPR ZAREZ GPR ZAREZ operand
          {
            assembler->BNE_handler($2, $4, operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          BGT GPR ZAREZ GPR ZAREZ operand
          {
            assembler->BGT_handler($2, $4, operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          PUSH GPR
          {
            assembler->PUSH_handler($2);
          }
          |
          POP GPR
          {
            assembler->POP_handler($2);
          }
          |
          XCHG GPR ZAREZ GPR
          {
            assembler->XCHG_handler($2, $4);
          }
          |
          ADD GPR ZAREZ GPR
          {
            assembler->ADD_handler($2, $4);
          }
          |
          SUB GPR ZAREZ GPR
          {
            assembler->SUB_handler($2, $4);
          }
          |
          MUL GPR ZAREZ GPR
          {
            assembler->MUL_handler($2, $4);
          }
          |
          DIV GPR ZAREZ GPR
          {
            assembler->DIV_handler($2, $4);
          }
          |
          NOT GPR
          {
            assembler->NOT_handler($2);
          }
          |
          AND GPR ZAREZ GPR
          {
            assembler->AND_handler($2, $4);
          }
          |
          OR GPR ZAREZ GPR
          {
            assembler->OR_handler($2, $4);
          }
          |
          XOR GPR ZAREZ GPR
          {
            assembler->XOR_handler($2, $4);
          }
          |
          SHL GPR ZAREZ GPR
          {
            assembler->SHL_handler($2, $4);
          }
          |
          SHR GPR ZAREZ GPR
          {
            assembler->SHR_handler($2, $4);
          }
          |
          LD operand ZAREZ GPR
          {
            assembler->LD_handler($4, operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          ST GPR ZAREZ operand
          {
            assembler->ST_handler($2, operand_tip, operand_literal, operand_simbol, operand_reg);
            operand_tip = -1;
            operand_literal = -1;
            operand_reg = -1;
            operand_simbol = "";
          }
          |
          CSRRD CSR ZAREZ GPR
          {
            assembler->CSRRD_handler($2, $4);
          }
          |
          CSRWR GPR ZAREZ CSR
          {
            assembler->CSRWR_handler($2, $4);
          };


operand: DOLAR literal  // vrednost literala
          {
            operand_tip = 1;
            operand_literal = $2;
          }
          |
          DOLAR SYMBOL  // vrednost simbola
          {
            operand_tip = 2;
            operand_simbol = $2;
          }
          |
          literal // vrednost iz MEM na adresi literala
          {
            operand_tip = 3;
            operand_literal = $1;
          }
          |
          SYMBOL  // vrednost iz MEM na adresi SYMBOL
          {
            operand_tip = 4;
            operand_simbol = $1;
          }
          |
          GPR // vrednost GPR
          {
            operand_tip = 5;
            operand_reg = $1;
          }
          |
          UGLASTA_OTVORENA GPR UGLASTA_ZATVORENA  // vrednost iz MEM na adresi iz GPR
          {
            operand_tip = 6;
            operand_reg = $2;
          }
          |
          UGLASTA_OTVORENA GPR PLUS literal UGLASTA_ZATVORENA  // vrednost iz MEM na adresi iz GPR + vrednost literala
          {
            operand_tip = 7;
            operand_reg = $2;
            operand_literal = $4;
          }
          |
          UGLASTA_OTVORENA GPR PLUS SYMBOL UGLASTA_ZATVORENA  // vrednost iz MEM na adresi iz GPR + vrednost simbola
          {
            operand_tip = 8;
            operand_reg = $2;
            operand_simbol = $4;
          };
          