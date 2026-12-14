#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/optimize.h"
#include "../include/math_dump.h"
#include "../include/math_prikoli.h"
#include "../include/diff.h"

node_t* diff (const node_t* node, int var_index) {
    assert (node != NULL);

    switch (node->type) {
        case NODE_VALUE:
            return N(0);
        case NODE_VARIABLE:
            return N (node->value.var_index == var_index ? 1 : 0);
        case NODE_OPERATION: {
            node_t* res = apply_rule (node, var_index);
            return resolve_derivatives (res, var_index);
        }
        default: return N (0);
    }
}

node_t* make_number (double x) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) return NULL;

    n->type = NODE_VALUE;
    n->value.number = x;

    return n;
}

node_t* make_variable (int var_index) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) return NULL;

    n->type = NODE_VARIABLE;
    n->value.var_index = var_index;

    return n;
}

node_t* make_op (op_t op, node_t* left, node_t* right) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) {
        tree_free (left);
        tree_free (right);

        return NULL;
    }

    n->type = NODE_OPERATION;
    n->value.op = op;
    n->left = left;
    n->right = right;
    if (left)  left->parent  = n;
    if (right) right->parent = n;

    return n;
}

node_t* make_unary (op_t op, node_t* arg) {
    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) {
        tree_free (arg);
        return NULL;
    }

    n->type = NODE_OPERATION;
    n->value.op = op;
    n->left = arg;
    n->right = NULL;

    if (arg) arg->parent = n;

    return n;
}

node_t* make_diff_node (const node_t* node, int var_index) {
    if (node == NULL) return NULL;

    if (node->type == NODE_VALUE) return N (0);
    if (node->type == NODE_VARIABLE) return N (node->value.var_index == var_index ? 1 : 0);

    node_t* d = copy_node (node);
    d->is_derivative = 1;
    return d;
}

node_t* copy_node (const node_t* node) {
    if (node == NULL) return NULL;

    node_t* n = (node_t*)calloc (1, sizeof (node_t));
    if (n == NULL) return NULL;

    n->type   = node->type;
    n->value  = node->value;
    n->is_derivative = node->is_derivative;
    n->parent = NULL;

    n->left = copy_node (node->left);
    n->right = copy_node (node->right);
    if (n->left)  n->left->parent  = n;
    if (n->right) n->right->parent = n;

    return n;
}

node_t* apply_rule (const node_t* node, int var_index) {
    switch (node->value.op) {
        case OP_ADD: return ADD (make_diff_node (NL, var_index), make_diff_node (NR, var_index));
        case OP_SUB: return SUB (make_diff_node (NL, var_index), make_diff_node (NR, var_index));
        case OP_MUL: return ADD (MUL (make_diff_node (NL, var_index), CR (node)),
                                 MUL (CL (node), make_diff_node (NR, var_index)));
        case OP_DIV: return DIV (SUB (MUL (make_diff_node (NL, var_index), CR (node)),
                                 MUL (CL (node), make_diff_node (NR, var_index))),
                                 MUL (CR (node), CR (node)));
        case OP_POW: return MUL (POW (CL (node), CR (node)),
                                 ADD (MUL (make_diff_node (NR, var_index), LN (CL (node))),
                                      MUL (CR (node), DIV (make_diff_node (NL, var_index), CL (node)))));
        case OP_SIN:  return MUL (COS (CL (node)), make_diff_node (NL, var_index));
        case OP_COS:  return MUL (MUL (N (-1), SIN (CL (node))),
                                  make_diff_node (NL, var_index));
        case OP_TAN:  return DIV (make_diff_node (NL, var_index),
                                  POW (COS (CL (node)), N (2)));
        case OP_CTAN: return DIV (MUL (N (-1), make_diff_node (NL, var_index)),
                                  POW (SIN (CL (node)), N (2)));
        case OP_LN:   return DIV (make_diff_node (NL, var_index), CL (node));
        case OP_LG:   return DIV (make_diff_node (NL, var_index),
                                  MUL (CL (node), N (log (10))));
        case OP_LOG:  return diff (DIV (CR (node), CL (node)), var_index);
        case OP_ARCSIN: return DIV (make_diff_node (NL, var_index),
                                    POW (SUB (N (1), POW (CL (node), N(2))), N(0.5)));
        case OP_ARCCOS: return MUL (N (-1),
                                    DIV (make_diff_node (NL, var_index),
                                         POW (SUB (N (1),
                                              POW (CL (node), N(2))), N(0.5))));
        case OP_ARCTG:  return DIV (make_diff_node (NL, var_index),
                                    ADD (N (1),
                                            POW (CL (node), N (2))));
        case OP_ARCCTG: return MUL (N (-1),
                                    DIV (make_diff_node (NL, var_index),
                                            ADD (N (1),
                                                POW (CL (node), N (2)))));
        case OP_SH:  return MUL (make_diff_node (NL, var_index), CH (CL (node)));
        case OP_CH:  return MUL (make_diff_node (NL, var_index), SH (CL (node)));
        case OP_TH:  return DIV (make_diff_node (NL, var_index), POW (CH (CL (node)), N (2)));
        case OP_CTH: return MUL (N (-1), DIV (make_diff_node (NL, var_index), POW (SH (CL (node)), N (2))));

        default: return N (0);
    }
}

node_t* diff_step (const node_t* node, int var_index, int* step_done, const node_t** target_out) {
    *step_done =  0;
    if (target_out) *target_out = NULL;
    if (node == NULL) return NULL;

    if (node->is_derivative) {
        *step_done = 1;

        if (target_out) *target_out = node;

        if (node->type == NODE_VALUE) return N (0);
        if (node->type == NODE_VARIABLE) return N (node->value.var_index == var_index ? 1 : 0);

        node_t* raw = copy_node (node);
        raw->is_derivative = 0;
        node_t* res = apply_rule (raw, var_index);

        tree_free (raw);
        return res;
    }

    int ld = 0;
    int rd = 0;
    const node_t* lt = NULL;
    const node_t* rt = NULL;

    node_t* l = NL ? diff_step (NL, var_index, &ld, &lt) : NULL;
    node_t* r = NR ? diff_step (NR, var_index, &rd, &rt) : NULL;

    if (ld || rd) {
        *step_done = 1;

        if (target_out) *target_out = ld ? lt : rt;
        node_t* res = copy_node (node);
        res->is_derivative = 0;

        if (l) {
            tree_free (res->left);
            res->left = l;
            l->parent = res;
        }

        if (r) {
            tree_free (res->right);
            res->right = r;
            r->parent = res;
        }

        return res;
    }

    return NULL;
}

node_t* resolve_derivatives (node_t* node, int var_index) {
    if (node == NULL) return NULL;

    if (node->is_derivative) {
        node->is_derivative = 0;
        node_t* d = diff (node, var_index);
        tree_free (node);
        return d;
    }

    node->left  = resolve_derivatives (node->left, var_index);
    node->right = resolve_derivatives (node->right, var_index);
    if (node->left)  node->left->parent  = node;
    if (node->right) node->right->parent = node;

    return node;
}

node_t* apply_diff_rule (const node_t* node, int var_index) {
    if (node == NULL) return NULL;

    if (node->type == NODE_VALUE) return N (0);
    if (node->type == NODE_VARIABLE) return N (node->value.var_index == var_index ? 1 : 0);
    if (node->type == NODE_OPERATION) return apply_rule (node, var_index);

    return N (0);
}
