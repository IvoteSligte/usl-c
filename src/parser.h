
typedef union Expr Expr;

typedef struct {
    int op;
    Expr* left;
    Expr* right;
} BinaryExpr;

typedef union Expr {
    BinaryExpr binaryExpr;
} Expr;
