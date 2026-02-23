/* START definitions section -- C code delimited by %{ ... %} and token declarations */

%{
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include "ast.h"
    
    int yylex(void);
    void yyerror (char *s);
    extern char* yytext; 

    struct node* program;
    struct node* auxNode;
    struct node* auxNode2;
    struct node* auxNode3;
    
    int prod_error=0;
    
%}

%union{
    char *token;
    struct node *node;
    struct info_token *info_token;
}

%locations
%{
#define LOCATE(info_token, line_index, column_index) { info_token->line = line_index; info_token->column = column_index; }
%}


%token<token>         SEMICOLON COMMA BLANKID ASSIGN STAR DIV MINUS PLUS EQ GE GT LBRACE LE LPAR LSQ LT MOD NE NOT AND OR RBRACE RPAR RSQ PACKAGE RETURN ELSE FOR IF VAR INT FLOAT32 BOOL STRING PRINT PARSEINT FUNC CMDARGS
%token<token>  IDENTIFIER STRLIT NATURAL DECIMAL RESERVED

%left COMMA
%right ASSIGN
%left OR 
%left AND
%left LT GT LE GE  EQ NE
%left PLUS MINUS
%left STAR DIV MOD
%right NOT

%nonassoc ELSE_IF
%nonassoc ELSE
%nonassoc RPAR LPAR LSQ RSQ

%type <node> Program Declarations VarDeclaration VarSpec CommaAux Type FuncDeclaration Parameters ParamAux FuncBody VarsAndStatements Statement StatementAux ParseArgs FuncInvocation ExprAux Expr  

/* START grammar rules section -- BNF grammar */

%%
Program: 
        PACKAGE IDENTIFIER SEMICOLON Declarations {
                                                    $$ = program = newnode(Program, NULL);
                                                    addchild(program,$4);
                                                  }
;

Declarations:   
                VarDeclaration SEMICOLON Declarations {$$=$1;addbrother($$,$3); LOCATE($$->info,@1.first_line, @1.first_column);} 
                | FuncDeclaration SEMICOLON Declarations {$$=$1; addbrother($$, $3);LOCATE($$->info,@1.first_line, @1.first_column);}
                |{$$=NULL;}
                
;

VarDeclaration: 
                VAR VarSpec  {$$=$2;}
                | VAR LPAR VarSpec SEMICOLON RPAR {$$=$3;}
;                            

VarSpec: IDENTIFIER CommaAux Type {
                        $$= newnode(VarDecl,NULL);
                        addchild($$,$3);
                        addchild($$,newnode(Identifier,$1));
                        checkBrothers($2, $3->category);
                        addbrother($$,$2);
                        LOCATE($$->children->brother->info, @1.first_line, @1.first_column); 
                        
                    }
;

CommaAux:                            
          COMMA IDENTIFIER CommaAux {$$= newnode(VarDecl,NULL);
                                      addchild($$, newnode(Identifier, $2));
                                      LOCATE($$->children->info, @2.first_line,@2.first_column);
                                      addbrother($$,$3);
                                     }
          | {$$=NULL;}
;

Type:   INT         {$$= newnode(Int,NULL);}
        | FLOAT32   {$$ = newnode(Float32,NULL);}
        | BOOL      {$$ = newnode(Bool,NULL);}
        | STRING    {$$ = newnode(String,NULL);}
;

FuncDeclaration: 

                 FUNC IDENTIFIER LPAR Parameters RPAR Type FuncBody    {$$=newnode(FuncDecl, NULL);
                                                                         auxNode = newnode(FuncHeader, NULL);
                                                                         auxNode2= newnode(Identifier,$2);
                                                                         addchild(auxNode, auxNode2); 
                                                                         addchild(auxNode, $6); 
                                                                         addchild(auxNode,$4); 
                                                                         addchild($$,auxNode);
                                                                         addchild($$,$7);
                                                                         LOCATE($$->children->children->info, @2.first_line, @2.first_column);} 

                | FUNC IDENTIFIER LPAR RPAR FuncBody                     {$$=newnode(FuncDecl,NULL);
                                                                            auxNode=newnode(FuncHeader,NULL);
                                                                            auxNode2=newnode(Identifier,$2);
                                                                            auxNode3=newnode(FuncParams,NULL);

                                                                            addchild(auxNode,auxNode2);
                                                                            addchild(auxNode,auxNode3);

                                                                            addchild($$,auxNode);
                                                                            addchild($$,$5);
                                                                            LOCATE($$->children->children->info, @2.first_line, @2.first_column);} 

                | FUNC IDENTIFIER LPAR Parameters RPAR FuncBody         {$$=newnode(FuncDecl,NULL); 
                                                                        auxNode=newnode(FuncHeader,NULL);
                                                                        addchild(auxNode,newnode(Identifier,$2));

                                                                        addchild(auxNode,$4);

                                                                        addchild($$,auxNode);
                                                                        addchild($$,$6);
                                                                        LOCATE($$->children->children->info, @2.first_line, @2.first_column);} 

                | FUNC IDENTIFIER LPAR RPAR Type FuncBody               {$$=newnode(FuncDecl, NULL);
                                                                         auxNode = newnode(FuncHeader, NULL); 
                                                                         auxNode2 = newnode(Identifier, $2);

                                                                         addchild(auxNode, auxNode2); 
                                                                         addchild(auxNode, $5);
                                                                         addchild(auxNode,newnode(FuncParams,NULL));
                                                                         
                                                                         addchild($$,auxNode);
                                                                         addchild($$,$6);
                                                                         LOCATE($$->children->children->info, @2.first_line, @2.first_column);} 

;

Parameters: IDENTIFIER Type ParamAux                                    {$$=newnode(FuncParams, NULL); 
                                                                        auxNode = newnode(ParamDecl, NULL); 
                                                                        addchild(auxNode, $2); 
                                                                        addchild(auxNode, newnode(Identifier, $1)); 
                                                                        addchild($$, auxNode);
                                                                        addchild($$, $3);
                                                                        LOCATE($$->children->children->brother->info,@1.first_line, @1.first_column);}
;

ParamAux:                                                               
                COMMA IDENTIFIER Type ParamAux                        {$$=newnode(ParamDecl,NULL); addchild($$,$3);auxNode= newnode(Identifier,$2);addchild($$,auxNode);  addbrother($$,$4);
                                                                      LOCATE($$->children->brother->info,@2.first_line, @2.first_column) }
                |                                                     {$$=NULL;}  
;

FuncBody: LBRACE VarsAndStatements RBRACE                               { $$=newnode(FuncBody,NULL);addchild($$,$2); }
;

VarsAndStatements:               
            VarsAndStatements VarDeclaration  SEMICOLON                 {if($1 == NULL){$$ = $2;}else{ $$ = $1; addbrother($1, $2);}}
            | VarsAndStatements Statement SEMICOLON                     {if($1 == NULL){$$ = $2;}else{ $$ = $1; addbrother($1, $2);}}
            | VarsAndStatements SEMICOLON                               {$$=$1;}
            |                                                           {$$=NULL;}

;

Statement: 

            IDENTIFIER ASSIGN Expr                                       {$$=newnode(Assign,NULL);auxNode = newnode(Identifier, $1); addchild($$, auxNode); addchild($$, $3);
            
                                                                        LOCATE($$->info, @2.first_line, @2.first_column);  
                                                                        LOCATE(auxNode->info,@1.first_line, @1.first_column)} 
            
            | LBRACE StatementAux RBRACE                                { if($2 == NULL){
                                                                                $$=NULL;
                                                                            }else{
                                                                                if(countBrothers($2)>1){
                                                                                    $$ = newnode(Block, NULL);
                                                                                    addchild($$, $2);
                                                                                } else{
                                                                                    $$ = $2;
                                                                                }
                                                                            }
                                                                        } 

            | IF Expr LBRACE StatementAux RBRACE ELSE LBRACE StatementAux RBRACE {$$ = newnode(If, NULL);

                                                                                // If block
                                                                                auxNode = newnode(Block, NULL);
                                                                                addchild(auxNode, $4);

                                                                                // Else block
                                                                                auxNode2 = newnode(Block, NULL);
                                                                                addchild(auxNode2, $8);

                                                                                addchild($$, $2);
                                                                                addchild($$, auxNode);
                                                                                addchild($$, auxNode2);}

           | IF Expr LBRACE StatementAux RBRACE %prec ELSE_IF           {$$=newnode(If,NULL);
                                                                        auxNode=newnode(Block,NULL);
                                                                        addchild(auxNode,$4);
   
                                                                        addchild($$,$2);
                                                                        addchild($$,auxNode);
                                                                        addchild($$,newnode(Block,NULL));
                                                                        
                                                                        }

           | FOR Expr LBRACE StatementAux RBRACE                        {$$=newnode(For,NULL);auxNode=newnode(Block,NULL);addchild(auxNode,$4);addchild($$,$2);addchild($$,auxNode);}

           | FOR LBRACE StatementAux RBRACE                             {$$=newnode(For,NULL);auxNode=newnode(Block,NULL);addchild(auxNode,$3);addchild($$,auxNode);}
           
           | RETURN Expr                                                {$$=newnode(Return, NULL); addchild($$, $2);
                                                                        LOCATE($$->info,@1.first_line, @1.first_column);} 
           | RETURN                                                     {$$=newnode(Return, NULL);
                                                                        LOCATE($$->info,@1.first_line, @1.first_column);} 
           | FuncInvocation                                             {$$=$1;} 
           | ParseArgs                                                  {$$=$1;}
           | PRINT LPAR Expr RPAR                                       {$$=newnode(Print, NULL); addchild($$, $3);}
           | PRINT LPAR STRLIT RPAR                                     {$$=newnode(Print, NULL);addchild($$,newnode(StrLit,$3));}
;          | error                                                      {prod_error++;$$=NULL;}

StatementAux:                                                                    
        Statement SEMICOLON StatementAux                                        { if($$ == NULL){ $$ = $3; } else { $$ = $1; addbrother($1, $3); }} 
        |                                                                       {$$=NULL;}
;

ParseArgs: IDENTIFIER COMMA BLANKID ASSIGN PARSEINT LPAR CMDARGS LSQ Expr RSQ RPAR {$$=newnode(ParseArgs, NULL); auxNode = newnode(Identifier, $1); addbrother(auxNode, $9);addchild($$, auxNode);
                                                                                    LOCATE($$->children->info, @1.first_line, @1.first_column);} /* VER MELHOR AINDA N ESTA CONCLUIDO*/
           |IDENTIFIER COMMA BLANKID ASSIGN PARSEINT LPAR error RPAR               { prod_error++;$$=NULL;} 
;

FuncInvocation:  
                 IDENTIFIER LPAR Expr ExprAux RPAR  {$$=newnode(Call,NULL);auxNode=newnode(Identifier,$1);addbrother(auxNode,$3);addbrother(auxNode,$4);addchild($$,auxNode);
                                                            LOCATE(auxNode->info, @1.first_line, @1.first_column);}

                |IDENTIFIER LPAR RPAR                 {$$=newnode(Call,NULL);addchild($$,newnode(Identifier,$1));
                                                        LOCATE($$->children->info, @1.first_line, @1.first_column);} 
                | IDENTIFIER LPAR error RPAR         {prod_error++;$$=NULL;} 
;

ExprAux:        
                 COMMA Expr ExprAux                 {$$ = $2; addbrother($$,$3);
                                                    } 
                |                                   {$$=NULL;}
;

Expr:
        
       Expr OR Expr                {$$=newnode(Or,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);}                    
    |   Expr AND Expr               {$$=newnode(And,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr LT Expr                {$$=newnode(Lt,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr GT Expr                {$$=newnode(Gt,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr EQ Expr                {$$=newnode(Eq,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr NE Expr                {$$=newnode(Ne,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr LE Expr                {$$=newnode(Le,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr GE Expr                {$$=newnode(Ge,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr PLUS Expr              {$$=newnode(Add,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);}       
    |   Expr MINUS Expr             {$$=newnode(Sub,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr STAR Expr              {$$=newnode(Mul,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr DIV Expr               {$$=newnode(Div,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   Expr MOD Expr               {$$=newnode(Mod,NULL);addchild($$,$1);addchild($$,$3);LOCATE($$->info, @2.first_line, @2.first_column);} 
    |   NOT Expr   %prec NOT        {$$ = newnode(Not, NULL); addchild($$,$2);LOCATE($$->info, @1.first_line, @1.first_column);}
    |   MINUS Expr %prec NOT        {$$ = newnode(Minus, NULL); addchild($$,$2);
                                    LOCATE($$->info, @1.first_line, @1.first_column)} 
    |   PLUS Expr  %prec NOT        {$$ = newnode(Plus, NULL); addchild($$,$2);LOCATE($$->info, @1.first_line, @1.first_column)}    
    |   NATURAL                     {$$=newnode(Natural,$1);LOCATE($$->info,@1.first_line, @1.first_column);} 
    |   DECIMAL                     {$$=newnode(Decimal,$1);LOCATE($$->info,@1.first_line, @1.first_column);}  
    |   IDENTIFIER                  {$$=newnode(Identifier,$1);LOCATE($$->info,@1.first_line, @1.first_column);}       
    |   FuncInvocation              {$$=$1;LOCATE($$->info,@1.first_line, @1.first_column)} 
    |   LPAR Expr RPAR              {$$=$2;LOCATE($2->info,@2.first_line, @2.first_column);}  
    |   LPAR error RPAR             {prod_error++;$$= NULL;}
   
;     

%%

/* START subroutines section */

// all needed functions are collected in the .l and ast.* files
