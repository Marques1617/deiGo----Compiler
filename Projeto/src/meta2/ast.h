#ifndef _AST_H
#define _AST_H

enum category { 
    Program, VarDecl, FuncDecl, FuncHeader, FuncParams, FuncBody, ParamDecl, Block, If, For, Return, Call, Print,
    ParseArgs, Or, And, Eq, Ne, Lt, Gt, Le, Ge, Add, Sub, Mul, Div, Mod, Not, Minus, Plus, Assign, Int, Float32,
    Bool, String, Natural, Identifier,Decimal, StrLit, Error
};

#define names {"Program", "VarDecl", "FuncDecl", "FuncHeader", "FuncParams", "FuncBody", "ParamDecl", "Block", "If", "For", "Return", "Call", "Print","ParseArgs", "Or", "And", "Eq", "Ne", "Lt", "Gt", "Le", "Ge", "Add", "Sub", "Mul", "Div", "Mod", "Not", "Minus", "Plus", "Assign", "Int", "Float32","Bool", "String", "Natural", "Identifier","Decimal", "StrLit","Error"};
struct node {
    enum category category;
    char *token;
    struct node *children;
    struct node *brother;
};

struct node *newnode(enum category category, char *token);
void addchild(struct node *parent, struct node *child);
void addbrother(struct node *node, struct node *newBrother);  
void check_brothers(struct node *node, enum category type);
int count_brothers(struct node *node);
void printAST(struct node *node, int depth);

#endif