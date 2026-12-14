# **Differentiator: производные для самых непонятливых**

Перед вами реализация авторского дифференциатора на языке C на основе бинарного
дерева с пошаговым выводом всего процесса в LaTeX, разложением в ряд Маклорена и
оптимизацией дерева.

## **Функционал**

**Парсинг.**
Программа читает выражение из файла и строит дерево разбора методом рекурсивного
спуска. Поддерживаются `+`, `-`, `*`, `/`, `^`, унарные `+` и `-`, факториал `!`,
скобки, числа, переменные и функции (`sin`, `cos`, `tg`, `ctg`, `ln`, `lg`,
`arcsin`, `arccos`, `arctg`, `arcctg`, `sh`, `ch`, `th`, `cth`), а также бинарный
`log(base, arg)`. Полную грамматику можно прочитать в шапке `read.cpp`.

**Дифференцирование по шагам.** С помощью рекурсивного вызова происходит поэтапное
дифференцирование функций. Каждый шаг - отдельный шаг в тех отчете.

**Оптимизация.** В цикле осуществляются 6 оптимизаций до неизменяемой точки:
сворачиваются константы, убираются `1*x`, `0*x`, `0+x`, `x^1`, двойные минусы.

**Разложение в ряд Маклорена.** Дифференцируем `f` `k` раз, подставляем 0, делим
на `k!` и домножаем на `x^k`. Первые n желаемых членов пишутся в отчёт.

**Генерация отчёта.** `dump_full_report` собирает полноценный `.tex` — титульник,
оглавление, теория, практическая часть по шагам, ряд Маклорена, упражнения для
самостоятельного решения.

## **Запуск программы**

Необходимы компилятор C, [Graphviz](https://graphviz.org/) (для дампа в формате `
dot`) и `pdflatex` (для полного отчета в формате `.tex`).

Выражение записывается в `data/tree_data.txt` (например, `ln(x+1)*sin(2x+3)`),
после чего запускается программа:

```bash
g++ src/main.cpp src/bin_tree.cpp src/read.cpp src/diff.cpp src/optimize.cpp src
macloren.cpp src/math_dump.cpp -Isrc -o diff.exe
.\diff.exe
```
На выходе:

* data/differenciator.dot - дерево, полученное в результате дифференцирования

![пример](data/differenciator.svg)

* data/macloren_full.tex - поэтапный отчет о дифференцировании с некоторыми
типичными для матана приколами, теоретическими сведениями, разложением в ряд
Маклорена функции и веселой домашкой для совсем незанятых.

[*пример тех отчета*](https://molushkax.github.io/differentiator/full_mac.pdf)

## **Все о программной реализации**

Дифференциатор написан на основе бинарного дерева. Почему? Так как любая операция
(сложение, умножение, функция) имеет фиксированное число аргументов, у каждого
узла с операцией оказывается один или два ребёнка. А бинарное дерево, в свою
очередь, как раз - структура данных, в которой каждый узел имеет не более двух
"детей".

Для удобства работы с бинарными деревьями было написано следующее:

**структуры**

структура, хранящая информацию об узле
```cpp
struct node_t {
    node_type_t type;      // VALUE | VARIABLE | OPERATION
    union {
        double number;
        int    var_index;
        op_t   op;
    } value;
    node_t* parent;
    node_t* left;
    node_t* right;
    int     is_derivative; // флаг: этот узел ещё нужно/уже нет продифференцировать
};
```

структура, хранящая информацию о дереве и переменных
```cpp
struct tree_t {
    node_t*    root;
    size_t     size_of_tree;
    variable_t variables[64];
    size_t     var_count;
};
```

структура переменной
```cpp
struct variable_t {
    char   name[16];
    double value;
};
```
**функции**
*парсер и чтение*
```cpp
читает выражение из файла и возвращает корень дерева
node_t* read_data_from_file (FILE* in, tree_t* tree);

грамматика, расписана в шапке read.cpp
node_t* try_get_grammar    (parser_t* ps);
node_t* try_get_expression (parser_t* ps);
node_t* try_get_term       (parser_t* ps);
node_t* try_get_unary      (parser_t* ps);
node_t* try_get_power      (parser_t* ps);
node_t* try_get_atom       (parser_t* ps);
node_t* try_get_number     (parser_t* ps);
node_t* try_get_variable   (parser_t* ps);
node_t* try_get_function   (parser_t* ps, int op);
```
*работа с деревом*
```cpp
функция, считающая размер дерева
size_t tree_size (const node_t* node);

функция, вычисляющая значение дерева при текущих значениях переменных
double eval_tree (const node_t* node, tree_t* tree);

функция, отлавливающая ошибки при работе с деревом
int tree_verify (tree_t* tree, const char* function_name, int line);

функция, проверяющая, что у каждого узла правильное число детей
tree_error_t check_children (node_t* node, int* n);

функция, копирующая узел
node_t* copy_node (const node_t* node);

функция, уничтожающая дерево и освобождающая после него память
void tree_free (node_t* node);
```

*дифференцирование*
```cpp
функция, берущая производную с полным раскрытием всех is_derivative
node_t* diff (const node_t* node, int var_index);

функция, делающая один шаг дифференцирования
node_t* diff_step (const node_t* node, int var_index, int* step_done, const
node_t** target_out);

функция, применяющая правило дифференцирования без раскрытия вложенных производных
node_t* apply_diff_rule (const node_t* node, int var_index);

функция, применяющая конкретное правило (произведение, частное, сложная функция и
тд)
node_t* apply_rule (const node_t* node, int var_index);

функция, раскрывающая все is_derivative-узлы в дереве
node_t* resolve_derivatives (node_t* node, int var_index);

функция, делающая узел-заглушку с is_derivative = 1
node_t* make_diff_node (const node_t* node, int var_index);
```

*ряд Маклорена*
```cpp
функция, подставляющая значение вместо переменной
node_t* substitute_variable (const node_t* node, int var_index, double value);

функция, строящая разложение в ряд Маклорена до terms членов
node_t* build_macloren (const node_t* f, int var_index, int terms);
```

**DSL для удобного и понятного написания кода**
обертки, которые при раскрытии создают новые узлы и соединяют их друг с другом

```cpp
#define N(x)          make_number (x)
#define ADD(a, b)     make_op (OP_ADD, a, b)
#define SUB(a, b)     make_op (OP_SUB, a, b)
#define MUL(a, b)     make_op (OP_MUL, a, b)
#define DIV(a, b)     make_op (OP_DIV, a, b)
#define POW(a, b)     make_op (OP_POW, a, b)
#define LN(x)         make_unary (OP_LN, x)
#define SIN(x)        make_unary (OP_SIN, x)
#define COS(x)        make_unary (OP_COS, x)
// и так далее для всех функций
```
## **Tech дамп**

Главная фича - тех-дамп. Это не просто дамп дерева, а полноценный LaTeX-отчёт,
который одновременно и смешной, и полезный: в одном .tex собрано всё сразу -
теория, пошаговое дифференцирование конкретной функции, разложение в ряд Маклорена
и домашка для самостоятельного решения. На каждом шаге случайно выбирается фраза
из [math_prikoli.h](include/math_prikoli.h) — «В силу очевидных соображений», «После
очевидных упрощений», «Автор счёл возможным не утомлять тебя подробностями этого
этапа» и многие другие в попытке создать пародию на типичные для матанализа
рандомные непонятные преобразования. Примерно 30% шагов после первых двух вообще
пропускаются с оправданием фразой из skip_phrases.

## **Итог**

Проект был написан в учебных целях при изучении основ языка C. При нахождение багов просьба писать на моей страничке в разделе [Issues](https://github.com/molushkax/differentiator/issues).
