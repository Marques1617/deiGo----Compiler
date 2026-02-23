%{

    /*Joao Pinho Marques 2022234692 */

    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <stdarg.h>
    #include "y.tab.h"
    #include "ast.h"
    #include "semantics.h"

    #define YY_USER_ACTION { syn_line = yylloc.first_line = line_index; syn_column = yylloc.first_column = column_index;}
    #define PASS_TOKEN() yylval.token = strdup(yytext);

    int yyparse(void);
    extern struct node *program;
    extern int prod_error;

    int syn_line = -1, syn_column = -1;


    /* place here any C variables and definitions */
    int line_index = 1;
    int column_index = 1;

    int line_aux;
    int column_aux;
    
    int flag=0;
    int flagL=0;
    int flagEof=0;

    void update_line(){
        line_index++;
        column_index = 1;        
    }

    void report_invalid_escape(){
        printf("Line %d, column %d: invalid escape sequence (\%s)\n", line_index, column_index, yytext);
    }

    void update_column(){
        column_index += yyleng;
    }

    int beginning_line=0;
    int beginning_column=0;

    void update_comment(){
        beginning_line=line_index;
        beginning_column=column_index;
    }

    int beginning_linec=0;
    int beginning_columnc=0;

    void update_string(){
        beginning_linec=line_index;
        beginning_columnc=column_index;
    }

    void report_unterminated_string(){
        printf("Line %d, column %d: unterminated string literal\n",beginning_linec, beginning_columnc);
    }
    
    void report_unterminated_comment(){
        printf("Line %d, column %d: unterminated comment\n",beginning_line,beginning_column);
    }

    void report_invalid_octal(){
        printf("Line %d, column %d: invalid octal constant (%s)\n", line_index, column_index, yytext);
    }
               
%}

digit           [0-9]
letter          [a-zA-Z]
newline         \n|\r|\r\n
whitespace      [ \t]
escape          [\f|\n|\r|\t|\\|\]
hex_digit       [0-9a-fA-F]
oct_digit       [0-7]
exponent        [eE][+-]?{digit}+
string 	        ["]([^\n\r\"\\]|(\\n|\\r|\\f|\\t|\\\\|\\\"))*["]
ESCAPE          \\[fnrt\\\"]
identifier      ({letter}|"_")({digit}|{letter}|"_")*
INVALID         \\.|\\
keyword         default|break|chan|case|const|continue|go|map|goto|import|interface|range|select|struct|switch|fallthrough|defer|type|"++"|"--"

%X COMMENT
%X STRLIT_STATE  

%%

{whitespace}+                   { update_column(); }
{newline}                       {
                                line_aux = line_index;
                                column_aux = column_index;
                                update_line();
                                if(flag){
                                    if(flagL == 1)printf("SEMICOLON\n");
                                        flag=0;
                                        PASS_TOKEN();
                                        if(flagL == 2) return SEMICOLON; 
                                    }else{
                                        flag=0;
                                        }
                                }

0[xX]{hex_digit}+               { if(flagL==1) printf("NATURAL(%s)\n", yytext); update_column();flag=1;PASS_TOKEN();if(flagL ==2){return NATURAL;}  }
0{oct_digit}+                   { if(flagL==1) printf("NATURAL(%s)\n", yytext); update_column();flag=1; PASS_TOKEN();if(flagL ==2){return NATURAL;} }
0{digit}+                       { report_invalid_octal();update_column();}
{digit}+                        { if(flagL==1) printf("NATURAL(%s)\n", yytext); update_column();flag=1;PASS_TOKEN();if(flagL ==2){ return NATURAL;} }
{digit}+"."{digit}*{exponent}?  { if(flagL==1) printf("DECIMAL(%s)\n", yytext); update_column();flag=1;PASS_TOKEN();if(flagL ==2){ return DECIMAL;} }
"."{digit}+{exponent}*          { if(flagL==1) printf("DECIMAL(%s)\n", yytext); update_column();flag=1;PASS_TOKEN();if(flagL ==2){ return DECIMAL;}  }
{digit}+{exponent}              { if(flagL==1) printf("DECIMAL(%s)\n", yytext); update_column();flag=1;PASS_TOKEN();if(flagL ==2){ return DECIMAL;} }

"/*"                            { BEGIN(COMMENT);update_comment();update_column();}
<COMMENT>("\n")                 { update_line(); }
<COMMENT>.                      { update_column(); }
<COMMENT><<EOF>>                { report_unterminated_comment();yyterminate(); }
<COMMENT>"*/"                   { BEGIN(INITIAL); update_column(); }

"//"[^\r\n]*                     {update_column();}

";"                                     { if(flagL == 1){printf("SEMICOLON\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return SEMICOLON;} }
","                                     { if(flagL == 1){printf("COMMA\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return COMMA;} }
"_"                                     { if(flagL == 1){ printf("BLANKID\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return BLANKID;} }
"="                                     { if(flagL == 1){printf("ASSIGN\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return ASSIGN;} }
"*"                                     { if(flagL == 1) {printf("STAR\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return STAR;}}
"/"                                     { if(flagL == 1) {printf("DIV\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return DIV;} }
"-"                                     { if(flagL == 1) {printf("MINUS\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return MINUS;} }
"+"                                     { if(flagL == 1) {printf("PLUS\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return PLUS;} }
"=="                                    { if(flagL == 1) {printf("EQ\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return EQ;} }
">="                                    { if(flagL == 1) {printf("GE\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return GE;} }
">"                                     { if(flagL == 1) {printf("GT\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return GT;} }
"{"                                     { if(flagL == 1) {printf("LBRACE\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return LBRACE;} }
"<="                                    { if(flagL == 1) {printf("LE\n");} update_column(); flag = 0;PASS_TOKEN(); if(flagL==2){return LE;} }
"("                                     { if(flagL == 1) {printf("LPAR\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return LPAR;} }
"["                                     { if(flagL == 1) {printf("LSQ\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return LSQ;} }
"<"                                     { if(flagL == 1) {printf("LT\n");} update_column(); flag = 0; PASS_TOKEN();if(flagL==2){return LT;}}
"%"                                     { if(flagL == 1) {printf("MOD\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return MOD;} }
"!="                                    { if(flagL == 1) {printf("NE\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return NE;} }
"!"                                     { if(flagL == 1) {printf("NOT\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return NOT;} }
"&&"                                    { if(flagL == 1) {printf("AND\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2) {return AND;}}
"||"                                    { if(flagL == 1) {printf("OR\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return OR;} }
"}"                                     { if(flagL == 1) {printf("RBRACE\n");} update_column(); flag = 1;PASS_TOKEN();if(flagL==2){return RBRACE;} }
")"                                     { if(flagL == 1) {printf("RPAR\n");} update_column(); flag = 1;PASS_TOKEN();if(flagL==2){return RPAR;} }
"]"                                     { if(flagL == 1) {printf("RSQ\n");} update_column(); flag = 1;PASS_TOKEN();if(flagL==2){return RSQ;} }
"package"                               { if(flagL == 1) {printf("PACKAGE\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return PACKAGE;}}
"return"                                { if(flagL == 1) {printf("RETURN\n");} update_column(); flag = 1;PASS_TOKEN();if(flagL==2){return RETURN;} }
"else"                                  { if(flagL == 1) {printf("ELSE\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return ELSE;} }
"for"                                   { if(flagL == 1) {printf("FOR\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return FOR;} }
"if"                                    { if(flagL == 1) {printf("IF\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return IF;} }
"var"                                   { if(flagL == 1) {printf("VAR\n");} update_column(); flag = 0; PASS_TOKEN();if(flagL==2){return VAR;}}
"int"                                   { if(flagL == 1) {printf("INT\n");}update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return INT;} }
"float32"                               { if(flagL == 1) {printf("FLOAT32\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return FLOAT32;} }
"bool"                                  { if(flagL == 1) {printf("BOOL\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return BOOL;} }
"string"                                { if(flagL == 1) {printf("STRING\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return STRING;} }
"fmt.Println"                           { if(flagL == 1) {printf("PRINT\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2) {return PRINT;}}
"strconv.Atoi"                          { if(flagL == 1) {printf("PARSEINT\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return PARSEINT;}}
"func"                                  { if(flagL == 1) {printf("FUNC\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return FUNC;} }
"os.Args"                               { if(flagL == 1) {printf("CMDARGS\n");} update_column(); flag = 0;PASS_TOKEN();if(flagL==2){return CMDARGS;} }

{keyword}                               { if(flagL == 1) {printf("RESERVED(%s)\n",yytext);}update_column(); PASS_TOKEN();flag=0;if(flagL==2){return RESERVED;} }

{identifier}                            { if(flagL == 1) {printf("IDENTIFIER(%s)\n", yytext);} update_column(); PASS_TOKEN();flag=1;if(flagL==2){return IDENTIFIER;}}

\"                                    {BEGIN(STRLIT_STATE);update_string();update_column();}
<STRLIT_STATE>{ESCAPE}                {update_column();}
<STRLIT_STATE>{INVALID}               {report_invalid_escape();update_column();}
<STRLIT_STATE><<EOF>>                 {BEGIN(INITIAL);flagEof=1;report_unterminated_string();update_column();yyterminate();}
<STRLIT_STATE>{newline}               {BEGIN(INITIAL);report_unterminated_string(); update_line(); } 
<STRLIT_STATE>\"                      {BEGIN(INITIAL); update_column(); }
<STRLIT_STATE>.                       {update_column();}

{string}                              {if(flagL == 1 ) printf("STRLIT(%s)\n", yytext);update_column(); PASS_TOKEN();flag=1;if(flagL==2){return STRLIT;}}

<<EOF>>                             {
                                        update_column();
                                        if(flag){
                                            if(flagL ==1) printf("SEMICOLON\n");
                                            flag = 0;
                                            PASS_TOKEN();
                                            if(flagL ==2) return SEMICOLON;
                                        }
                                        return 0;
                                }

.                                   { printf("Line %d, column %d: illegal character (%s)\n", line_index,column_index,yytext); update_column();}

%%
extern int yylex();
int main(int argc, char* argv[]) {
    /* Check if the -l or -t flag is present */
    if(argc > 1){
        if(strcmp(argv[1], "-l") == 0){
            flagL=1;
            yylex();
        }
        if(strcmp(argv[1], "-t") == 0){
            flagL=2;
            yyparse();
            if(prod_error==0){
                printAST(program, 0);
            }
        }
        if(strcmp(argv[1], "-s") == 0){
            flagL=2;
            yyparse();  
            if(prod_error == 0){
                prod_error = check_program(program);
                printGlobalSymbolTable();
                printAST(program, 0);
            }
        }
    }else if(argc==1){
        flagL=2;
        yyparse();

        if(prod_error == 0){
            prod_error = check_program(program);
        }
    }

    return 0;
}

int yywrap() 
{  /* called on EOF, return 1 to terminate */
    return 1;
}

void yyerror (char *s) {
    if(flagEof){
            printf("Line %d, column %d: %s: %s\n", line_aux, column_aux, s, yytext);

        } else if(strcmp(yytext, "\r") == 0 || strcmp(yytext, "\n") == 0){
            printf("Line %d, column %d: %s: %s\n", line_index-1, column_aux, s, yytext);

        } else {
            printf("Line %d, column %d: %s: %s\n", line_index, column_index-yyleng, s, yytext);
        }
}