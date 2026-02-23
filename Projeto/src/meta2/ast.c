#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "ast.h"

// create a node of a given category with a given lexical symbol
struct node *newnode(enum category category, char *token) {
    struct node *new = malloc(sizeof(struct node));
    if (!new) {
        fprintf(stderr, "Memory allocation failed for new node.\n");
        return NULL;
    }

    new->category = category;
    new->token = token ? strdup(token) : NULL;
    new->children =NULL;
    new-> brother = NULL;
    return new;
}

// append a node to the list of children of the parent node
void addchild(struct node *parent, struct node *child) {
    if (parent== NULL || child == NULL) return;


    if (parent->children== NULL ) {
        parent->children = child;
    } else {
        struct node *current = parent->children;
        while (current->brother != NULL) {
            current = current->brother;
        }
        current->brother = child;
    }
}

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


void check_brothers(struct node *node, enum category type){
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

int count_brothers(struct node *node)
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

char *category_name[] = names;
void printAST(struct node *node, int depth) {

    if(node == NULL){
        return;
    }

    for (int i = 0; i < depth; i++){
        printf("..");
    }

    if(node ->token== NULL)
        printf("%s\n", category_name[node->category]);
    else
        printf("%s(%s)\n", category_name[node->category], node->token);
    

    printAST(node->children, depth + 1);
    printAST(node->brother, depth);

}

