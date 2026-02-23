#ifndef _AST_H
#define _AST_H

enum category { 
    Program, VarDecl, FuncDecl, FuncHeader, FuncParams, FuncBody, ParamDecl, Block, If, For, Return, Call, Print,
    ParseArgs, Or, And, Eq, Ne, Lt, Gt, Le, Ge, Add, Sub, Mul, Div, Mod, Not, Minus, Plus, Assign, Int, Float32,
    Bool, String, Natural, Identifier,Decimal, StrLit, Error
};

typedef enum type {
    integer, float32, boolean, string, None
} type;

#define names {"Program", "VarDecl", "FuncDecl", "FuncHeader", "FuncParams", "FuncBody", "ParamDecl", "Block", "If", "For", "Return", "Call", "Print","ParseArgs", "Or", "And", "Eq", "Ne", "Lt", "Gt", "Le", "Ge", "Add", "Sub", "Mul", "Div", "Mod", "Not", "Minus", "Plus", "Assign", "Int", "Float32","Bool", "String", "Natural", "Identifier","Decimal", "StrLit","Error"};

struct info_token{
    int line;
    int column;
    enum type type;
    char* annotation;
};

struct node {
    enum category category;
    char *token;        
    struct info_token *info;
    struct node *children;
    struct node *brother;
};

struct node *newnode(enum category category, char *token);
void addchild(struct node *parent, struct node *child);
void addbrother(struct node *node, struct node *newBrother);  
void checkBrothers(struct node *node, enum category type);
int countBrothers(struct node *node);
void printAST(struct node *node, int depth);
const char* cat_to_str(enum category t);
type cat_to_type(enum category cat);
char* type_to_str(enum type t);

#endif