#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "ast.h"

// create a node of a given category with a given lexical symbol
struct node *newnode(enum category category, char *token) {
    struct node *new = malloc(sizeof(struct node));
    struct info_token *info = malloc(sizeof(struct info_token));
    
    if (!new) {
        fprintf(stderr, "Memory allocation failed for new node.\n");
        return NULL;
    }

    if(!info){
        fprintf(stderr, "Memory allocation failed for new info.\n");
        return NULL;
    }

    new->category = category;
    new->token = token ? strdup(token) : NULL;
    new->children =NULL;
    new-> brother = NULL;

    info->line = info != NULL ? info->line : 0;
    info->column = info != NULL ? info->column : 0;

    info->type = cat_to_type(category);  
    info->annotation = NULL;

    new->info = info;

    return new;
}

// append a node to the list of children of the parent node
void addchild(struct node *parent, struct node *child) {
    if (parent== NULL || child == NULL) return;


    if (parent->children == NULL ) {
        parent->children = child;
    } else {
        struct node *current = parent->children;
        while (current->brother != NULL) {
            current = current->brother;
        }
        current->brother = child;
    }
}

// append a node to the list of brothers of the node
void addbrother(struct node *node, struct node *newBrother){
    if (node== NULL || newBrother== NULL) return;
    
    struct node *current = node;

    if (node->brother == NULL ) {
        node->brother = newBrother;

    } else {
        while (current->brother != NULL) {
            current = current->brother;
        }
        current->brother = newBrother;
    }
}

void checkBrothers(struct node *node, enum category type){
    if(node == NULL) return;

    struct node* aux = NULL;
    struct node* current = node;
    while(current != NULL){
        aux = newnode(type, NULL);
        aux->brother = current->children;
        current->children = aux;
        
        current = current->brother;
    }
}

int countBrothers(struct node *node)
{
    if(node == NULL){ return 0;}
    int n = 0;
   
    while (node != NULL)
    {   
        n++;
        node = node->brother;
    }
    return n;
}

char *category_name1[] = names;
void printAST(struct node *node, int depth) {

    if(node == NULL){
        return;
    }

    for (int i = 0; i < depth; i++){
        printf("..");
    }

    if(node -> token == NULL)
        printf("%s", category_name1[node->category]);
    else
        printf("%s(%s)", category_name1[node->category], node->token);

    if(node->info->annotation != NULL){
        printf(" - %s", node->info->annotation);
    }

    printf("\n");
    
    printAST(node->children, depth + 1);
    printAST(node->brother, depth);

}



char* type_to_str(enum type t){
    switch(t){
        case integer:       return "int";
        case float32:       return "float32";
        case boolean:       return "bool";
        case string:        return "string";
        case None:          return "none";
        default:            return NULL;
    }
}

type cat_to_type(enum category cat){
    switch(cat){
        case Int:           return integer;
        case Float32:       return float32;
        case Bool:          return boolean;
        case String:        return string;
        case None:          return None;
        default:            return None;
    }
}

const char* cat_to_str(enum category t){
    switch(t){
        case Int:           return "int";
        case Float32:       return "float32";
        case Bool:          return "bool";
        case String:        return "string";
        case None:          return "none";
        default:            return NULL;
    }
}


