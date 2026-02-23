#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantics.h"
#include "ast.h"

struct table *main_table = NULL;

int semantic_errors = 0;

int check_program(struct node *program){

    main_table = newTable("", "Global", program->children);// program->children = FuncDecl

    struct node *current = program->children; // VarDecl or FuncDecl

    while(current != NULL){

        if(current->category == FuncDecl){ // FuncDecl
            CheckFuncDecl(current);
        }

        if(current->category == VarDecl){ // VarDecl
            CheckVardecl(main_table, current);
        }
        current = current->brother; // Next VarDecl or FuncDecl
    }

    current = program->children; // FuncDecl || VarDecl

    while(current != NULL){
        anotate(current);
        current = current->brother; // FuncDecl || VarDecl
    }

    checkUnusedSymbols(main_table, program);

    return semantic_errors;
}

void checkUnusedSymbols(struct table* table, struct node* node){

    struct table* aux = main_table->next;

    while(aux != NULL){
        struct symbol_list* symbols = aux->first_symbol;
        while(symbols != NULL){ 
            if(symbols->is_used == 0 && symbols->is_func == 0 && symbols->is_param == 0){
                struct node* node = symbols->node->children->brother;//Identifier
                printf("Line %d, column %d: Symbol %s declared but never used\n", node->info->line, node->info->column, symbols->identifier);
                semantic_errors++;
            }
            symbols = symbols->next;
        }
        aux = aux->next;
    }
                                  
}

void CheckFuncDecl(struct node *func_decl){
    struct node *current = func_decl->children; // FuncHeader
    struct node *id = current->children; // Identifier
    struct node *aux = id->brother; // FuncParams or type

    if(SearchSymbol(main_table,id) == NULL){

        // Insert the function in the global symbol table
        if(aux->category != FuncParams){
            insertSymbol(main_table, id->token,aux ->info->type, func_decl);
        }else {
            insertSymbol(main_table, id->token,None, func_decl);
        }

        // Create a new local symbol table for the function
        struct table* local_table = newTable(id->token, "Function", func_decl);

        check_func_type(func_decl, local_table);

        struct node *current = func_decl->children->children->brother; // FuncParams or type
        if(current->category == FuncParams ){  
            if(current->children != NULL){     
                check_parameters(local_table, current); //current = FuncParams    
            }
        }else if(current->category != FuncParams){    
            check_parameters(local_table, current->brother); //current->brother = FuncParams
        }

        if(func_decl->children->brother != NULL){   // FuncBody
            checkBody(func_decl->children->brother, local_table);
        }

        insertTable(local_table);

    }else {
        printf("Line %d, column %d: Symbol %s already defined\n", id->info->line, id->info->column, id->token);
        semantic_errors++;
    }
}

void check_func_type(struct node *func_decl, struct table *local_table){

    type type = func_decl->children->children->brother->info->type; // type = Type (return type)
    enum category category = func_decl->children->children->brother->category; // category = must be != FuncParams

    if(category == FuncParams){
        type = None;    // function has no return type
    }

    insertSymbol(local_table, "return", type, func_decl);
}

void check_parameters(struct table* table, struct node* parameters){
    // parameters = FuncParams
    struct node* param_list = parameters->children; // param_list = ParamDecl

    while(param_list != NULL){
        struct node* id = param_list->children->brother; // id = Identifier
        type type = param_list->children->info->type; // type = Type
        
        if(SearchSymbol(table, id) == NULL){
            struct symbol_list* symbol = insertSymbol(table, id->token, type, param_list);
            symbol->is_param = 1;
        } else {
            printf("Line %d, column %d: Symbol %s already defined\n", id->info->line,id->info->column,id->token);
            semantic_errors++;
        }

        param_list = param_list->brother;   // next ParamDecl
    }
}

void checkBody(struct node* body, struct table* table){
    // body = FuncBody

    struct node* current = body->children;  // Vardecl OR Statement

    while(current != NULL){
        if(current->category == VarDecl){
            CheckVardecl(table, current);
        }
        current = current->brother;
    }
}

// insert a new symbol in the local symbol table
struct symbol_list* insertSymbol(struct table* table, char* identifier, enum type type, struct node* node){
    struct symbol_list* new = (struct symbol_list*) malloc(sizeof(struct symbol_list));
    *new = (struct symbol_list) {
        .identifier = strdup(identifier),
        .type = type,
        .node = node,
        .is_param = 0,
        .is_func = node->category == FuncDecl ? 1 : 0,   // 1 if symbol is a function, 0 otherwise
        .is_used = 0,
        .is_declared = 0,
        .is_global = strcmp(table->name, "Global") == 0 ? 1 : 0, // 1 if symbol is global, 0 otherwise
        .next = NULL
    };

    struct symbol_list* symbols = table->first_symbol;
    if(symbols == NULL){
        table->first_symbol = new;  /* insert new symbol at the begining of the list */
    } else {
        while(symbols->next != NULL){

            if(strcmp(symbols->identifier, identifier) == 0){
                free(new);
                return NULL;    /* return NULL if symbol is already inserted */
            }
            symbols = symbols->next;    /* insert new symbol at the tail of the list */
        }
        symbols->next = new;
    }
    return new;
}

void CheckVardecl(struct table* table,struct node *var_decl){
    struct node *current = var_decl->children; // Type
    struct node *id = current->brother; // Identifier
    struct node *type = current; // Type
    
    if(SearchSymbol(table, id) == NULL){
        insertSymbol(table, id->token,type->info->type, var_decl);
    }else{
        printf("Line %d, column %d: Symbol %s already defined\n", id->info->line, id->info->column, id->token);
        semantic_errors ++;
    }
}

struct symbol_list* SearchSymbol(struct table *table, struct node *id){

    struct symbol_list *current = table->first_symbol;

    while(current != NULL){
        if(strcmp(current->identifier, id->token) == 0){
            return current;
        }
        current = current->next;
    }
    return NULL;
}


struct table* newTable(char *name, char *type, struct node *node){
    struct table *newTable = (struct table *) malloc(sizeof(struct table));
    newTable->name = strdup(name);
    newTable->type = strdup(type);
    newTable->params = NULL;
    newTable->first_symbol = NULL;
    newTable->next = NULL;

    if(strcmp(type, "Global") == 0){
        newTable->params = strdup("");
        return newTable;
    }

    newTable->params = (char*) malloc(100 * sizeof(char));
    strcpy(newTable->params, "(");

    //node =funcDecl
    struct node *current = node->children->children->brother; // FuncParams or type (int,float32,bool,string)

    if( current->category == FuncParams && current->children== NULL){// case fna in symbols.out
        if(current ->children == NULL){
            strcat(newTable->params, ")");
            return newTable;
        }
    }

    while(current-> category != FuncParams){
        current = current->brother;
    }

    current = current->children; // ParamDecl
    
    if(current == NULL){ // case fnc in symbols.out
        strcat(newTable->params, ")");
        return newTable;
    }

    while( current != NULL){
        if(current->category == ParamDecl){// case fnb in symbols.out
            struct node *type = current->children; // Type
            //struct node *id = type->brother; // Identifier

            strcat(newTable->params, (type->info->type == integer ? "int" : (type->info->type == float32 ? "float32" : (type->info->type == boolean ? "bool" : (type->info->type == string ? "string": "none")))));
            strcat(newTable->params, ",");
        }
        current = current->brother;
    }

    newTable->params[strlen(newTable->params) - 1] = '\0'; // remove last comma
    strcat(newTable->params, ")");

    return newTable;
}

void insertTable(struct table *table){
    struct table *current = main_table;
    while(current->next != NULL){
        current = current->next;
    }
    current->next = table;
}

void checkExpression(struct table* table, struct node* expression){
    // expression == Statement
    if(expression == NULL){
        return;
    }

    struct node* aux = NULL;
    struct symbol_list* symbol = NULL;
    char* called_params = (char*) malloc(100 * sizeof(char)); //clang não se pode iniciar variaveis dentro de switch case 

    switch(expression->category){
    case Identifier:

        symbol = SearchSymbol(table, expression);
        if(symbol == NULL){
            // Identifier not found at local table
            // Search at global table
            symbol = SearchSymbol(main_table, expression);
            if(symbol == NULL){
                printf("Line %d, column %d: Cannot find symbol %s\n", expression->info->line, expression->info->column, expression->token);
                semantic_errors++;
                expression->info->annotation = "undef";
                expression->info->type = None;
                break;
            }

            // check if identifier is a function
            if(symbol->is_func){
                printf("Line %d, column %d: Cannot find symbol %s\n", expression->info->line, expression->info->column, expression->token);
                expression->info->annotation = "undef";
                expression->info->type = None;

            } else {
                expression->info->annotation = type_to_str(symbol->type);
                expression->info->type = symbol->type;
            }
            symbol->is_used = 1;
        } else {
            // Identifier found at local table
            
            // Check if identifier is declared
            if(symbol->is_declared == 0 && symbol->is_func == 0 && symbol->is_param == 0){
                // Identifier is global and not declared
                // Symbol = Global Symbol
                symbol = SearchSymbol(main_table, expression);
            }
            expression->info->annotation = type_to_str(symbol->type);
            expression->info->type = symbol->type;
            symbol->is_used = 1;
        }
        break;
    case Natural:
        expression->info->annotation = "int";
        expression->info->type = integer;
        break;
    case Decimal:
        expression->info->annotation = "float32";
        expression->info->type = float32;
        break;
    case StrLit:
        expression->info->annotation = "string";
        expression->info->type = string;
        break;
    case Or:
    case And:
    case Eq:
    case Ne:
    case Le:
    case Lt:
    case Ge:
    case Gt:
    case Not:
        checkExpression(table, expression->children);
        checkExpression(table, expression->children->brother);

        expression->info->annotation = "bool";
        expression->info->type = boolean;

        checkOperators(expression->children, expression->children->brother, expression);
        break;
    case Assign:
        checkExpression(table, expression->children);

        aux = expression->children->brother;
        while(aux != NULL){
            checkExpression(table, aux);
            aux = aux->brother;
        }
        
        char* left_anotation = expression->children->info->annotation;
        char* right_anotation = expression->children->brother->info->annotation;

        if(strcmp(left_anotation, right_anotation) != 0){
            printf("Line %d, column %d: Operator = cannot be applied to types %s, %s\n", expression->info->line, expression->info->column, left_anotation, right_anotation);
            expression->info->annotation = left_anotation;
            expression->info->type = expression->children->info->type;
            semantic_errors++;
            break;
        } else if(strcmp(left_anotation, "undef") == 0 && strcmp(right_anotation, "undef") == 0){
            printf("Line %d, column %d: Operator = cannot be applied to types undef, undef\n", expression->info->line, expression->info->column);
            expression->info->annotation = left_anotation;
            expression->info->type = expression->children->info->type;
            semantic_errors++;
            break;
        }
        expression->info->annotation = left_anotation;
        break;
    case Add:
    case Sub:
    case Mul:
    case Div:
    case Mod:
        checkExpression(table, expression->children);
        aux = expression->children->brother;
        while(aux != NULL){
            checkExpression(table, aux);
            aux = aux->brother;
        }
        
        checkOperators(expression->children, expression->children->brother, expression);
        break;
    case Plus:
    case Minus:
        checkExpression(table, expression->children);

        expression->info->annotation = expression->children->info->annotation;
        expression->info->type = expression->children->info->type;
        
        checkOperators(expression->children,NULL,expression);

        break;
    case If:
    case For:
        checkExpression(table, expression->children);
        aux = expression->children->brother; // Statement inside If or For
        while(aux != NULL){
            checkExpression(table, aux);
            aux = aux->brother;
        }

        char cat[4];
        if(expression->category == If){
            strcpy(cat, "if");
        } else {
            strcpy(cat, "for");
        }

        if(expression->children->info->type != boolean && expression->children->info->type != None){
            printf("Line %d, column %d: Incompatible type %s in %s statement\n", expression->children->info->line, expression->children->info->column, expression->children->info->annotation, cat);
            semantic_errors++;
        }
        break;
    case Call:        
        strcpy(called_params, "");
        strcat(called_params, "(");
        aux = expression->children->brother;

        //buscar os annotations que esta dentro dachamada da função (int,floar...)
        while(aux != NULL){
            checkExpression(table, aux);
            if(aux->info->annotation != NULL){
                strcat(called_params, aux->info->annotation);
                strcat(called_params, ",");

            } else if(aux->info->type == None){
                strcat(called_params, "none,");
            }

            aux = aux->brother;
        }

        if(strlen(called_params) > 1)
            called_params[strlen(called_params) - 1] = '\0'; // remove last comma

        strcat(called_params, ")");

        //ver se existe a função na tabela expression->children>token-> identifier da função
        struct table* func = findTable(expression->children->token, NULL);
        if(func == NULL){
            expression->children->info->annotation = "undef";
            expression->children->info->type = None;
            expression->info->annotation = "undef";
            expression->info->type = None;
            printf("Line %d, column %d: Cannot find symbol %s%s\n", expression->children->info->line, expression->children->info->column, expression->children->token, called_params);
            break;
        }
        
        // ver se os parametros da tabela sao iguais aos da dafunção no codigo que esta a chamar
        char* func_params = func->params; //parametros da função
        expression->children->info->annotation = func_params;
        if(strcmp(func_params, called_params) != 0){
            printf("Line %d, column %d: Cannot find symbol %s%s\n", expression->children->info->line, expression->children->info->column, expression->children->token, called_params);
            semantic_errors++;
            expression->info->annotation = "undef";
            expression->children->info->annotation = "undef";
            expression->info->type = None;
            expression->children->info->type = None;
            break;
        }
        

        //call fica com o mesmo tipo que o return da tabela ( vai a tabela e ve qual é o tipo do return para dar ao call)
        symbol = SearchSymbol(main_table, expression->children);
        type return_type = findTable(symbol->identifier, NULL)->first_symbol->type; //return da tabela (1º simbolo)
        if(return_type != None){
            expression->info->annotation = type_to_str(return_type);
            expression->info->type = return_type;
        } else {
            expression->info->type = None;
            expression->info->annotation = NULL;
        }
        break;

    case ParseArgs:
        checkExpression(table, expression->children);
        checkExpression(table, expression->children->brother);

        char* left_annotation = expression->children->info->annotation;
        char* right_annotation = expression->children->brother->info->annotation;

        if(strcmp(left_annotation, "int") != 0 || strcmp(right_annotation, "int") != 0){
            printf("Line %d, column %d: Operator strconv.Atoi cannot be applied to types %s, %s\n", expression->info->line, expression->info->column, expression->children->info->annotation, expression->children->brother->info->annotation);
            semantic_errors++;
            expression->info->annotation = "undef";
            expression->info->type = None;
            break;
        }
        expression->info->annotation = expression->children->info->annotation;
        break;
    case Print:
        // expression == Print
        checkExpression(table, expression->children);

        if(expression->children->info->annotation != NULL && strcmp(expression->children->info->annotation, "undef") == 0){
            struct node* line = expression->children;
            struct node* column = expression->children;
            while(line->info->line == 0 && column->info->column == 0){
                line = line->children;
                column = column->children;
            }
            printf("Line %d, column %d: Incompatible type undef in fmt.Println statement\n", line->info->line, column->info->column-3);
            semantic_errors++;
            break;
        }
        break;
    case Return:
        // expression == Return
        checkExpression(table, expression->children);

        // check if return type is the same as the function return type
        type type;
        int line, column;
        char* return_char = NULL;
        if(expression->children != NULL){
            line = expression->children->info->line;
            column = expression->children->info->column;
            type = expression->children->info->type;
            if(strcmp(expression->children->info->annotation,"undef")==0){
                return_char="undef";
            }else{
                return_char = type_to_str(type);
            }
        } else {
            line = expression->info->line;
            column = expression->info->column;
            type = None;
            return_char = "void";
        }

        if(type != table->first_symbol->type){
            printf("Line %d, column %d: Incompatible type %s in return statement\n", line, column, return_char);
            semantic_errors++;
            break;
        }
        break;
    case Block:
        if(expression->children == NULL){
            break;
        }

        checkExpression(table, expression->children);
        aux = expression->children->brother; // next Statement inside Block
        while(aux != NULL){
            checkExpression(table, aux);
            aux = aux->brother;
        }
        break;
    default:
        break;
    }
}

void checkOperators(struct node* left, struct node* right, struct node* operation){
    if(left->info->annotation == NULL && right->info->annotation == NULL){
        return;
    }
    
    switch(operation->category){
    case Or:
    case And:
        if(left->info->type != boolean || right->info->type != boolean){
            printf("Line %d, column %d: Operator %s cannot be applied to types %s, %s\n", operation->info->line, operation->info->column, Oper_to_Str(operation->category), left->info->annotation, right->info->annotation);
            semantic_errors++;
        }
        break;

    case Eq:
    case Ne:
        if(left->info->type != right->info->type || left->info->type == None || right->info->type == None){
            printf("Line %d, column %d: Operator %s cannot be applied to types %s, %s\n", operation->info->line, operation->info->column, Oper_to_Str(operation->category), left->info->annotation, right->info->annotation);
            semantic_errors++;
        }
        break;

    case Le:
    case Lt:
    case Ge:
    case Gt:
        if(left->info->type != right->info->type || left->info->type == string || right->info->type == string || left->info->type == boolean || right->info->type == boolean ){
            printf("Line %d, column %d: Operator %s cannot be applied to types %s, %s\n", operation->info->line, operation->info->column, Oper_to_Str(operation->category), left->info->annotation, right->info->annotation);
            semantic_errors++;
        }
        break;

    case Not:
        if(left->info->type != boolean){
            printf("Line %d, column %d: Operator %s cannot be applied to type %s\n", operation->info->line, operation->info->column, Oper_to_Str(operation->category), left->info->annotation);
            semantic_errors++;
        }
        break;
    case Add:
    case Sub:
    case Mul:
    case Div:
    case Mod:
        if(left->info->type != right->info->type || left->info->type == string || right->info->type == string ||
            left->info->type == boolean || right->info->type == boolean || left->info->type == None || right->info->type == None
        ){
            printf("Line %d, column %d: Operator %s cannot be applied to types %s, %s\n", operation->info->line, operation->info->column, Oper_to_Str(operation->category), left->info->annotation, right->info->annotation);
            operation->info->annotation = "undef";
            semantic_errors++;
            break;
        }
        operation->info->annotation = left->info->annotation;
        operation->info->type = left->info->type;
        break;

    case Plus:
    case Minus:

        if(left->info->type == string || left->info->type == None || left->info->type == boolean){
            printf("Line %d, column %d: Operator %s cannot be applied to type %s\n", operation->info->line, operation->info->column,Oper_to_Str(operation->category),type_to_str(left->info->type));
            operation->info->annotation = "undef";
            semantic_errors++;
            break;
        }

        operation->info->annotation = left->info->annotation;
        operation->info->type = left->info->type;
        break;

    default:
        break;
    }
}

struct table* findTable(char* name, char* params){
    struct table* aux = main_table;
    while(aux != NULL){
        if(strcmp(aux->name, name) == 0){
            if(params == NULL)
                return aux;

            if(strcmp(aux->params, params) == 0)
                return aux;
        }
        aux = aux->next;
    }
    return NULL;
}

void anotate(struct node* node){
    
    if(node == NULL || node->category == VarDecl){
        return;
    }

    struct node* body = node->children->brother; // aux = FuncBody
    if(body->children == NULL){
        return;
    }

    struct table* local_table = findTable(node->children->children->token, getParams(node)); // get local table
    if(local_table == NULL){
        return;
    }

    struct node* statement = body->children; // Can be VarDecl
                                          // VarDecl is skipped

    while(statement != NULL){
        if(statement->category != VarDecl){
            checkExpression(local_table, statement);
            
        } else {
            // VarDecl
            struct node* id = statement->children->brother;
            struct symbol_list* symbol = SearchSymbol(local_table, id);

            if(symbol != NULL) {
                symbol->is_declared = 1;
            }
        }
        statement = statement->brother; 
    }
}

char* getParams(struct node* function){
    // function == FuncDecl
    struct node* aux = function->children->children; // aux = FuncParams
    while(aux->category != FuncParams){
        aux = aux->brother;
    }

    char* params = (char*) malloc(100 * sizeof(char));
    strcpy(params, "(");
    if(aux->children == NULL){
        strcat(params, ")");
        return params;
    }

    struct node* param = aux->children; // 1st ParamDecl
    while(param != NULL){
        struct node* token = param->children;;
        strcat(params, type_to_str(cat_to_type(token->category)));
        strcat(params, ",");
        param = param->brother;
    }

    params[strlen(params) - 1] = '\0'; // remove last comma

    strcat(params, ")");
    return params;
}

char* Oper_to_Str(enum category cat){
    switch(cat){
    case Or:    return "||";
    case And:   return "&&";
    case Eq:    return "==";
    case Ne:    return "!=";
    case Le:    return "<=";
    case Lt:    return "<";
    case Ge:    return ">=";
    case Gt:    return ">";
    case Add:   
    case Plus:
    return "+";
    case Sub:   
    case Minus:
    return "-";
    case Mul:   return "*";
    case Div:   return "/";
    case Not:   return "!";
    default:    return NULL;
    }
}

void printGlobalSymbolTable(){

    struct table *current = main_table;
    printf("===== Global Symbol Table =====\n");

    struct symbol_list *current_symbol = current->first_symbol;

    while(current_symbol != NULL){
        printf("%s\t", current_symbol->identifier);// Identifiers

        if(current_symbol->node->category == FuncDecl){ //paramdecl ,var ,funcdecl

            printf("(");

            if( current_symbol->node->children->children->brother->category == FuncParams && current_symbol->node->children->children->brother->children == NULL){  
                printf(")");
            }else{

                struct node *current = NULL; // ParamDecl

                if (current_symbol->node->children->children->brother->brother == NULL){
                    current = current_symbol->node->children->children->brother->children; // ParamDecl
                }else{
                    current = current_symbol->node->children->children->brother->brother->children; // ParamDecl
                }
                
                while(current != NULL){
                    if(current->category == ParamDecl){

                        struct node *type = current->children; // Type
                        if(current->brother==NULL){
                            printf("%s", (type->info->type == integer ? "int" : (type->info->type == float32 ? "float32" : (type->info->type == boolean ? "bool" : (type->info->type == string ? "string": "none")))));
                        }else{
                            printf("%s,", (type->info->type == integer ? "int" : (type->info->type == float32 ? "float32" : (type->info->type == boolean ? "bool" : (type->info->type == string ? "string": "none")))));
                        }
                    }

                    current = current->brother;
                }
                printf(")"); // remove last comma
            }

            printf("\t");
            if(current_symbol->node->children->children->brother->category == FuncParams ){
                printf("none");
            }else{
                struct node *current = current_symbol->node->children->children->brother;//type
                printf("%s",(cat_to_str(current->category)));
            }

            printf("\n");
        }else{
            printf("\t%s\n", (current_symbol->type == integer ? "int" : (current_symbol->type == float32 ? "float32" : (current_symbol->type == boolean ? "bool" : (current_symbol->type == string ? "string": "none")))));
        }

        current_symbol = current_symbol->next;
    }

     printf("\n");


    // Local Tables
    current = current->next;
    while(current != NULL){

        printf("===== %s", current->type);
        if(strcmp(current->name, "") != 0){
            printf(" %s", current->name);    
        } 

        if(current->params != NULL){
            printf("%s", current->params);
        } 

        printf(" Symbol Table =====\n");
    
        struct symbol_list* symbols = current->first_symbol;
        while(symbols != NULL){
            printf("%s\t\t%s", symbols->identifier, (symbols->type == integer ? "int" : (symbols->type == float32 ?  "float32" : (symbols->type == boolean  ? "bool" : (symbols->type == string ) ? "string" : "none")))
);
            if(symbols->is_param) printf("\tparam");
            printf("\n");
            symbols = symbols->next;
        }
        printf("\n");
        current = current->next;
    }
   
}
