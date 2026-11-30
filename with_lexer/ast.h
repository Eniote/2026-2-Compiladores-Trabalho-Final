#ifndef AST_H
#define AST_H

typedef enum { DECL_K, STMT_K, EXP_K } NodeKind;
typedef enum { VAR_DECL_K, ARRAY_DECL_K, FUN_DECL_K, PARAM_K, ARRAY_PARAM_K } DeclKind;
typedef enum { COMPOUND_K, IF_K, WHILE_K, RETURN_K } StmtKind;
typedef enum { OP_K, CONST_K, ID_K, ARRAY_ACCESS_K, ASSIGN_K, CALL_K } ExpKind;
typedef enum { VOID_TYPE, INT_TYPE } ExpType;

#define MAX_CHILDREN 3

typedef struct ASTNode {
    struct ASTNode *child[MAX_CHILDREN];
    struct ASTNode *sibling;
    NodeKind nodekind;
    union {
        DeclKind decl;
        StmtKind stmt;
        ExpKind exp;
    } kind;
    char *name;      /* Nome de variáveis, funções e parâmetros */
    int val;         /* Valor numérico ou tamanho de vetor */
    int op;          /* Código do operador (+, -, *, /, T_EQ, etc.) */
    ExpType type;    /* Tipo declarado (int/void) e anotado na análise semântica */
} ASTNode;

ASTNode *newDeclNode(DeclKind kind);
ASTNode *newStmtNode(StmtKind kind);
ASTNode *newExpNode(ExpKind kind);
ASTNode *appendSibling(ASTNode *head, ASTNode *newNode);
void printAST(ASTNode *tree, int indent);

#endif