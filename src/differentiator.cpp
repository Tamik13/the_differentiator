#include <assert.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>

#include "../include/differentiator.h"

double GLOBAL_VAR_X = 0;

                       //  hash    new_op_node  diff_op     tex_dump       number
op_info op_info_arr[] = {{177615,    op_mul,   diff_mul,   tex_dump_mul,   OP_MUL},
                         {177616,    op_plus,  diff_plus,  tex_dump_plus,  OP_PLUS},
                         {177618,    op_minus, diff_minus, tex_dump_minus, OP_MINUS},
                         {177620,    op_div,   diff_div,   tex_dump_div,   OP_DIV},
                         {177667,    op_exp,   diff_exp,   tex_dump_exp,   OP_EXP},
                         {5863583,   op_ln,    diff_ln,    tex_dump_ln,    OP_LN},
                         {193488586, op_cos,   diff_cos,   tex_dump_cos,   OP_COS},
                         {193505807, op_sin,   diff_sin,   tex_dump_sin,   OP_SIN}};

const char* const tex_file_name   = "./logs/tex/log.tex";
      FILE*       GLOBAL_TEX_FILE = NULL;



error_code_e create_diff_tree(bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    SAFE_CALL( bin_tree_assign(bin_tree), )
    bin_tree->root = diff(node);

    if (bin_tree->root == NULL) {
        bin_tree_destroy(bin_tree);
        LOG_ERROR("cant diff node");
        return INCORRECT_PARAM;
    }

    bin_tree->count_nodes = count_nodes(bin_tree->root);

    bin_tree_dmp(bin_tree);

    return SUCCESS;
}


void init_node(node_s* node, elem_type_e type, data_elem_u value, node_s* left, node_s* right) {
    assert(node != NULL);

    if (type == TYPE_OP) {
        node->data.op = value.op;

    } else if (type == TYPE_CONST) {
        node->data.konst = value.konst;

    } else {
        node->data.var = value.var;
    }

    node->left  = left;
    node->right = right;
    node->type  = type;

    return;
}


node_s* new_node(elem_type_e type, data_elem_u value, node_s* left, node_s* right) {

    node_s* node = (node_s*)calloc(1, sizeof(node_s));
    if (node == NULL) {
        LOG_ERROR("allocation error in calloc new node");
        return NULL;
    }

    init_node(node, type, value, left, right);
    assert(node != NULL);
    return node;
}


node_s* copy_node(node_s* node) {
    assert(node != NULL);

    node_s* node_copy = (node_s*)calloc(1, sizeof(node_s));
    if (node == NULL) {
        LOG_ERROR("allocation error in calloc node copy");
        return NULL;
    }

    init_node(node_copy, node->type, node->data, node->left, node->right);

    return node_copy;
}


node_s* copy_branch(node_s* node) {

    if (node == NULL) {
        return NULL;
    }

    node_s* node_copy = copy_node  (node);
    node_copy->left   = copy_branch(node->left);
    node_copy->right  = copy_branch(node->right);

    return node_copy;
}


error_code_e branch_simplify(bin_tree_s* bin_tree, node_s* node) {
    assert(node != NULL);

    if (node->left != NULL) {
        SAFE_CALL( branch_simplify(bin_tree, node->left), )
    }

    if (node->right != NULL) {
        SAFE_CALL( branch_simplify(bin_tree, node->right), )
    }

    if (node->left == NULL || node->right == NULL) {
        return SUCCESS;
    }

    SAFE_CALL( conv_consts   (bin_tree, node), )
    SAFE_CALL( plus_simplify (bin_tree, node), )
    SAFE_CALL( minus_simplify(bin_tree, node), )
    SAFE_CALL( mul_simplify  (bin_tree, node), )
    SAFE_CALL( exp_simplify  (bin_tree, node), )

    bin_tree_dmp(bin_tree);
    LOG_OK("brunch simplify successfully");
    return SUCCESS;
}




double node_solve(bin_tree_s* bin_tree, node_s* node) {
    assert(node        != NULL);

    if (node->type == TYPE_CONST) {
        return node->data.konst;
    }

    if (node->type == TYPE_VAR) {
        return GLOBAL_VAR_X;
    }

    switch (node->data.op) {
            case OP_PLUS:
                return node_solve(bin_tree, node->left) + node_solve(bin_tree, node->right);

            case OP_MINUS:
                return node_solve(bin_tree, node->left) - node_solve(bin_tree, node->right);

            case OP_MUL:
                return node_solve(bin_tree, node->left) * node_solve(bin_tree, node->right);

            case OP_DIV:
                return node_solve(bin_tree, node->left) / node_solve(bin_tree, node->right);

            case OP_SIN:
                return sin(node_solve(bin_tree, node->left));

            case OP_COS:
                return cos(node_solve(bin_tree, node->left));

            case OP_LN:
                return log(node_solve(bin_tree, node->left));

            case OP_EXP:
                return solve_exp(node_solve(bin_tree, node->left), node_solve(bin_tree, node->right));

            default:
                LOG_ERROR("Incorrect param");
        }

    bin_tree_dmp(bin_tree);
    return NAN;
}


double solve_exp(double num, double exp) {

    double res = 1;

    for (size_t i = 0; i < exp; i++) {
        res *= num;
    }

    return res;
}


error_code_e conv_consts(bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->left->type == TYPE_CONST && node->right->type == TYPE_CONST) {
        assert(node->type == TYPE_OP);

        data_elem_u new_data = {};
        new_data.konst = node_solve(bin_tree, node);

        if (isnan(new_data.konst)) {
            LOG_ERROR("cant solve node");
            return INCORRECT_PARAM;
        }

        init_node(node, TYPE_CONST, new_data, NULL, NULL);

        bin_tree_del_node(bin_tree, &node->left);
        bin_tree_del_node(bin_tree, &node->right);

    }

    LOG_OK("conv_consts successfully");
    return SUCCESS;
}

error_code_e plus_simplify (bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_PLUS) {
        return SUCCESS;
    }

    if (node->left->data.konst == 0  && node->left->type == TYPE_CONST) {

        change_to_right_son(bin_tree, node);

    } else if (node->right->data.konst == 0 && node->right->type  == TYPE_CONST) {

        change_to_left_son(bin_tree, node);

    }

    LOG_OK("plus_simplify successfully");
    return SUCCESS;
}


error_code_e minus_simplify(bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_MINUS) {
        return SUCCESS;
    }

    if (node->left->data.konst == 0  && node->left->type == TYPE_CONST) {

        change_to_right_son(bin_tree, node);

    } else if (node->right->data.konst == 0 && node->right->type  == TYPE_CONST) {

        change_to_left_son(bin_tree, node);

    }

    LOG_OK("minus_simplify successfully");
    return SUCCESS;
}


error_code_e mul_simplify  (bin_tree_s* bin_tree, node_s* node) {
    assert(bin_tree != NULL);
    assert(node     != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_MUL) {
        return SUCCESS;
    }

    if ((node->left->data.konst  == 0 && node->left->type  == TYPE_CONST) ||
        (node->right->data.konst == 0 && node->right->type == TYPE_CONST)) {

        bin_tree_del_node(bin_tree, &node->left);
        bin_tree_del_node(bin_tree, &node->right);

        init_node(node, TYPE_CONST, {.konst = 0}, NULL, NULL);

    } else if (node->left->data.konst == 1 && node->left->type  == TYPE_CONST) {

        change_to_right_son(bin_tree, node);

    } else if (node->right->data.konst == 1 && node->right->type  == TYPE_CONST) {

        change_to_left_son(bin_tree, node);

    }

    LOG_OK("mul_simplify successfully");
    return SUCCESS;
}


error_code_e exp_simplify(bin_tree_s* bin_tree, node_s* node) {
    assert(bin_tree != NULL);
    assert(node     != NULL);

    if (node->type != TYPE_OP || node->data.op != OP_EXP) {
        return SUCCESS;
    }

    if (node->left->data.konst  == 1 && node->left->type  == TYPE_CONST ||
        node->right->data.konst == 1 && node->right->type == TYPE_CONST ||
        node->left->data.konst  == 0 && node->left->type == TYPE_CONST) {

        change_to_left_son(bin_tree, node);

    } else if (node->right->data.konst == 0 && node->right->type == TYPE_CONST) {

        node_s* left_son  = node->left;
        node_s* right_son = node->right;

        init_node(node, TYPE_CONST, {.konst = 1}, NULL, NULL);

        bin_tree_del_node(bin_tree, &left_son); // TODO del branch
        bin_tree_del_node(bin_tree, &right_son);

    }

    LOG_OK("mul_simplify successfully");
    return SUCCESS;
}



bool is_const(node_s* node) {
    if (node == NULL) {
        return true;

    } else if (node->type == TYPE_VAR) {
        return false;

    } else {
        return is_const(node->left) && is_const(node->right);
    }
}


void change_to_left_son (bin_tree_s* bin_tree, node_s* node) {
    assert(node != NULL);
    assert(bin_tree != NULL);

    node_s* left_son  = node->left;
    node_s* right_son = node->right;

    init_node(node, node->left->type, node->left->data, node->left->left, node->left->right);

    bin_tree_del_node(bin_tree, &left_son);
    bin_tree_del_node(bin_tree, &right_son);

    return;
}


void change_to_right_son(bin_tree_s* bin_tree, node_s* node) {
    assert(node != NULL);
    assert(bin_tree != NULL);

    node_s* left_son  = node->left;
    node_s* right_son = node->right;

    init_node(node, node->right->type, node->right->data, node->right->left, node->right->right);

    bin_tree_del_node(bin_tree, &left_son);
    bin_tree_del_node(bin_tree, &right_son);

    return;
}


node_s* zero_node() {
    return new_node(TYPE_CONST, {.konst = 0}, NULL, NULL);
}


node_s* one_node() {
    return new_node(TYPE_CONST, {.konst = 1}, NULL, NULL);
}

node_s* m_one_node() {
    return new_node(TYPE_CONST, {.konst = -1}, NULL, NULL);
}


node_s* op_plus(node_s* first_node, node_s* second_node) {
    assert(first_node != NULL); assert(second_node != NULL);
    return new_node(TYPE_OP, {.op = OP_PLUS}, first_node, second_node);
}


node_s* op_minus(node_s* first_node, node_s* second_node) {
    assert(first_node != NULL); assert(second_node != NULL);
    return new_node(TYPE_OP, {.op = OP_MINUS}, first_node, second_node);
}


node_s* op_mul(node_s* first_node, node_s* second_node) {
    assert(first_node != NULL); assert(second_node != NULL);
    return new_node(TYPE_OP, {.op = OP_MUL}, first_node, second_node);
}


node_s* op_div(node_s* first_node, node_s* second_node) {
    assert(first_node != NULL); assert(second_node != NULL);
    return new_node(TYPE_OP, {.op = OP_DIV}, copy_branch(first_node), copy_branch(second_node));
}


node_s* op_sin(node_s* first_node, node_s* second_node) {
    assert(first_node != NULL);
    return new_node(TYPE_OP, {.op = OP_SIN}, first_node, NULL);
}


node_s* op_cos(node_s* first_node, node_s* second_node) {
    assert(first_node != NULL);
    return new_node(TYPE_OP, {.op = OP_COS}, first_node, NULL);
}


node_s* op_exp(node_s* first_node, node_s* second_node) {
    assert(first_node  != NULL); assert(second_node != NULL);
    return new_node(TYPE_OP, {.op = OP_EXP}, first_node, second_node);
}


node_s* op_ln(node_s* first_node, node_s* second_node) {
    assert(first_node  != NULL);
    return new_node(TYPE_OP, {.op = OP_LN}, first_node, second_node);
}


node_s* diff(node_s* node) {
    assert(node != NULL);

    switch (node->type) {

        case TYPE_CONST:
            return zero_node();

        case TYPE_VAR:
            return one_node();

        case TYPE_OP:
            return op_info_arr[node->data.op].diff_op(node);

        case NAT:
        default:
            LOG_ERROR("Incorrect param");
            return NULL;
    }

    LOG_ERROR("Incorrect param");
    return NULL;
}


node_s* diff_plus(node_s* node) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_node = op_plus(diff(node->left), diff(node->right));

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_minus(node_s* node) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_node = op_minus(diff(node->left), diff(node->right));

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_mul(node_s* node) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_left  = diff(node->left);
    node_s* diff_right = diff(node->right);
    node_s* copy_left  = copy_branch(node->left);
    node_s* copy_right = copy_branch(node->right);

    node_s* diff_node = op_plus(op_mul(diff_left, copy_right), op_mul(diff_right, copy_left)); // TODO branch simplify

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_div(node_s* node) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_left  = diff(node->left);
    node_s* diff_right = diff(node->right);
    node_s* copy_left  = copy_branch(node->left);
    node_s* copy_right = copy_branch(node->right);

    node_s* diff_node = op_div(op_minus(op_mul(diff_left, copy_right), op_mul(copy_left, diff_right)), op_mul(copy_right, copy_right));

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_sin(node_s* node) {
    assert(node != NULL);
    assert(node->left  != NULL);

    node_s* diff_node = op_mul(op_cos(copy_branch(node->left), NULL), diff(node->left));

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}

node_s* diff_cos(node_s* node) {
    assert(node != NULL);
    assert(node->left  != NULL);

    node_s* diff_node = op_mul(diff(node->left), op_mul(m_one_node(), op_sin(copy_branch(node->left), NULL)));

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_exp(node_s* node) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    bool is_left_const  = is_const(node->left);
    bool is_right_const = is_const(node->right);

    node_s* diff_node = NULL;

    if (is_left_const && is_right_const) {

        return zero_node();

    } else if (!is_left_const && is_right_const) {

        diff_node = op_mul(op_mul(copy_branch(node->right), op_exp(copy_branch(node->left), op_minus(copy_branch(node->right), one_node()))), diff(node->left));

    } else if (is_left_const && !is_right_const) {

        diff_node = op_mul(op_mul(copy_branch(node), op_ln(node->left, NULL)), diff(node->right));

    } else {

        diff_node = op_mul(copy_branch(node), op_plus(op_mul(diff(node->right), op_ln(copy_branch(node->left), NULL)), op_mul(diff(node->left), op_div(copy_branch(copy_branch(node->right)), copy_branch(node->left)))));
        // (f^g)' = f^g(g'*lnf + f'*g/f)
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}

node_s* diff_ln(node_s* node) {
    assert(node       != NULL);
    assert(node->left != NULL);

    node_s* diff_node = op_mul(op_div(one_node(), copy_branch(node->left)), diff(node->left));

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


error_code_e open_tex() {
    GLOBAL_TEX_FILE = fopen(tex_file_name, "w");

    if (GLOBAL_TEX_FILE == NULL) {
        LOG_ERROR("cant open tex file");
        return ERROR_DURING_OPEN;
    }

    srand((unsigned int)time(NULL));

    fprintf(GLOBAL_TEX_FILE,
            "\\documentclass[12pt]{article}\n"
            "\\usepackage[T2A]{fontenc}\n"
            "\\usepackage[russian]{babel}\n"
            "\\usepackage{pgfplots}\n"
            "\\usepackage{breqn}\n"
            "\\pgfplotsset{compat=1.18}\n"
            "\\title{Файлы Шмидта}\n"
            "\\author{Архив, засекреченный кафедрой вышмата}\n"
            "\\begin{document}\n"
            "\\maketitle");

    return SUCCESS;
}


void _tex_dump_text(const size_t size, const char* const buffer, ...) {
    assert(buffer != NULL);

    if (GLOBAL_TEX_FILE == NULL) {
        return;
    }

    va_list ap = {};
    va_start(ap, buffer);

    size_t new_buffer_size = size * 10;
    char*  new_buffer      = (char*)calloc(new_buffer_size, sizeof(char));

    if (new_buffer == NULL) {
        LOG_ERROR("cant new_buffer allocate");
        return;
    }

    if (vsnprintf(new_buffer, size, buffer, ap) == -1) {
        LOG_ERROR("error in vsnprintf");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, "%s", new_buffer);

    free(new_buffer);
    return;

}


void tex_dump_node(node_s* node) {

    switch (node->type) {
        case TYPE_CONST:
            tex_dump_const(node);
            return;

        case TYPE_VAR:
            tex_dump_var(node);
            return;

        case TYPE_OP:
            tex_dump_op(node);
            return;

        case NAT:
        default:
            LOG_ERROR("incorrect param");
    }
}


void tex_dump_new_formula(node_s* node) {
    assert(node != NULL);

    TEX_DUMP_TEXT("\n\\begin{dmath*}\n");
    tex_dump_node(node);
    TEX_DUMP_TEXT("\n\\end{dmath*}\n");

    return;
}


void tex_very_smart_words() {
    size_t count_quote = 12;
    size_t quote = (size_t)rand() % count_quote;

    switch (quote) {
        case 0:
            TEX_DUMP_TEXT("Вы же проходили это в школе?\n");
            return;

        case 1:
            TEX_DUMP_TEXT("Это теоретичесий МИНИМУМ! (Не максимум)\n");
            return;

        case 2:
            TEX_DUMP_TEXT("Надеюсь, понравилось узнать о Вселенной что-то.\n");
            return;

        case 3:
            TEX_DUMP_TEXT("Охх, сейчас такое расскажу...\n");
            return;

        case 4:
            TEX_DUMP_TEXT("Часть 6: Частичный нуклеосинтез\n");
            return;

        case 5:
            TEX_DUMP_TEXT("Это же плотность энергии вакуума, как вы собрались ее использовать?\n");
            return;

        case 6:
            TEX_DUMP_TEXT("Мы как-то очень далеко ушли от основ. Ну ничего, интересно же)\n")
            return;

        case 7:
            TEX_DUMP_TEXT("Ощутите перед сном масштабы)\n")
            return;

        case 8:
            TEX_DUMP_TEXT("А вам нравятся лабы?\n")
            return;

        case 9:
            TEX_DUMP_TEXT("Бомбическая КР получилась для вас)\n")
            return;

        case 10:
            TEX_DUMP_TEXT("А то я тоже школьникам когда то делал олимпиадные задачи. Вам лучше их не видеть.\n")
            return;

        case 11:
            TEX_DUMP_TEXT("Если не сходится с таблицей, то либо вы ошиблись, либо вам дали гроб. Но кафедра обычно гробы не допускает. Я знаю, я пытался.\n")
            return;

        default:
            LOG_ERROR("incorrect switch");
            return;
    }

    LOG_ERROR("incorrect switch");
    return;
}


error_code_e close_tex() {
    fprintf(GLOBAL_TEX_FILE,
            "\\end{document}");

    if (fclose(GLOBAL_TEX_FILE) == EOF) {
        system("pdflatex -output-directory=/Users/tamerlannagaev/prodva/THE_DIFFERENTIATOR/logs/tex /Users/tamerlannagaev/prodva/THE_DIFFERENTIATOR/logs/tex/log.tex");
        LOG_ERROR("cant close tex file");
        return ERROR_DURING_CLOSE;
    }

    GLOBAL_TEX_FILE = NULL;

    system("pdflatex -output-directory=/Users/tamerlannagaev/prodva/THE_DIFFERENTIATOR/logs/tex /Users/tamerlannagaev/prodva/THE_DIFFERENTIATOR/logs/tex/log.tex");
    system("open logs/tex/log.pdf");

    return SUCCESS;
}


void tex_dump_const(node_s* node) {
    assert(node != NULL);

    if (node->data.konst >= 0) fprintf(GLOBAL_TEX_FILE, "%lg",   node->data.konst);
    else                       fprintf(GLOBAL_TEX_FILE, "(%lg)", node->data.konst);

    return;
}


void tex_dump_var(node_s* node) {
    assert(node != NULL);

    fprintf(GLOBAL_TEX_FILE, "x");

    return;
}


void tex_dump_op(node_s* node) {
    assert(node != NULL);

    op_info_arr[node->data.op].tex_dump(node);
}


void tex_dump_plus(node_s* node) {
    assert(node != NULL);

    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("plus dont have left son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, "+");

    if (node->right != NULL) {
        tex_dump_node(node->right);
    } else {
        LOG_ERROR("plus dont have right son");
        return;
    }


    return;
}


void tex_dump_minus(node_s* node) {
    assert(node != NULL);


    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("minus dont have left son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, " - ");

    if (node->right != NULL) {
        tex_dump_node(node->right);
    } else {
        LOG_ERROR("minus dont have right son");
        return;
    }

    return;
}


void tex_dump_mul(node_s* node) {
    assert(node != NULL);

    if (node->left != NULL) {

        if (node->left->type == TYPE_OP && (node->left->data.op == OP_PLUS || node->left->data.op == OP_MINUS)) {
            fprintf(GLOBAL_TEX_FILE, "(");
        }

        tex_dump_node(node->left);

    } else {
        LOG_ERROR("mul dont have left son");
        return;
    }

    if (node->left->type == TYPE_OP && (node->left->data.op == OP_PLUS || node->left->data.op == OP_MINUS)) {
        fprintf(GLOBAL_TEX_FILE, ")");
    }

    fprintf(GLOBAL_TEX_FILE, " \\cdot ");

    if (node->right != NULL) {
        tex_dump_node(node->right);
    } else {
        LOG_ERROR("mul dont have right son");
        return;
    }

    return;
}


void tex_dump_div(node_s* node) {
    assert(node != NULL);

    fprintf(GLOBAL_TEX_FILE, "\\frac{");

    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("div dont have left son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, "}{");

    if (node->right != NULL) {
        tex_dump_node(node->right);
    } else {
        LOG_ERROR("div dont have right son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, "}");

    return;
}


void tex_dump_cos(node_s* node) {
    assert(node != NULL);

    fprintf(GLOBAL_TEX_FILE, "\\cos{(");

    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("cos dont have left son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, ")}");

    return;
}


void tex_dump_sin(node_s* node) {
    assert(node != NULL);

    fprintf(GLOBAL_TEX_FILE, "\\sin{(");

    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("sin dont have left son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, ")}");

    return;
}


void tex_dump_exp(node_s* node) {
    assert(node != NULL);

    fprintf(GLOBAL_TEX_FILE, "{");

    if (node->left->type == TYPE_OP && node->right != NULL) {
        fprintf(GLOBAL_TEX_FILE, "(");
    }

    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("exp dont have left son");
        return;
    }

    if (node->left->type == TYPE_OP && node->right != NULL) {
        fprintf(GLOBAL_TEX_FILE, ")");
    }

    fprintf(GLOBAL_TEX_FILE, "}^{");

    if (node->right != NULL) {
        tex_dump_node(node->right);
    } else {
        LOG_ERROR("exp dont have right son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, "}");

    return;
}

void tex_dump_ln(node_s* node) {
    assert(node != NULL);

    fprintf(GLOBAL_TEX_FILE, "\\ln{(");

    if (node->left != NULL) {
        tex_dump_node(node->left);
    } else {
        LOG_ERROR("ln dont have left son");
        return;
    }

    fprintf(GLOBAL_TEX_FILE, ")}");

    return;
}


ssize_t op_hash_bin_psk(unsigned long hash) {
    ssize_t l = 0, r = sizeof(op_info_arr) / sizeof(op_info_arr[0]) - 1;

    while (l < r) {
        assert(l <= r);
        ssize_t m = (l + r) / 2;

        if (op_info_arr[m].hash == hash) {
            return (size_t)op_info_arr[m].number;
        } else if (op_info_arr[m].hash < hash) {
            l = m + 1;
        } else {
            r = m - 1;
        }
    }

    if (op_info_arr[l].hash == hash) {
        return (size_t)op_info_arr[l].number;
    }

    return -1;
}

ssize_t count_nodes(node_s* node) {
    if (node == NULL) {
        return 0;
    }

    return count_nodes(node->left) + count_nodes(node->right) + 1;
}


node_s* tex_explain_op(node_s* node, node_s* diff_node) {
    assert(node      != NULL);
    assert(diff_node != NULL);

    if (GLOBAL_TEX_FILE == NULL) {
        return diff_node;
    }

    bin_tree_s diff_tree  = {};
    diff_tree.count_nodes = count_nodes(diff_node);
    diff_tree.root        = diff_node;

    branch_simplify(&diff_tree, diff_node);

    TEX_DUMP_TEXT("\\begin{dmath*}\n")
    TEX_DUMP_TEXT("\\frac{d}{dx}(")
    tex_dump_node(node);
    TEX_DUMP_TEXT(") = ")

    tex_dump_node(diff_node);
    TEX_DUMP_TEXT("\n");
    TEX_DUMP_TEXT("\\end{dmath*}\n")

    return diff_node;
}

