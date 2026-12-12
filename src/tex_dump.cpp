#include <assert.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdarg.h>

#include "../include/tex_dump.h"
#include "../include/differentiator.h"

FILE*             GLOBAL_TEX_FILE = NULL;
const char* const tex_file_name   = "./logs/tex/log.tex";

void make_title();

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
            "\\usepackage{graphicx}"
            "\\usepackage{breqn}\n"
            "\\pgfplotsset{compat=1.18}\n"
            "\\begin{document}\n");

    make_title();

    return SUCCESS;
}


void make_title() {

    fprintf(GLOBAL_TEX_FILE,
            "\\begin{titlepage}\n"
            "\\thispagestyle{empty}\n"
            "\\centerline{\\large Министерство науки и высшего образования РФ}\n"
            "\\centerline{\\large НИУ \"Московский физико технический университет\"}\n"
            "\\centerline{\\large Кафедра высшей математики}\n"
            "\\vfill\n"
            "\\centerline{\\LARGE \\bfseries Файлы Шмидта}\n"
            "\\centerline{\\Large \\bfseries Засекреченный архив}\n"
            "\\vfill\n"
            "\\centerline{Долгопа --- 2026\n}\n"
            "\\end{titlepage}\n");

    return;
}


void tex_dump_text(const size_t size, const char* const buffer, ...) {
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


error_code_e tex_dump_plot(const char* const png_plot_name, double left_board, double right_board,
                           node_s* first_node, node_s* second_node, node_s* thread_node) {
    const char* const first_data_name  = "../THE_DIFFERENTIATOR/logs/gnuplot/plot_first_data.txt";
    const char* const second_data_name = "../THE_DIFFERENTIATOR/logs/gnuplot/plot_second_data.txt";
    const char* const thread_data_name = "../THE_DIFFERENTIATOR/logs/gnuplot/plot_thread_data.txt";

    if (first_node  != NULL) SAFE_CALL( make_plot_data(first_data_name,  first_node, left_board, right_board),  );
    if (second_node != NULL) SAFE_CALL( make_plot_data(second_data_name, second_node, left_board, right_board), );
    if (thread_node != NULL) SAFE_CALL( make_plot_data(thread_data_name, thread_node, left_board, right_board), );

    FILE* plot_file = fopen("./logs/gnuplot/plot.gp", "w");

    if (plot_file == NULL) {
        LOG_ERROR("cant open plot_file");
        return ERROR_DURING_OPEN;
    }

    fprintf(plot_file,
        "# plot.gp\n"
        "set terminal pngcairo size 1200,700\n\n"
        "set output \"%s\"\n\n"
        "set xrange [*:*]\n"
        "set yrange [-10:10]\n\n", png_plot_name);

    if (first_node != NULL) {
        fprintf(plot_file,
            "plot \"%s\""
            " with lines title \"Первый график по точкам\"", first_data_name);
    }

    if (second_node != NULL) {
        fprintf(plot_file,
            ", \\ \n\"%s\""
            " with lines title \"Второй график по точкам\"", second_data_name);
    }

    if (thread_node != NULL) {
        fprintf(plot_file,
            ", \\ \n\"%s\""
            " with lines title \"Третий график по точкам\"", thread_data_name);
    }


    if (fclose(plot_file)) {
        LOG_ERROR("cant close plot_file");
    }

    system("gnuplot -persist ../THE_DIFFERENTIATOR/logs/gnuplot/plot.gp");

    TEX_DUMP_TEXT("\\begin{figure}[htbp]\n"
                  "\\t\\centering\n")
    tex_dump_text(100, "\\includegraphics[width=0.7\\linewidth]{%s}\n", png_plot_name);
    TEX_DUMP_TEXT("\\end{figure}\n")
    return SUCCESS;
}


error_code_e make_plot_data(const char* const data_name, node_s* node, double left_boarder, double right_boarder) {
    assert(node != NULL);

    if (left_boarder > right_boarder) {
        return INCORRECT_PARAM;
    }

    const size_t count_cords = 10000;

    FILE* plot_data_file = fopen(data_name, "w");

    if (plot_data_file == NULL) {
        LOG_ERROR("cant open plot_data_file");
        return ERROR_DURING_OPEN;
    }

    for (size_t cord_num = 0; cord_num < count_cords; cord_num++) {
        double coord_x = left_boarder + (right_boarder - left_boarder) * cord_num / count_cords;
        GLOBAL_VAR_X = coord_x;

        double coord_y = node_solve(node);

        fprintf(plot_data_file, "%lg %lg\n", coord_x, coord_y);
    }

    if (fclose(plot_data_file)) {
        LOG_ERROR("cant close plot_data_file");
    }
    GLOBAL_VAR_X = 0;

    return SUCCESS;
}

