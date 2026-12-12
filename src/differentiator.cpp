#include <assert.h>
#include <string.h>
#include <math.h>

#include "../include/differentiator.h"
#include "../include/tex_dump.h"

double GLOBAL_VAR_X = 0;

double factorial(unsigned long value);

const op_info op_info_arr[] = \
       {{op_mul,    diff_mul,   tex_dump_mul},
        {op_pl,     diff_pl,    tex_dump_plus},
        {op_min,    diff_min,   tex_dump_minus},
        {op_div,    diff_div,   tex_dump_div},
        {op_exp,    diff_exp,   tex_dump_exp},
        {op_ln,     diff_ln,    tex_dump_ln},
        {op_cos,    diff_cos,   tex_dump_cos},
        {op_sin,    diff_sin,   tex_dump_sin}};
    //  new_op_node diff_op     tex_dump

error_code_e op_tree_init(bin_tree_s* bin_tree, char** buffer) {
    ssize_t count_read = read_to_buffer("./expression.txt", buffer);

    if (count_read == -1) {
        LOG_ERROR("error during read data.txt");
        return ERROR_DURING_READ;
    }

    size_t ind = 0;
    bin_tree->root = get_op_tree(*buffer, &ind);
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


error_code_e create_diff_tree(bin_tree_s* bin_tree, node_s* node, bool write_tex) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    SAFE_CALL( bin_tree_assign(bin_tree), )
    bin_tree->root = diff(node, write_tex);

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

    switch (type) {
        case TYPE_OP:
            node->data.op = value.op;
            break;

        case TYPE_CONST:
            node->data.konst = value.konst;
            break;

        case TYPE_VAR:
            node->data.var = value.var;
            break;

        case NAT:
        default:
            LOG_ERROR("Incorrect switch");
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


node_s* branch_cpy(node_s* node) {

    if (node == NULL) {
        return NULL;
    }

    node_s* node_copy = copy_node  (node);
    node_copy->left   = branch_cpy(node->left);
    node_copy->right  = branch_cpy(node->right);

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


error_code_e branch_destroy (bin_tree_s* bin_tree, node_s* node) {
    assert(node     != NULL);
    assert(bin_tree != NULL);

    if (node->left  != NULL) branch_destroy(bin_tree, node->left);
    if (node->right != NULL) branch_destroy(bin_tree, node->right);

    bin_tree_del_node(bin_tree, &node);

    return SUCCESS;
}


double node_solve(node_s* node) {
    assert(node        != NULL);

    if (node->type == TYPE_CONST) {
        return node->data.konst;
    }

    if (node->type == TYPE_VAR) {
        return GLOBAL_VAR_X;
    }

    switch (node->data.op) {
            case OP_PLUS:
                return node_solve(node->left) + node_solve(node->right);

            case OP_MINUS:
                return node_solve(node->left) - node_solve(node->right);

            case OP_MUL:
                return node_solve(node->left) * node_solve(node->right);

            case OP_DIV: {
                double rhs = node_solve(node->right);

                if (rhs == 0) return NAN;

                return node_solve(node->left) / rhs;
            }

            case OP_SIN:
                return sin(node_solve(node->left));

            case OP_COS:
                return cos(node_solve(node->left));

            case OP_LN:
                return log(node_solve(node->left));

            case OP_EXP:
                return solve_exp(node_solve(node->left), node_solve(node->right));

            default:
                LOG_ERROR("Incorrect param");
        }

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
        new_data.konst = node_solve(node);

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

    if (is_lson_zero(node) && is_const(node->left)) {
        change_to_right_son(bin_tree, node);

    } else if (is_rson_zero(node) && is_const(node->right)){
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

    if (is_lson_zero(node) && is_const(node->left)) {
        change_to_right_son(bin_tree, node);

    } else if (is_rson_zero(node) && is_const(node->right)) {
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

    if ((is_lson_zero(node) && is_const(node->left)) ||
        (is_rson_zero(node) && is_const(node->right))) { // TODO DSL для условий

        bin_tree_del_node(bin_tree, &node->left);
        bin_tree_del_node(bin_tree, &node->right);

        init_node(node, TYPE_CONST, {.konst = 0}, NULL, NULL);

    } else if (is_lson_one(node) && is_const(node->left)) {
        change_to_right_son(bin_tree, node);

    } else if (is_rson_one(node) && is_const(node->right)) {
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

    if ((is_lson_one(node)  && is_const(node->left)) ||
        (is_rson_one(node)  && is_const(node->right)) ||
        (is_lson_zero(node) && is_const(node->left))) {

        change_to_left_son(bin_tree, node);

    } else if (is_rson_zero(node) && is_const(node->right)) {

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
    assert(node != NULL);
    return node->type == TYPE_CONST;
}


bool is_brunch_const(node_s* node) {
    assert(node != NULL);
    if (node == NULL) {
        return false;

    } else if (node->type == TYPE_VAR) {
        return false;

    } else if (node->type == TYPE_CONST) {
        return true;

    } else {
        return is_brunch_const(node->left) && is_brunch_const(node->right);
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


node_s* const_node(double value) {
    return new_node(TYPE_CONST, {.konst = value}, NULL, NULL);
}


node_s* zero_node() {
    return const_node(0);
}


node_s* one_node() {
    return const_node(1);
}


node_s* m_one_node() {
    return const_node(-1);
}

node_s* var_x_node()  {
    return new_node(TYPE_VAR, {.var = "x"}, NULL, NULL);
}


node_s* op_pl(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_PLUS}, first_node, second_node);
}


node_s* op_min(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_MINUS}, first_node, second_node);
}


node_s* op_mul(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_MUL}, first_node, second_node);
}


node_s* op_div(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_DIV}, branch_cpy(first_node), branch_cpy(second_node));
}


node_s* op_sin(node_s* first_node, node_s* second_node) {
    second_node = NULL;
    return new_node(TYPE_OP, {.op = OP_SIN}, first_node, second_node);
}


node_s* op_cos(node_s* first_node, node_s* second_node) {
    second_node = NULL;
    return new_node(TYPE_OP, {.op = OP_COS}, first_node, second_node);
}


node_s* op_exp(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_EXP}, first_node, second_node);
}


node_s* op_ln(node_s* first_node, node_s* second_node) {
    return new_node(TYPE_OP, {.op = OP_LN}, first_node, second_node);
}


node_s* diff(node_s* node, bool write_tex) {
    assert(node != NULL);

    switch (node->type) {

        case TYPE_CONST:
            return zero_node();

        case TYPE_VAR:
            return one_node();

        case TYPE_OP:
            return op_info_arr[node->data.op].diff_op(node, write_tex);

        case NAT:
        default:
            LOG_ERROR("Incorrect param");
            return NULL;
    }

    LOG_ERROR("Incorrect param");
    return NULL;
}


error_code_e diff_n_times(bin_tree_s* op_tree, size_t order, char* buffer, bool write_tex) {

    for (size_t ind = 0; ind < order; ind++) {
        bin_tree_s diff_tree = {};
        SAFE_CALL( create_diff_tree(&diff_tree, op_tree->root, write_tex), op_tree_destroy(op_tree, &buffer));

        SAFE_CALL( branch_simplify(&diff_tree, diff_tree.root), op_tree_destroy(op_tree, &buffer); bin_tree_destroy(&diff_tree))

        if (!write_tex) {
            tex_very_smart_words();
            tex_dump_new_formula(diff_tree.root);
        }

        bin_tree_destroy( op_tree);
        *op_tree = diff_tree;
        bin_tree_dmp(op_tree);
    }

    return SUCCESS;
}


node_s* taylor_solve(node_s* node, size_t order) {
    assert(node != NULL);

    node_s* taylor_root = op_pl(const_node(node_solve(node)), zero_node());

    if (isnan(taylor_root->left->data.konst)) {
        LOG_ERROR("cant solve node");
    }

    node_s** tmp_node  = &taylor_root;

    bin_tree_s diff_tree = {};
    create_diff_tree(&diff_tree, node, false);

    for (size_t ind = 1; ind < order; ind++) {
        tmp_node = &(*tmp_node)->right;
        del_node(tmp_node);
        (*tmp_node) = op_pl(
                            op_div(
                                    op_mul(
                                          const_node(node_solve(diff_tree.root)),
                                          op_exp(
                                                 var_x_node(),
                                                 const_node(ind))),
                                    const_node(factorial(ind))),
                            zero_node());

        bin_tree_s new_diff_tree = {};
        create_diff_tree(&new_diff_tree, diff_tree.root, false);
        branch_simplify(&new_diff_tree, new_diff_tree.root);

        bin_tree_destroy(&diff_tree);
        diff_tree = new_diff_tree;
    }

    bin_tree_destroy(&diff_tree);
    return taylor_root;
}


node_s* diff_pl(node_s* node, bool write_tex) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_node = op_pl(diff(node->left, write_tex), diff(node->right, write_tex));

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_min(node_s* node, bool write_tex) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_node = op_min(diff(node->left, write_tex), diff(node->right, write_tex));

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_mul(node_s* node, bool write_tex) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_left  = diff(node->left, write_tex);
    node_s* diff_right = diff(node->right, write_tex);
    node_s* copy_left  = branch_cpy(node->left);
    node_s* copy_right = branch_cpy(node->right);

    node_s* diff_node = op_pl(op_mul(diff_left, copy_right), op_mul(diff_right, copy_left)); // TODO branch simplify

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_div(node_s* node, bool write_tex) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    node_s* diff_left  = diff(node->left, write_tex);
    node_s* diff_right = diff(node->right, write_tex);
    node_s* copy_left  = branch_cpy(node->left);
    node_s* copy_right = branch_cpy(node->right);

    node_s* diff_node = op_div(op_min(op_mul(diff_left, copy_right), op_mul(copy_left, diff_right)),
                                op_mul(copy_right, copy_right));

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_sin(node_s* node, bool write_tex) {
    assert(node != NULL);
    assert(node->left  != NULL);

    node_s* diff_node = op_mul(op_cos(branch_cpy(node->left), NULL), diff(node->left, write_tex));

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_cos(node_s* node, bool write_tex) {
    assert(node != NULL);
    assert(node->left  != NULL);

    node_s* diff_node = op_mul(diff(node->left, write_tex),
                              op_mul(m_one_node(), op_sin(branch_cpy(node->left), NULL)));

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_exp(node_s* node, bool write_tex) {
    assert(node        != NULL);
    assert(node->left  != NULL);
    assert(node->right != NULL);

    bool is_left_const  = is_brunch_const(node->left);
    bool is_right_const = is_brunch_const(node->right);

    node_s* diff_node = NULL;

    if (is_left_const && is_right_const) {

        return zero_node();

    } else if (!is_left_const && is_right_const) {

        diff_node = op_mul(op_mul(branch_cpy(node->right), op_exp(branch_cpy(node->left),
                        op_min(branch_cpy(node->right), one_node()))), diff(node->left, write_tex));

    } else if (is_left_const && !is_right_const) {

        diff_node = op_mul(op_mul(branch_cpy(node), op_ln(node->left, NULL)), diff(node->right, write_tex));

    } else { // TODO разбить на строчки

        diff_node = op_mul(branch_cpy(node), op_pl(
                op_mul(
                    diff(node->right, write_tex), op_ln(branch_cpy(node->left), NULL)),
                    op_mul(diff(node->left, write_tex), op_div(
                        branch_cpy(branch_cpy(node->right)),
                        branch_cpy(node->left))
                        )
                ));
        // (f^g)' = f^g(g'*lnf + f'*g/f)
    }

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


node_s* diff_ln(node_s* node, bool write_tex) {
    assert(node       != NULL);
    assert(node->left != NULL);

    node_s* diff_node = op_mul(op_div(one_node(), branch_cpy(node->left)), diff(node->left, write_tex));

    if (!write_tex) {
        return diff_node;
    }

    tex_very_smart_words();
    return tex_explain_op(node, diff_node);
}


bool is_rson_one(node_s* node) {
    assert(node != NULL);

    return node->right->data.konst == 1;
}


bool is_lson_one(node_s* node) {
    assert(node != NULL);

    return node->left->data.konst == 1;
}


bool is_rson_zero(node_s* node) {
    assert(node != NULL);

    return node->right->data.konst == 0;
}


bool is_lson_zero(node_s* node) {
    assert(node != NULL);

    return node->left->data.konst == 0;
}


ssize_t count_nodes(node_s* node) {
    if (node == NULL) {
        return 0;
    }

    return count_nodes(node->left) + count_nodes(node->right) + 1;
}


double factorial(unsigned long value) {
    double ans = 1;

    for (unsigned long long x = 1; x <= value; x++) {
        ans *= x;
    }

    return ans;
}


