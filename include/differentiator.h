#ifndef _DIFFERENTIATOR_H
#define _DIFFERENTIATOR_H

#include "../include/bin_tree.h"

// 2 funcs from read.cpp
node_s* get_op_tree   (const char* const string, size_t* const ind);
ssize_t read_to_buffer(const char* const file_name, char** buffer);

typedef node_s*(new_op_node_t)(node_s* first_node, node_s* second_node);
typedef node_s*(diff_op_t)    (node_s* node, bool write_tex);
typedef void   (tex_dump_op_t)(node_s* node);

struct op_info {
    new_op_node_t* new_op_node;
    diff_op_t*     diff_op;
    tex_dump_op_t* tex_dump;
};

extern double GLOBAL_VAR_X;
extern const  op_info op_info_arr[];

error_code_e op_tree_init(bin_tree_s* bin_tree, char**      buffer);
node_s*      new_node    (elem_type_e type,     data_elem_u value, node_s* left,  node_s* right);
node_s*      copy_node   (node_s*     node);
void         init_node   (node_s*     node,     elem_type_e type,  data_elem_u  value, node_s* left,  node_s* right);

node_s* branch_cpy(node_s* node);

error_code_e create_diff_tree(bin_tree_s* bin_tree, node_s* node, bool write_tex);
node_s*      diff            (node_s* node, bool write_tex);

error_code_e diff_n_times(bin_tree_s* op_tree, size_t order, char* buffer, bool write_tex);
node_s*      taylor_solve(node_s* node, size_t order);

error_code_e branch_simplify(bin_tree_s* bin_tree, node_s* node);
error_code_e branch_destroy (bin_tree_s* bin_tree, node_s* node);

double node_solve(node_s* node);
double solve_exp (double num, double exp);

error_code_e conv_consts   (bin_tree_s* bin_tree, node_s* node);
error_code_e plus_simplify (bin_tree_s* bin_tree, node_s* node);
error_code_e minus_simplify(bin_tree_s* bin_tree, node_s* node);
error_code_e mul_simplify  (bin_tree_s* bin_tree, node_s* node);
error_code_e exp_simplify  (bin_tree_s* bin_tree, node_s* node);

bool is_const(node_s* node);

void change_to_left_son (bin_tree_s* bin_tree, node_s* node);
void change_to_right_son(bin_tree_s* bin_tree, node_s* node);

node_s* op_pl (node_s* first_node, node_s* second_node);
node_s* op_min(node_s* first_node, node_s* second_node);
node_s* op_mul(node_s* first_node, node_s* second_node);
node_s* op_div(node_s* first_node, node_s* second_node);
node_s* op_sin(node_s* first_node, node_s* second_node);
node_s* op_cos(node_s* first_node, node_s* second_node);
node_s* op_exp(node_s* first_node, node_s* second_node);
node_s* op_ln (node_s* first_node, node_s* second_node);

node_s* const_node();
node_s* zero_node ();
node_s* one_node  ();
node_s* m_one_node();

node_s* var_x_node();

node_s* diff_pl (node_s* node, bool write_tex);
node_s* diff_min(node_s* node, bool write_tex);
node_s* diff_mul(node_s* node, bool write_tex);
node_s* diff_div(node_s* node, bool write_tex);
node_s* diff_sin(node_s* node, bool write_tex);
node_s* diff_cos(node_s* node, bool write_tex);
node_s* diff_exp(node_s* node, bool write_tex);
node_s* diff_ln (node_s* node, bool write_tex);

bool is_rson_one (node_s* node);
bool is_lson_one (node_s* node);
bool is_rson_zero(node_s* node);
bool is_lson_zero(node_s* node);

ssize_t count_nodes(node_s* node);

#endif
