#include "../include/structs_dsl.h"
#include "../include/bin_tree.h"
#include "../include/read.h"
#include "../include/diff.h"
#include "../include/optimize.h"
#include "../include/macloren.h"
#include "../include/math_dump.h"
#include "../include/math_prikoli.h"
#include <stdlib.h>
#include <time.h>

void dump_tex (const tree_t* tree, const char* filename) {
    assert (tree != NULL);
    assert (filename != NULL);

    FILE* out = fopen (filename, "w");
    if (out == NULL) return;

    fprintf (out, "\\documentclass{article}\n");
    fprintf (out, "\\usepackage{amsmath}\n");
    fprintf (out, "\\begin{document}\n");
    fprintf (out, "\\[\n");

    tex_node (tree->root, out, tree, 0, 0, NULL, 0);

    fprintf (out, "\n\\]\n");
    fprintf (out, "\\end{document}\n");
    fclose (out);

    #ifdef _WIN32
        char cmd[512];
        snprintf (cmd, sizeof (cmd),
                "pdflatex -interaction=nonstopmode -output-directory=data %s > NUL 2>&1",
                filename);
        system (cmd);
    #endif
}

int op_precedence (op_t op) {
    switch (op) {
        case OP_ADD: case OP_SUB: return 1;

        case OP_MUL: case OP_DIV: return 2;

        case OP_POW: return 3;

        case OP_SIN: case OP_COS: case OP_TAN:
        case OP_CTAN: case OP_LG: case OP_LOG:
        case OP_LN: case OP_ARCSIN: case OP_ARCCOS:
        case OP_ARCTG: case OP_ARCCTG: case OP_SH:
        case OP_CH: case OP_TH: case OP_CTH: return 4;

        case OP_FACT: return 5;

        default: return 0;
    }
}

void tex_node (const node_t* node, FILE* out, const tree_t* tree,
               int parent_prec, int is_right, const node_t* mark, int hide_prime) {
    assert (out != NULL);
    assert (tree != NULL);

    if (node == NULL) return;

    if (node == mark) {
        fprintf (out, "\\left(");
        tex_node_body (node, out, tree, 0, 0, NULL, 1);
        fprintf (out, "\\right)'");
        return;
    }

    tex_node_body (node, out, tree, parent_prec, is_right, mark, hide_prime);
}

void tex_node_body (const node_t* node, FILE* out, const tree_t* tree,
                    int parent_prec, int is_right, const node_t* mark, int hide_prime) {
    assert (out != NULL);
    assert (tree != NULL);

    if (node == NULL) return;

    if (node->is_derivative && !hide_prime) {
        fprintf (out, "\\left(");
        tex_node_body_inner (node, out, tree, 0, 0, mark, 1);
        fprintf (out, "\\right)'");
        return;
    }

    tex_node_body_inner (node, out, tree, 0, 0, mark, hide_prime);
}

void tex_node_body_inner (const node_t* node, FILE* out, const tree_t* tree,
                          int parent_prec, int is_right, const node_t* mark, int hide_prime) {
    assert (out != NULL);
    assert (tree != NULL);

    if (node == NULL) return;

    if (node->type == NODE_VALUE) {
        fprintf (out, "%lg", node->value.number);
        return;
    }

    if (node->type == NODE_VARIABLE) {
        fprintf (out, "%s", tree->variables[node->value.var_index].name);
        return;
    }

    op_t op = node->value.op;

    const char* un = unary_tex_name (op);

    if (un != NULL) {
        fprintf (out, "%s\\left(", un);
        tex_node (node->left, out, tree, 0, 0, mark, 0);
        fprintf (out, "\\right)");
        return;
    }

    if (op == OP_LOG) {
        if (NLT == NODE_VALUE && NLV.number == 10) {
            fprintf (out, "\\lg\\left(");
        }

        else {
            fprintf (out, "\\log_{");
            tex_node (NL, out, tree, 0, 0, mark, 0);
            fprintf (out, "}\\left(");
        }

        tex_node (NR, out, tree, 0, 0, mark, 0);
        fprintf (out, "\\right)");
        return;
    }

    int my_prec = op_precedence (op);
    int parens = 0;

    if (my_prec < parent_prec) parens = 1;
    else if (my_prec == parent_prec && is_right && (op == OP_SUB || op == OP_DIV)) parens = 1;

    if (parens) fprintf (out, "(");

    if (op == OP_DIV) {
        fprintf (out, "\\frac{");
        tex_node (node->left, out, tree, 0, 0, mark, 0);
        fprintf (out, "}{");
        tex_node (node->right, out, tree, 0 ,0, mark, 0);
        fprintf (out, "}");
        if (parens) fprintf (out, ")");

        return;
    }

    if (op == OP_FACT) {
        tex_node (node->left, out, tree, 5, 0, mark, 0);
        fprintf (out, "!");
        if (parens) fprintf (out, ")");

        return;
    }

    else {
        tex_node (node->left, out, tree, my_prec, 0, mark, 0);

        const char* sym = "";
        switch (op) {
            case OP_ADD: sym = " + "; break;
            case OP_SUB: sym = " - "; break;
            case OP_MUL: sym = " \\cdot "; break;
            case OP_POW: sym = "^{"; break;
            default: break;
        }

        fprintf (out, "%s", sym);

        tex_node (node->right, out, tree, my_prec, 1, mark, 0);

        if (op == OP_POW) fprintf (out, "}");
    }

    if (parens) fprintf (out, ")");
    return;
}

const char* unary_tex_name (op_t op) {
    switch (op) {
        case OP_SIN: return "\\sin";
        case OP_COS: return "\\cos";
        case OP_TAN: return "\\tan";
        case OP_CTAN: return "\\cot";
        case OP_LN: return "\\ln";
        case OP_LG: return "\\lg";
        case OP_ARCSIN: return "\\arcsin";
        case OP_ARCCOS: return "\\arccos";
        case OP_ARCTG:  return "\\arctan";
        case OP_ARCCTG: return "\\arccot";
        case OP_SH: return "\\sinh";
        case OP_CH: return "\\cosh";
        case OP_TH: return "\\tanh";
        case OP_CTH: return "\\coth";
        case OP_ADD: case OP_SUB: case OP_MUL: case OP_DIV:
        case OP_POW: case OP_LOG: case OP_FACT: return NULL;
        default: return NULL;
    }
}

int op_arity (op_t op) {
    switch (op) {
        case OP_ADD: case OP_SUB: case OP_MUL:  case OP_DIV: case OP_POW: case OP_LOG: return 2;

        case OP_SIN: case OP_COS: case OP_TAN: case OP_CTAN:  case OP_LN:  case OP_LG:
        case OP_ARCSIN: case OP_ARCCOS: case OP_ARCTG: case OP_ARCCTG: case OP_SH:
        case OP_CH: case OP_TH: case OP_CTH: case OP_FACT: return 1;

        default: return 0;
    }
}

const char* random_phrases (const char** arr, size_t n) {
    assert (arr != NULL);
    assert (n > 0);

    return arr[rand() %n];
}

void dump_tex_stage (const node_t* target, const node_t* target_diff,
                     FILE* out, const tree_t* tree, int stage, const char* phrase, int skip) {
    assert (out != NULL);
    assert (tree != NULL);

    fprintf (out, "\n\\subsection*{Шаг %d.}\n\n", stage);

    if (skip) {
        fprintf (out, "\\begin{center}\\textit{%s}\\end{center}\n\n",
                 phrase ? phrase : random_phrases (skip_phrases, N_SKIP_PHRASES));
        return;
    }

    if (phrase != NULL) fprintf (out, "\\par\\noindent %s:\n\n", phrase);

    if (target_diff == NULL) return;

    const char* var = tree->variables[0].name;

    fprintf (out, "\\[\n");

    if (target != NULL) {
        fprintf (out, "\\left(");
        tex_node (target, out, tree, 0, 0, NULL, 1);
        fprintf (out, "\\right)'_{%s} = ", var);
    }

    tex_node (target_diff, out, tree, 0, 0, NULL, 0);
    fprintf (out, "\n\\]\n");
}

void dump_title_page(FILE* out, const node_t* root, const tree_t* tree) {
    assert(out != NULL);
    (void)root;
    (void)tree;

    fprintf(out, "\\documentclass{article}\n");
    fprintf(out, "\\usepackage{amsmath,amssymb}\n");
    fprintf(out, "\\usepackage[utf8]{inputenc}\n");
    fprintf(out, "\\usepackage[russian]{babel}\n");
    fprintf(out, "\\title{Дифференцирование: курс молодого бойца\\\\"
                 "\\large Как перестать бояться и полюбить производную}\n");
    fprintf(out, "\\author{Кафедра математического анализа\\\\"
                 "Курс: «Дифференцирование для тех, кто уже устал»}\n");
    fprintf(out, "\\begin{document}\n");
    fprintf(out, "\\maketitle\n");
    fprintf(out, "\\tableofcontents\n");
    fprintf(out, "\\newpage\n");
}

void dump_theory(FILE* out) {
    assert(out != NULL);

    fprintf(out, "\\section{Теоретическая справка}\n\n");
    fprintf(out, "\\subsection{Определение производной}\n");
    fprintf(out, "Производной функции $f(x)$ в точке $x_0$ называется предел\n");
    fprintf(out, "\\[ f'(x_0) = \\lim_{h \\to 0} \\frac{f(x_0+h)-f(x_0)}{h}, \\]\n");
    fprintf(out, "если таковой существует.\n\n");
    fprintf(out, "\\subsection{Правила дифференцирования}\n");
    fprintf(out, "\\begin{itemize}\n");
    fprintf(out, "\\item $(u+v)' = u' + v'$ — очевидно.\n");
    fprintf(out, "\\item $(uv)' = u'v + uv'$ — известно.\n");
    fprintf(out, "\\item $\\left(\\frac{u}{v}\\right)' = \\frac{u'v - uv'}{v^2}$ — "
                 "доказывается аналогично.\n");
    fprintf(out, "\\item $\\left(f(g(x))\\right)' = f'(g(x)) g'(x)$ — "
                 "доказательство оставим дял интереса читателю.\n");
    fprintf(out, "\\end{itemize}\n\n");
    fprintf(out, "\\subsection{Ряд Маклорена}\n");
    fprintf(out, "\\[ f(x) = \\sum_{k=0}^{\\infty} \\frac{f^{(k)}(0)}{k!} x^k. \\]\n");
    fprintf(out, "Сходимость ряда в каждой точке исследуется отдельно и "
                 "оставляется в качестве упражнения.\n\n");
}

void dump_exercises(FILE* out) {
    assert(out != NULL);

    fprintf(out, "\\section{Упражнения для самостоятельного решения}\n\n");
    fprintf(out, "\\begin{enumerate}\n");
    for (size_t i = 0; i < N_EXERCISES; i++) {
        fprintf(out, "\\item %s\n", exercises[i]);
    }
    fprintf(out, "\\end{enumerate}\n\n");
    fprintf(out, "\\textit{Ответы к упражнениям не приводятся ввиду "
                 "отсутствия их прорешивания составителями.}\n\n");
}

void dump_macloren_body (FILE* out, const node_t* f, const tree_t* tree, int var_index,
                         int terms) {
    assert (out != NULL);
    assert (f != NULL);
    assert (tree != NULL);

    const char* var = tree->variables[var_index].name;

    fprintf (out, "\\[\n");
    fprintf (out, "f(%s) \\approx ", var);

    node_t* cur = copy_node (f);
    int first = 1;
    int printed = 0;

    for (int k = 0; k < terms; k++) {
        node_t* val = optimize(substitute_variable(cur, var_index, 0));

        int if_zero = (val->type == NODE_VALUE && val->value.number == 0);

        if (!if_zero) {
            if (!first) fprintf(out, " + ");
            first = 0;
            printed++;

            if (k == 0) {
                tex_node(val, out, tree, 0, 0, NULL, 0);
            } else {
                fprintf(out, "\\frac{");
                tex_node(val, out, tree, 0, 0, NULL, 0);
                fprintf(out, "}{%d!}", k);
                if (k == 1) fprintf(out, "%s", var);
                else        fprintf(out, "%s^{%d}", var, k);
            }
        }

        tree_free(val);
        if (k + 1 < terms) {
            node_t* next = diff(cur, var_index);
            tree_free(cur);
            cur = optimize(next);
        }
    }

    if (printed == 0) fprintf(out, "0");
    tree_free(cur);
    fprintf(out, "\n\\]\n");
}

void dump_full_report(const node_t* f, const tree_t* tree, int var_index,
                      int terms, const char* filename) {
    assert(f != NULL);
    assert(tree != NULL);
    assert(filename != NULL);
    if (terms <= 0) return;

    FILE* out = fopen(filename, "w");
    if (out == NULL) return;

    srand((unsigned)time(NULL));

    dump_title_page(out, f, tree);
    dump_theory(out);

    fprintf(out, "\\section{Практическая часть}\n\n");

    int stage = 1;

    dump_tex_stage(NULL, (node_t*)f, out, tree, stage++,
                   "Итак, перед нами функция", 0);

    node_t* cur = copy_node(f);
    if (cur) cur->is_derivative = 1;

    fprintf(out, "Погнали поэтапно брать производную)\n\n");

    int step_done = 0;
    int diff_num = 0;
    int steps = 0;

    do {
        const node_t* target = NULL;
        node_t* next = diff_step (cur, var_index, &step_done, &target);

        if (!step_done) {
            tree_free (next);
            break;
        }

        node_t* target_diff = target ? apply_diff_rule (target, var_index) : NULL;

        const node_t* before = cur;
        cur = next;
        diff_num++;

        int skip_diff_stage = (diff_num > 2) && ((rand() % 100) < 30);
        dump_tex_stage (target, target_diff, out, tree, stage++,
                        skip_diff_stage ? NULL : random_phrases (diff_phrases, N_DIFF_PHRASES),
                        skip_diff_stage);

        tree_free (target_diff);
        tree_free ((node_t*)before);
    } while (step_done && ++steps < 200);

    dump_tex_stage (NULL, cur, out, tree, stage++,
                    "Собираем все вместе и волшебным образом получем", 0);

    int n = 0;
    int skip_next = 0;

    cur = optimize_const(cur, &n);
    dump_or_skip_stage (&skip_next, &stage, cur, out, tree, &n);

    cur = optimize_2(cur, &n);
    dump_or_skip_stage (&skip_next, &stage, cur, out, tree, &n);

    cur = optimize_3(cur, &n);
    dump_or_skip_stage (&skip_next, &stage, cur, out, tree, &n);

    cur = optimize_4(cur, &n);
    dump_or_skip_stage (&skip_next, &stage, cur, out, tree, &n);

    cur = optimize_5(cur, &n);
    dump_or_skip_stage (&skip_next, &stage, cur, out, tree, &n);

    cur = optimize_6(cur, &n);
    dump_or_skip_stage (&skip_next, &stage, cur, out, tree, &n);

    dump_tex_stage(NULL, cur, out, tree, stage++,
                   "Окончательно получаем", 0);

    tree_free(cur);

    fprintf(out, "\\section{Разложение в ряд Маклорена}\n\n");
    fprintf(out, "Как известно, ряд Маклорена функции $f(%s)$ имеет вид\n",
            tree->variables[var_index].name);
    fprintf(out, "\\[ f(%s) = \\sum_{k=0}^{\\infty} "
                 "\\frac{f^{(k)}(0)}{k!} %s^k. \\]\n\n",
            tree->variables[var_index].name,
            tree->variables[var_index].name);
    fprintf(out, "Ограничиваясь первыми %d членами, получаем\n\n", terms);

    dump_macloren_body(out, f, tree, var_index, terms);

    dump_exercises(out);

    fprintf(out, "\\end{document}\n");
    fclose(out);
}

void dump_or_skip_stage (int* skip_next, int* stage, node_t* cur, FILE* out, const tree_t* tree, int* n) {
    assert (skip_next != NULL);
    assert (stage != NULL);
    assert (cur   != NULL);
    assert (out   != NULL);
    assert (tree  != NULL);
    assert (n != NULL);

    if (*n > 0) {
        *skip_next = (rand() % 100) < 30;
        dump_tex_stage(NULL, cur, out, tree, (*stage)++,
                    *skip_next ? NULL : random_phrases (opt_phrases, N_OPT_PHRASES),
                    *skip_next);
        *n = 0;
    }
}
