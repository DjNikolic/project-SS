%{
  #include "bison.tab.hpp"
%}

%option noyywrap


%%


".global" { return GLOBAL; }
".extern" { return EXTERN; }
".section" { return SECTION; }
".word" { return WORD; }
".skip" { return SKIP; }
".end" { return END; }


"halt" { return HALT; }
"int" { return INT; }
"iret" { return IRET; }
"call" { return CALL; }
"ret" { return RET; }
"jmp" { return JMP; }
"beq" { return BEQ; }
"bne" { return BNE; }
"bgt" { return BGT; }
"push" { return PUSH; }
"pop" { return POP; }
"xchg" { return XCHG; }
"add" { return ADD; }
"sub" { return SUB; }
"mul" { return MUL; }
"div" { return DIV; }
"not" { return NOT; }
"and" { return AND; }
"or" { return OR; }
"xor" { return XOR; }
"shl" { return SHL; }
"shr" { return SHR; }
"ld" { return LD; }
"st" { return ST; }
"csrrd" { return CSRRD; }
"csrwr" { return CSRWR; }


"," { return ZAREZ; }
"." { return TACKA; }
":" { return DVOTACKA; }
"%" { return PROCENAT; }
"$" { return DOLAR; }
"+" { return PLUS; }
"-" { return MINUS; }

"[" { return UGLASTA_OTVORENA; }
"]" { return UGLASTA_ZATVORENA; }



%r([0-9]|1[0-5]) { yylval.ival= atoi(yytext+2); return GPR; }
%sp { yylval.ival= 14; return GPR; }
%pc { yylval.ival= 15; return GPR; }
%status { yylval.ival= 0; return CSR; }
%handler { yylval.ival= 1; return CSR; }
%cause { yylval.ival= 2; return CSR; }


-?[0-9]+ { yylval.ival = atoi(yytext);  return LITERAL_DEC; }
0x[0-9A-Fa-f]+ { yylval.ival = strtol(yytext, NULL, 16);  return LITERAL_HEX; }


[A-Za-z][A-Za-z0-9_]* { yylval.sval = strdup(yytext); return SYMBOL; }


[A-Za-z][A-Za-z0-9_]*: {
  yytext[yyleng-1] = '\0'; // skidamo ovim poslednji karakter sto je DVOTACKA
  yylval.sval = strdup(yytext);
  return LABEL;
}


"#"[^\n]* {}  // komentar
[' '\t\r\f]+ {}  // beli karakteri
\n { return END_LINE; }


. { printf("Greska - token '%s' nije prepoznao leksicki analizator", yytext); }


%%