#ifndef _MATH_DUMP_H_
#define _MATH_DUMP_H_

#include "math_prikoli.h"

int op_precedence  (op_t op);
void tex_node      (const node_t* node, FILE* out, const tree_t* tree,
                    int parent_prec, int is_right, const node_t* mark, int hide_prime);
void tex_node_body (const node_t* node, FILE* out, const tree_t* tree,
                    int parent_prec, int is_right, const node_t* mark, int hde_prime);
void tex_node_body_inner (const node_t* node, FILE* out, const tree_t* tree,
                    int parent_prec, int is_right, const node_t* mark, int hide_prime);
const char* unary_tex_name (op_t op);
void dump_tex (const tree_t* tree, const char* filename);
int op_arity  (op_t op);
const char* random_phrases (const char** arr, size_t n);
void dump_tex_stage  (const node_t* target, const node_t* target_diff,
                      FILE* out, const tree_t* tree, int stage, const char* phrase, int skip);
void dump_title_page (FILE* out, const node_t* root, const tree_t* tree);
void dump_theory     (FILE* out);
void dump_exercises  (FILE* out);
void dump_full_report (const node_t* f, const tree_t* tree, int var_index,
                       int terms, const char* filename);
void dump_or_skip_stage (int* skip_next, int* stage, node_t* cur, FILE* out, const tree_t* tree, int* n);

#endif
