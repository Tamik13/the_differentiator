#include "../include/bin_tree.h"

extern double GLOBAL_VAR_X;

// 2 funcs from read.cpp
node_s* get_G(const char* const string, size_t* const ind);
ssize_t read_to_buffer(const char* const file_name, char** buffer);

typedef node_s*(new_op_node_t)(node_s* first_node, node_s* second_node);
typedef node_s*(diff_op_t)    (node_s* node);
typedef void   (tex_dump_op_t)(node_s* node);

struct op_info {
    unsigned long  hash;
    new_op_node_t* new_op_node;
    diff_op_t*     diff_op;
    tex_dump_op_t* tex_dump;
    ssize_t        number;
};

node_s* new_node (elem_type_e type, data_elem_u value, node_s* left,  node_s* right);
node_s* copy_node(node_s*     node);
void    init_node(node_s*     node, elem_type_e type,  data_elem_u  value, node_s* left,  node_s* right);

node_s* copy_branch(node_s* node);

error_code_e create_diff_tree(bin_tree_s* bin_tree, node_s* node);
node_s*      diff            (node_s*     node);
error_code_e branch_simplify (bin_tree_s* bin_tree, node_s* node);

double branch_solve(node_s* node);
double node_solve  (bin_tree_s* bin_tree, node_s* node);
double solve_exp   (double num, double exp);

error_code_e conv_consts   (bin_tree_s* bin_tree, node_s* node);
error_code_e plus_simplify (bin_tree_s* bin_tree, node_s* node);
error_code_e minus_simplify(bin_tree_s* bin_tree, node_s* node);
error_code_e mul_simplify  (bin_tree_s* bin_tree, node_s* node);
error_code_e exp_simplify  (bin_tree_s* bin_tree, node_s* node);

bool is_const(node_s* node);

void change_to_left_son (bin_tree_s* bin_tree, node_s* node);
void change_to_right_son(bin_tree_s* bin_tree, node_s* node);

node_s* op_plus (node_s* first_node, node_s* second_node);
node_s* op_minus(node_s* first_node, node_s* second_node);
node_s* op_mul  (node_s* first_node, node_s* second_node);
node_s* op_div  (node_s* first_node, node_s* second_node);
node_s* op_sin  (node_s* first_node, node_s* second_node);
node_s* op_cos  (node_s* first_node, node_s* second_node);
node_s* op_exp  (node_s* first_node, node_s* second_node);
node_s* op_ln   (node_s* first_node, node_s* second_node);

node_s* zero_node ();
node_s* one_node  ();
node_s* m_one_node();

node_s* diff_plus (node_s* node);
node_s* diff_minus(node_s* node);
node_s* diff_mul  (node_s* node);
node_s* diff_div  (node_s* node);
node_s* diff_sin  (node_s* node);
node_s* diff_cos  (node_s* node);
node_s* diff_exp  (node_s* node);
node_s* diff_ln   (node_s* node);

error_code_e open_tex            ();
void         _tex_dump_text      (const size_t size, const char* const buffer, ...);
void         tex_dump_node       (node_s* node);
void         tex_dump_new_formula(node_s* node);
void         tex_very_smart_words();
error_code_e close_tex           ();

#define TEX_DUMP_TEXT(buffer, ...) _tex_dump_text(sizeof(buffer), buffer __VA_OPT__(,) __VA_ARGS__);

void tex_dump_const(node_s* node);
void tex_dump_var  (node_s* node);
void tex_dump_op   (node_s* node);

void tex_dump_plus (node_s* node);
void tex_dump_minus(node_s* node);
void tex_dump_mul  (node_s* node);
void tex_dump_div  (node_s* node);
void tex_dump_cos  (node_s* node);
void tex_dump_sin  (node_s* node);
void tex_dump_exp  (node_s* node);
void tex_dump_ln   (node_s* node);

ssize_t op_hash_bin_psk(unsigned long hash);
ssize_t count_nodes    (node_s*       node);

node_s* tex_explain_op(node_s* node, node_s* diff_node);
