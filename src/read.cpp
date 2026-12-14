#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"

/*
Grammar    ::= Expression '$'? EOF ;
Expression ::= Term ( ( '+' | '-' ) Term )* ;
Term       ::= Unary ( ( '*' | '/' ) Unary )* ;
Unary      ::= '-' Unary | '+' Unary | Power ;
Power      ::= Atom ( '^' Unary )? ;
Atom       ::= Primary ( '!' )* ;
Primary    ::= '(' Expression ')' | Number | Func '(' Expression ')' | 'log' '(' Expression ',' Expression ')' | Variable ;
Func       ::= 'sin' | 'cos' | 'tg' | 'ctg' | 'ln' | 'lg' | 'arcsin' | 'arccos' | 'arctg' | 'arcctg' | 'sh' | 'ch' | 'th' | 'cth' ;
Variable   ::= ( Letter | '_' ) ( Letter | Digit | '_' )* ;
Number     ::= Digit+ ( '.' Digit+ )? ;
Letter     ::= ('A'-'Z''a'-'z') ;
Digit      ::= ('0'-'9')+ ;
*/

node_t* read_data_from_file (FILE* in, tree_t* tree) {
    assert (in != NULL);
    assert (tree != NULL);

    fseek (in, 0, SEEK_END);
    size_t file_size = ftell (in);
    fseek (in, 0, SEEK_SET);

    char* file_info = (char*)calloc (file_size + 1, sizeof (char));
    if (file_info == NULL) return NULL;

    size_t read_bytes = fread (file_info, 1, file_size, in);
    file_info[read_bytes] = '\0';

    parser_t ps = { .s = file_info, .p = 0, .tree = tree };
    tree->var_count = 0;

    node_t* root = try_get_grammar (&ps);

    free (file_info);

    return root;
}

int skip_spaces (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    while (ps->s[ps->p] && isspace ((unsigned char)ps->s[ps->p])) ps->p++;
    return 0;
}

int peek (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    skip_spaces (ps);
    return (unsigned char)ps->s[ps->p];
}

int get (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    skip_spaces (ps);
    return (unsigned char)ps->s[ps->p++];
}

void syntax_error (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    printf ("Syntax Error, stupid programmer you get str[%d] = <%c>, it's unnormal\n",
            ps->p, ps->s[ps->p]);
    abort ();
}

node_t* try_get_grammar (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    node_t* root = try_get_expression (ps);
    skip_spaces (ps);
    if (ps->s[ps->p] != '\0' && ps->s[ps->p] != '$') syntax_error (ps);
    return root;
}

node_t* try_get_expression (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    node_t* val = try_get_term (ps);
    while (peek (ps) == '+' || peek (ps) == '-') {
        int op = get (ps);
        node_t* val2 = try_get_term (ps);
        val = make_op (op == '+' ? OP_ADD : OP_SUB, val, val2);
    }
    return val;
}

node_t* try_get_term (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    node_t* val = try_get_unary (ps);
    while (peek (ps) == '*' || peek (ps) == '/') {
        int op = get (ps);
        node_t* val2 = try_get_unary (ps);
        val = make_op (op == '*' ? OP_MUL : OP_DIV, val, val2);
    }
    return val;
}

int try_get_func_name (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    int save = ps->p;
    skip_spaces (ps);
    for (int i = 0; i < N_FUNCS; i++) {
        size_t len = strlen (funcs[i].name);
        if (strncmp (ps->s + ps->p, funcs[i].name, len) == 0) {
            char nxt = ps->s[ps->p + len];
            if (!isalnum ((unsigned char)nxt) && nxt != '_') {
                ps->p += (int)len;
                return funcs[i].op;
            }
        }
    }
    ps->p = save;
    return -1;
}

int try_get_var_index (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);
    assert (ps->tree != NULL);

    skip_spaces (ps);
    if (!isalpha ((unsigned char)ps->s[ps->p]) && ps->s[ps->p] != '_') return -1;

    int start = ps->p;
    while (isalnum ((unsigned char)ps->s[ps->p]) || ps->s[ps->p] == '_') ps->p++;
    int len = ps->p - start;
    if (len <= 0 || len > 15) syntax_error (ps);

    char name[16];
    memcpy (name, ps->s + start, len);
    name[len] = '\0';

    for (size_t i = 0; i < ps->tree->var_count; i++) {
        if (strcmp (ps->tree->variables[i].name, name) == 0)
            return (int)i;
    }
    if (ps->tree->var_count >= 64) syntax_error (ps);

    strncpy (ps->tree->variables[ps->tree->var_count].name, name, 15);
    ps->tree->variables[ps->tree->var_count].name[15] = '\0';
    ps->tree->variables[ps->tree->var_count].value = 0;
    return (int)(ps->tree->var_count++);
}

node_t* try_get_unary (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    int c = peek (ps);
    if (c == '-') {
        get (ps);
        return make_op (OP_SUB, N (0), try_get_unary (ps));
    }
    if (c == '+') {
        get (ps);
        return try_get_unary (ps);
    }
    return try_get_power (ps);
}

node_t* try_get_power (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    node_t* left = try_get_atom (ps);
    if (peek (ps) == '^') {
        get (ps);
        node_t* right = try_get_unary (ps);
        return make_op (OP_POW, left, right);
    }
    return left;
}

node_t* try_get_atom (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    int c = peek (ps);
    node_t* result = NULL;

    if (c == '(') {
        get (ps);
        result = try_get_expression (ps);
        if (get (ps) != ')') syntax_error (ps);
    }
    else if (isdigit (c)) {
        result = try_get_number (ps);
    }
    else if (isalpha (c) || c == '_') {
        int op = try_get_func_name (ps);
        if (op >= 0) {
            result = try_get_function (ps, op);
        }
        else {
            result = try_get_variable (ps);
        }
    }
    else {
        syntax_error (ps);
    }

    while (peek (ps) == '!') {
        get (ps);
        result = make_unary (OP_FACT, result);
    }

    return result;
}

node_t* try_get_function (parser_t* ps, int op) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    if (op == OP_LOG) {
        if (get (ps) != '(') syntax_error (ps);
        node_t* base = try_get_expression (ps);
        if (get (ps) != ',') syntax_error (ps);
        node_t* arg = try_get_expression (ps);
        if (get (ps) != ')') syntax_error (ps);
        return make_op (OP_LOG, base, arg);
    }
    if (get (ps) != '(') syntax_error (ps);
    node_t* arg = try_get_expression (ps);
    if (get (ps) != ')') syntax_error (ps);
    return make_unary ((op_t)op, arg);
}

node_t* try_get_number (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    char* end = NULL;
    double val = strtod (ps->s + ps->p, &end);
    if (end == ps->s + ps->p) syntax_error (ps);
    ps->p = (int)(end - ps->s);
    return N (val);
}

node_t* try_get_variable (parser_t* ps) {
    assert (ps != NULL);
    assert (ps->s != NULL);

    int idx = try_get_var_index (ps);
    if (idx < 0) syntax_error (ps);
    return make_variable (idx);
}

