#ifndef _DIFF_H_
#define _DIFF_H_

node_t* diff      (const node_t* node, int var_index);
node_t* copy_node (const node_t* node);
node_t* make_number    (double x);
node_t* make_variable  (int var_index);
node_t* make_op        (op_t op, node_t* left, node_t* right);
node_t* make_unary     (op_t op, node_t* arg);
node_t* make_diff_node (const node_t* node, int var_index);
node_t* apply_rule    (const node_t* node, int var_index);
node_t* diff_step     (const node_t* node, int var_index, int* step_done, const node_t** target_out);
node_t* resolve_derivatives (node_t* node, int var_index);
node_t* apply_diff_rule     (const node_t* node, int var_index);

#endif
