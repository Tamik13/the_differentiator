#include <assert.h>
#include <math.h>
#include <string.h>

#include "../include/differentiator.h"

error_code_e op_tree_init       (      bin_tree_s*         bin_tree, char**  buffer);
error_code_e string_to_node_elem(const char*               string,   node_s* node);
ssize_t      read_to_buffer     (const char*         const file,     char**  buffer);
error_code_e op_tree_destroy    (      bin_tree_s*         bin_tree, char** buffer);

error_code_e open_menu();

ssize_t read_answer();
double  read_dot   ();
size_t  read_size_t();

error_code_e diff_solve();
error_code_e diff_in_dot_solve();

void clean_buffer();

int main() {
    SAFE_CALL( log_start(), )

    SAFE_CALL( open_menu(), )

    SAFE_CALL( log_end(), )
    return 0;
}


error_code_e op_tree_init(bin_tree_s* bin_tree, char** buffer) {
    ssize_t count_read = read_to_buffer("./src/data.txt", buffer);

    if (count_read == -1) {
        LOG_ERROR("error during read data.txt");
        return ERROR_DURING_READ;
    }

    size_t ind = 0;
    bin_tree->root = get_G(*buffer, &ind);
    bin_tree->count_nodes = count_nodes(bin_tree->root);
    bin_tree_dmp(bin_tree);

    LOG_OK("op_tree_read successfully");
    return SUCCESS;
}


error_code_e op_tree_destroy(bin_tree_s* bin_tree, char** buffer) {
    assert(bin_tree != NULL);
    assert(buffer   != NULL);

    free(*buffer);
    *buffer = NULL;

    SAFE_CALL(bin_tree_destroy(bin_tree), )

    return SUCCESS;
}


error_code_e open_menu() {

    while (true) {
        switch(read_answer()) {

            case 0:
                LOG_OK("open_menu successfully");
                return SUCCESS;

            case 1:
                diff_solve();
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


error_code_e diff_solve() {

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


void clean_buffer() {
    int ch = 0;

    while ((ch = getchar()) != '\n' && ch != EOF) {
        continue;
    }

    return;
}

