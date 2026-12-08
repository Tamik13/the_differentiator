#include <assert.h>
#include <math.h>
#include <string.h>

#include "../include/differentiator.h"
#include "../include/tex_dump.h"

error_code_e string_to_node_elem(const char* string, node_s* node);
ssize_t      read_to_buffer     (const char* const file, char**  buffer);
error_code_e op_tree_destroy    (bin_tree_s* bin_tree, char** buffer);

error_code_e diff_n_times();
error_code_e diff_in_dot_solve();

struct coord {
    double x;
    double y;
};

error_code_e gnu_plot_print(node_s* node, double scale);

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
                diff_n_times();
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

    int cnt_read = scanf("%zd", &answer);
    clean_buffer();

    while (cnt_read < 1) {
        printf("Введите число\n");
        cnt_read = scanf("%zd", &answer);
        clean_buffer();
    }

    return answer;
}


error_code_e diff_n_times() {

    char*      buffer = NULL;
    bin_tree_s op_tree = {};

    printf("До какой степени дифференцировать?\n");

    size_t exp = read_size_t();

    SAFE_CALL( open_tex(), )
    SAFE_CALL( op_tree_init(&op_tree, &buffer), )

    TEX_DUMP_TEXT("Изначальная формула:\n");
    tex_dump_new_formula(op_tree.root);

    SAFE_CALL( branch_simplify(&op_tree, op_tree.root), op_tree_destroy(&op_tree, &buffer))

    TEX_DUMP_TEXT("Упрощенная формула:\n");
    tex_dump_new_formula(op_tree.root);

    for (size_t ind = 0; ind < exp; ind++) {
        bin_tree_s diff_tree = {};
        SAFE_CALL( create_diff_tree(&diff_tree, op_tree.root), op_tree_destroy(&op_tree, &buffer));

        bin_tree_dmp(&op_tree);
        SAFE_CALL( branch_simplify(&diff_tree, diff_tree.root), op_tree_destroy(&op_tree, &buffer); bin_tree_destroy(&diff_tree))

        tex_very_smart_words();
        tex_dump_new_formula(diff_tree.root);

        tex_dump_plot(&op_tree, op_tree.root, "x1graph.png", 100);
        tex_dump_plot(&op_tree, op_tree.root, "x10graph.png", 1000);
        tex_dump_plot(&op_tree, op_tree.root, "x100graph.png", 10000);

        bin_tree_destroy( &op_tree);
        op_tree = diff_tree;
        bin_tree_dmp(&op_tree);
    }

    op_tree_destroy(&op_tree, &buffer);
    SAFE_CALL( close_tex(), )

    return SUCCESS;
}


error_code_e diff_in_dot_solve() {

    char*      buffer = NULL;
    bin_tree_s op_tree = {};

    SAFE_CALL( op_tree_init(&op_tree, &buffer), )

    bin_tree_s diff_tree = {};
    SAFE_CALL(create_diff_tree(&diff_tree, op_tree.root), op_tree_destroy(&op_tree, &buffer));

    GLOBAL_VAR_X = read_dot();

    printf("Ответ: %lg\n", node_solve(&diff_tree, diff_tree.root));
    op_tree_destroy(&op_tree, &buffer);
    bin_tree_destroy(&diff_tree);

    return SUCCESS;
}


error_code_e gnu_plot_print(bin_tree_s* bin_tree, node_s* node, double scale) {
    assert(node != NULL);

    const size_t count_cords  = 100;
    const double left_boarder = (double)count_cords / -2;

    coord cords[count_cords] = {};

    for (size_t cord_num = 0; cord_num < count_cords; cord_num++) {
        double coord_x = (left_boarder + cord_num) / scale;
        GLOBAL_VAR_X = coord_x;
        double coord_y = node_solve(bin_tree, node);
        cords[cord_num] = {coord_x, coord_y};
    }

    return SUCCESS;
}


void clean_buffer() {
    int ch = 0;

    while ((ch = getchar()) != '\n' && ch != EOF) {
        continue;
    }

    return;
}

