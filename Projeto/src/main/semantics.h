#ifndef _SEMANTICS_H
#define _SEMANTICS_H

#include "ast.h"


struct symbol_list {
	char *identifier;
	enum type type;
    int is_param;                       // Flag to indicate if the symbol is a parameter. 1 if it is, 0 otherwise.
    int is_func;                        // Flag to indicate if the symbol is a function. 1 if it is, 0 otherwise.
    int is_declared;                    // Flag to indicate if the symbol is declared. 1 if it is, 0 otherwise.
    int is_used;                        // Flag to indicate if the symbol is used. 1 if it is, 0 otherwise.
    int is_global;                      // Flag to indicate if the symbol is global. 1 if it is, 0 otherwise.
	struct node *node;                  // FuncDecl
	struct symbol_list *next;
};


struct table {
    char* name;                         // Name.
    char* type;                         // Global || Local
    char* params;                       // Parameters.
    struct symbol_list* first_symbol;   // first symbol of the table.
    struct table* next;                 // Pointer to the next table.
};

int check_program(struct node *program);
void CheckFuncDecl(struct node *func_decl);
void CheckVardecl(struct table* table,struct node *var_decl);
struct symbol_list* SearchSymbol(struct table *table, struct node *id);
struct table* newTable(char *name, char *type, struct node *node);
void insertTable(struct table *table);
struct symbol_list* insertSymbol(struct table* table, char* identifier, enum type type, struct node* node);
//
void check_func_type(struct node *func_decl, struct table *local_table);
void check_parameters(struct table* table, struct node* parameters);
void checkBody(struct node *body, struct table *local_table);
void printGlobalSymbolTable();
void checkExpression(struct table* table, struct node* expression);
void checkOperators(struct node* left, struct node* right, struct node* operation);
void anotate(struct node* node);
void checkUnusedSymbols(struct table* table, struct node* node);
char* Oper_to_Str(enum category cat);
struct table* findTable(char* name, char* params);
char* getParams(struct node* node);
#endif

