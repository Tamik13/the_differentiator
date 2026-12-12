#include <assert.h>
#include <math.h>
#include <string.h>

#include "../include/differentiator.h"
#include "../include/tex_dump.h"

error_code_e string_to_node_elem(const char* string, node_s* node);
ssize_t      read_to_buffer     (const char* const file, char**  buffer);
error_code_e op_tree_destroy    (bin_tree_s* bin_tree, char** buffer);

error_code_e gen_diff_report();
error_code_e diff_in_dot_solve();

error_code_e open_menu();

ssize_t read_answer();
double  read_dot   ();
size_t  read_size_t();

void clean_buffer();

int main() {
    SAFE_CALL( log_start(), )

    SAFE_CALL( open_menu(), )

    SAFE_CALL( log_end(), )
    return 0;
}


error_code_e open_menu() {

    while (true) {
        switch(read_answer()) {

            case 0:
                LOG_OK("open_menu successfully");
                return SUCCESS;

            case 1:
                gen_diff_report();
                break;

            case 2:
                diff_in_dot_solve();
                break;

            case -1:
                LOG_ERROR("error in read_answer");
                return INCORRECT_PARAM;

            default:
                printf("Такого режима нет\n");
        }
    }
}


ssize_t read_answer() {
    printf( "0)Выйти\n"
            "1)Найти производную n порядка\n"
            "2)Найти производную в точке\n");

    ssize_t answer = 0;

    int cnt_read = scanf("%zd", &answer);
    clean_buffer();

    while (cnt_read < 1) {
        printf("Введите число\n");
        cnt_read = scanf("%zd", &answer);
        clean_buffer();
    }

    return answer;
}


double read_dot() {
    printf("Введите точку, в которой хотите найти производную\n");

    double answer = NAN;

    int cnt_read = scanf("%lg", &answer);
    clean_buffer();

    while (cnt_read < 1) {
        printf("Введите число\n");
        cnt_read = scanf("%lg", &answer);
        clean_buffer();
    }

    return answer;
}


size_t read_size_t() {
    size_t answer = 0;

    int cnt_read = scanf("%zu", &answer);
    clean_buffer();

    while (cnt_read < 1) {
        printf("Введите число\n");
        cnt_read = scanf("%zu", &answer);
        clean_buffer();
    }

    return answer;
}


error_code_e gen_diff_report() {
    char*      op_tree_buffer = NULL;
    bin_tree_s op_tree = {};

    printf("До какой степени дифференцировать?\n");

    size_t order = read_size_t();

    SAFE_CALL( open_tex(), )
    SAFE_CALL( op_tree_init(&op_tree, &op_tree_buffer), )

    TEX_DUMP_TEXT("\\section{Изначальная формула}\n");
    tex_dump_new_formula(op_tree.root);

    SAFE_CALL( branch_simplify(&op_tree, op_tree.root), op_tree_destroy(&op_tree, &op_tree_buffer))

    TEX_DUMP_TEXT("\\section{Упрощенная формула}\n");
    tex_dump_new_formula(op_tree.root);

    TEX_DUMP_TEXT("\\section{Тэйлор}")

    node_s* taylor_root = taylor_solve(op_tree.root, order);

    tex_dump_new_formula(taylor_root);

    TEX_DUMP_TEXT("\\section{Графики}")

    tex_dump_plot("./logs/gnuplot/x1graph.png", -100, 100, op_tree.root, taylor_root, NULL);
    tex_dump_plot("./logs/gnuplot/x10graph.png", -10, 10,  op_tree.root, taylor_root, NULL);
    tex_dump_plot("./logs/gnuplot/x100graph.png", -1, 1,   op_tree.root, taylor_root, NULL);

    // TEX_DUMP_TEXT("\\section{Дифференцирование}");

    // SAFE_CALL( diff_and_tex_n_times(&op_tree, order, op_tree_buffer), )

    op_tree_destroy(&op_tree, &op_tree_buffer);
    SAFE_CALL( close_tex(), )

    return SUCCESS;
}


error_code_e diff_in_dot_solve() {
    char*      buffer = NULL;
    bin_tree_s op_tree = {};

    SAFE_CALL( op_tree_init(&op_tree, &buffer), )

    bin_tree_s diff_tree = {};
    SAFE_CALL(create_diff_tree(&diff_tree, op_tree.root, false), op_tree_destroy(&op_tree, &buffer));

    GLOBAL_VAR_X = read_dot(); $ANCHOR;

    printf("Ответ: %lg\n", node_solve(diff_tree.root));
    op_tree_destroy(&op_tree, &buffer);
    bin_tree_destroy(&diff_tree);

    return SUCCESS;
}



void clean_buffer() {
    int ch = 0;

    while ((ch = getchar()) != '\n' && ch != EOF) {
        continue;
    }

    return;
}

