#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <math.h> // ssa
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>

#include "../include/differentiator.h"

node_s* get_G(const char* const string, size_t* const ind);
node_s* get_E(const char* const string, size_t* const ind);
node_s* get_T(const char* const string, size_t* const ind);
node_s* get_S(const char* const string, size_t* const ind);
node_s* get_D(const char* const string, size_t* const ind);
node_s* get_P(const char* const string, size_t* const ind);
node_s* get_V(const char* const string, size_t* const ind);
node_s* get_N(const char* const string, size_t* const ind);

void    next_symbol   (const char* const string,    size_t* const ind);


node_s* get_G(const char* const string, size_t* const ind) {
    node_s* val = get_E(string, ind);

    assert(string[*ind] == '$');
    next_symbol(string, ind);

    return val;
}


node_s* get_E(const char* const string, size_t* const ind) {
    node_s* val = get_T(string, ind);

    while (string[*ind] == '+' || string[*ind] == '-') {

        if (string[*ind] == '+') {
            next_symbol(string, ind);
            val = op_plus(val, get_T(string, ind));

        } else {
            next_symbol(string, ind);
            val = op_minus(val, get_T(string, ind));
        }
    }

    return val;
}


node_s* get_T(const char* const string, size_t* const ind) {
    node_s* val = get_S(string, ind);

    while (string[*ind] == '*' || string[*ind] == '/') {

        if (string[*ind] == '*') {
            next_symbol(string, ind);
            val = op_mul(val, get_S(string, ind));

        } else {
            next_symbol(string, ind);
            val = op_div(val, get_S(string, ind));
        }
    }

    return val;
}


node_s* get_S(const char* const string, size_t* const ind) {
    int is_sin = strncmp(&string[*ind], "sin", sizeof("sin") - 1);
    int is_cos = strncmp(&string[*ind], "cos", sizeof("cos") - 1);
    int is_ln  = strncmp(&string[*ind], "ln",  sizeof("ln")  - 1);


    if (is_sin == 0) {
        *ind += 3;
        return op_sin((get_D(string, ind)), NULL);
    }

    if (is_cos == 0) {
        *ind += 3;
        return op_cos(get_D(string, ind), NULL);
    }

    if (is_ln == 0) {
        *ind += 2;
        return op_ln(get_D(string, ind), NULL);
    }

    return get_D(string, ind);
}


node_s* get_D(const char* const string, size_t* const ind) {
    node_s* val = get_P(string, ind);

    if (string[*ind] == '^') {
        next_symbol(string, ind);
        val = op_exp(val, get_D(string, ind));
    }

    return val;
}


node_s* get_P(const char* const string, size_t* const ind) {

    if (string[*ind] == '(') {
        next_symbol(string, ind);
        node_s* val = get_E(string, ind);
        assert(string[*ind] == ')');
        next_symbol(string, ind);
        return val;

    } else {
        return get_V(string, ind);
    }
}

node_s* get_V(const char* const string, size_t* const ind) {
    if ('0' <= string[*ind] && string[*ind] <= '9') {
        return get_N(string, ind);
    }

    size_t ind_copy = *ind;

    while (isalnum(string[ind_copy])) {
        ind_copy++;
    }

    assert(*ind < ind_copy);

    data_elem_u var_name = {};
    var_name.var = strndup(string + *ind, ind_copy - *ind);

    *ind = ind_copy;

    if (isspace(string[*ind])) {
        next_symbol(string, ind);
    }

    return new_node(TYPE_VAR, var_name, NULL, NULL);
}


node_s* get_N(const char* const string, size_t* const ind) {
    data_elem_u val = {};
    val.konst = 0;

    while ('0' <= string[*ind] && string[*ind] <= '9') {
        val.konst = val.konst * 10 + string[*ind] - '0';
        next_symbol(string, ind);
    }

    return new_node(TYPE_CONST, val, NULL, NULL);
}


void next_symbol(const char* const string, size_t* ind) {
    assert(ind != NULL);

    (*ind)++;
    while (isspace(string[*ind])) {
        (*ind)++;
    }

    return;
}


ssize_t read_to_buffer(const char* const file_name, char** buffer) {
    assert(file_name != NULL);

    size_t  size = 0;
    ssize_t count_read = -1;
    SAFE_CALL( stat_get_size(file_name, &size), )

    *buffer = (char*)calloc(size, sizeof(char));
    if (buffer == NULL) {
        LOG_ERROR("error during buffer allocation");
        return ALLOCATION_ERROR;
    }

    int file = open(file_name, O_RDONLY);

    if (file == -1) {
        free(*buffer);
        LOG_ERROR("cant open data_base");
        return -1;
    }

    if ((count_read = read(file, *buffer, size - 1)) == -1) {
        LOG_ERROR("cant read data_base");
        return -1;
    }

    if (count_read <= 0 && (size_t)count_read > size) {
        LOG_ERROR("count_read > size or count_read <= 0");
        close(file);
        return -1;
    }

    if (close(file) == -1) {
        LOG_ERROR("error during close data_base");
        return ERROR_DURING_CLOSE;
    }

    return count_read;
}


