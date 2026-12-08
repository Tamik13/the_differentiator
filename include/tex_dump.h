#ifndef _TEX_DUMP_H
#define _TEX_DUMP_H

#include "../include/bin_tree.h"

error_code_e open_tex            ();
error_code_e close_tex           ();
void         tex_dump_text      (const size_t size, const char* const buffer, ...);
void         tex_dump_node       (node_s* node);
void         tex_dump_new_formula(node_s* node);
void         tex_very_smart_words();

#define TEX_DUMP_TEXT(buffer, ...) tex_dump_text(sizeof(buffer), buffer __VA_OPT__(,) __VA_ARGS__);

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

node_s* tex_explain_op(node_s* node, node_s* diff_node);

void tex_dump_plot(bin_tree_s* tree, node_s* node, const char* const png_plot_name, double scale);
void make_plot_data(bin_tree_s* tree, node_s* node, double scale);


#endif
