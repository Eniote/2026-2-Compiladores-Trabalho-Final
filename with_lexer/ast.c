#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "sintatico.tab.h"

static ASTNode *allocNode(NodeKind nodekind) {
    ASTNode *t = (ASTNode *)malloc(sizeof(ASTNode));
    if (!t) {
        fprintf(stderr, "Erro de alocacao de memoria para AST\n");
        exit(1);
    }
    for (int i = 0; i < MAX_CHILDREN; i++) t->child[i] = NULL;
    t->sibling = NULL;
    t->nodekind = nodekind;
    t->name = NULL;
    t->val = 0;
    t->op = 0;
    t->type = VOID_TYPE;
    return t;
}

ASTNode *newDeclNode(DeclKind kind) {
    ASTNode *t = allocNode(DECL_K);
    t->kind.decl = kind;
    return t;
}

ASTNode *newStmtNode(StmtKind kind) {
    ASTNode *t = allocNode(STMT_K);
    t->kind.stmt = kind;
    return t;
}

ASTNode *newExpNode(ExpKind kind) {
    ASTNode *t = allocNode(EXP_K);
    t->kind.exp = kind;
    return t;
}

ASTNode *appendSibling(ASTNode *head, ASTNode *newNode) {
    if (head == NULL) return newNode;
    ASTNode *t = head;
    while (t->sibling != NULL) t = t->sibling;
    t->sibling = newNode;
    return head;
}

static const char *typeStr(ExpType t) {
    return (t == INT_TYPE) ? "int" : "void";
}

static void printOp(int op) {
    switch (op) {
        case T_LTE: printf("<="); break;
        case T_GTE: printf(">="); break;
        case T_EQ:  printf("=="); break;
        case T_NEQ: printf("!="); break;
        default:    printf("%c", op); break;
    }
}

void printAST(ASTNode *tree, int indent) {
    while (tree != NULL) {
        for (int i = 0; i < indent; i++) printf(" ");

        if (tree->nodekind == DECL_K) {
            switch (tree->kind.decl) {
                case VAR_DECL_K:
                    printf("VarDecl: %s (%s)\n", tree->name, typeStr(tree->type));
                    break;
                case ARRAY_DECL_K:
                    printf("ArrayDecl: %s[%d] (%s)\n", tree->name, tree->val, typeStr(tree->type));
                    break;
                case FUN_DECL_K:
                    printf("FunDecl: %s (%s)\n", tree->name, typeStr(tree->type));
                    break;
                case PARAM_K:
                    printf("Param: %s (%s)\n", tree->name, typeStr(tree->type));
                    break;
                case ARRAY_PARAM_K:
                    printf("ArrayParam: %s[] (%s)\n", tree->name, typeStr(tree->type));
                    break;
            }
        } else if (tree->nodekind == STMT_K) {
            switch (tree->kind.stmt) {
                case COMPOUND_K: printf("CompoundStmt\n"); break;
                case IF_K:       printf("If\n"); break;
                case WHILE_K:    printf("While\n"); break;
                case RETURN_K:   printf("Return\n"); break;
            }
        } else if (tree->nodekind == EXP_K) {
            switch (tree->kind.exp) {
                case OP_K:
                    printf("Op: ");
                    printOp(tree->op);
                    printf("\n");
                    break;
                case CONST_K:
                    printf("Const: %d\n", tree->val);
                    break;
                case ID_K:
                    printf("Id: %s\n", tree->name);
                    break;
                case ARRAY_ACCESS_K:
                    printf("ArrayAccess: %s\n", tree->name);
                    break;
                case ASSIGN_K:
                    printf("Assign (=)\n");
                    break;
                case CALL_K:
                    printf("Call: %s\n", tree->name);
                    break;
            }
        }

        for (int i = 0; i < MAX_CHILDREN; i++) {
            printAST(tree->child[i], indent + 2);
        }
        tree = tree->sibling;
    }
}