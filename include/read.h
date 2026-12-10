#ifndef _READ_H_
#define _READ_H_

struct parser_t {
    const char* s;
    int p;
    tree_t* tree;
};

struct func_entry {
    const char* name;
    op_t op;
};

const func_entry funcs[] = {
    {"sin",   OP_SIN},
    {"cos",   OP_COS},
    {"tg",    OP_TAN},
    {"ctg",   OP_CTAN},
    {"ln",    OP_LN},
    {"lg",    OP_LG},
    {"arcsin",OP_ARCSIN},
    {"arccos",OP_ARCCOS},
    {"arctg", OP_ARCTG},
    {"arcctg",OP_ARCCTG},
    {"sh",    OP_SH},
    {"ch",    OP_CH},
    {"th",    OP_TH},
    {"cth",   OP_CTH},
};

const int N_FUNCS = sizeof (funcs) / sizeof (funcs[0]);

node_t* read_data_from_file   (FILE* in, tree_t* tree);
node_t* try_get_grammar    (parser_t* ps);
node_t* try_get_expression (parser_t* ps);
node_t* try_get_term       (parser_t* ps);
node_t* try_get_unary      (parser_t* ps);
node_t* try_get_power      (parser_t* ps);
node_t* try_get_atom       (parser_t* ps);
node_t* try_get_number     (parser_t* ps);
node_t* try_get_variable   (parser_t* ps);
node_t* try_get_function   (parser_t* ps, int op);
void syntax_error (parser_t* ps);
int skip_spaces   (parser_t* ps);
int peek (parser_t* ps);
int get  (parser_t* ps);
int try_get_func_name (parser_t* ps);
int try_get_var_index (parser_t* ps);

#endif
