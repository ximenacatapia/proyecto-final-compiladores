/*
   semantic.c  -- Type checking of expressions. See semantic.h for the rules.
*/

#include "semantic.h"
#include "tac.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *decimal(long long value) {
    char buffer[32];
    snprintf(buffer, sizeof buffer, "%lld", value);
    return strdup(buffer);
}

/* ======================= Building expressions ======================= */

Expr expr_literal(char *text, int is_hex, int line) {
    Expr e = { EXPR_LITERAL, TYPE_ERROR, 0, text, line, NULL };
    /* strtoll saturates on overflow, so a huge literal is still out of range */
    e.value = strtoll(text, NULL, is_hex ? 16 : 10);
    return e;
}

Expr expr_variable(const char *name, int line) {
    Expr e = { EXPR_GENERAL, var_use(name, line), 0, NULL, line, strdup(name) };
    return e;
}

Expr expr_negate(Expr e, int line) {
    /* MINUS applied to a bare literal forms a negative literal */
    if (e.kind == EXPR_LITERAL) {
        char *text = malloc(strlen(e.text) + 2);
        text[0] = '-';
        strcpy(text + 1, e.text);
        free(e.text);
        e.text = text;
        e.value = -e.value;
        e.kind = EXPR_NEG_LITERAL;
        return e;
    }

    /* Otherwise it is unary minus on an expression: only valid on int8 */
    Expr result = { EXPR_GENERAL, TYPE_INT8, 0, NULL, line, NULL };
    Type t = expr_resolve(&e, TYPE_ERROR);
    if (t == TYPE_ERROR) {
        result.type = TYPE_ERROR;
    } else if (t != TYPE_INT8) {
        semantic_error(line, "unary '-' requires an int8 operand (got %s)", type_name(t));
        result.type = TYPE_ERROR;
    }

    /* -e is computed as 0 - e */
    result.place = tac_new_temp(TYPE_INT8);
    tac_op(result.place, "0", '-', e.place);
    free(e.place);
    return result;
}

Expr expr_binary(char op, Expr left, Expr right, int line) {
    Expr result = { EXPR_GENERAL, TYPE_ERROR, 0, NULL, line, NULL };
    expr_resolve_pair(&left, &right);

    if (left.type == TYPE_ERROR || right.type == TYPE_ERROR) {
        /* already reported: no cascade */
    } else if (op == '+' || op == '-') {
        /* Arithmetic: both operands must have the same type */
        if (left.type != right.type)
            semantic_error(line, "operator '%c' requires operands of the same type (%s, %s)",
                           op, type_name(left.type), type_name(right.type));
        else
            result.type = left.type;
    } else {
        /* Bitwise (& | ^): uint8 if at least one operand is uint8 */
        result.type = (left.type == TYPE_UINT8 || right.type == TYPE_UINT8)
                      ? TYPE_UINT8 : TYPE_INT8;
    }

    /* Code is generated even after an error, but it is never printed */
    result.place = tac_new_temp(result.type);
    tac_op(result.place, left.place, op, right.place);
    free(left.place);
    free(right.place);
    return result;
}

/* ======================= Consuming expressions ======================= */

static int is_flexible(const Expr *e) {
    return e->kind == EXPR_LITERAL && e->value <= 127;
}

Type expr_resolve(Expr *e, Type context) {
    Type t = e->type;

    if (e->kind == EXPR_LITERAL) {
        if (e->value > 255) {
            semantic_error(e->line, "literal '%s' is out of 8-bit range (-128..255)", e->text);
            t = TYPE_ERROR;
        } else if (e->value >= 128) {
            t = TYPE_UINT8;
        } else {
            t = (context == TYPE_INT8 || context == TYPE_UINT8) ? context : TYPE_UINT8;
        }
    } else if (e->kind == EXPR_NEG_LITERAL) {
        if (e->value < -128) {
            semantic_error(e->line, "literal '%s' is out of 8-bit range (-128..255)", e->text);
            t = TYPE_ERROR;
        } else {
            t = TYPE_INT8;
        }
    }

    /* A literal's place is its value in decimal */
    if (e->kind != EXPR_GENERAL)
        e->place = decimal(e->value);

    /* From now on it behaves like any other typed expression */
    free(e->text);
    e->text = NULL;
    e->kind = EXPR_GENERAL;
    e->type = t;
    return t;
}

void expr_resolve_pair(Expr *left, Expr *right) {
    if (is_flexible(left) && !is_flexible(right)) {
        Type rt = expr_resolve(right, TYPE_ERROR);
        expr_resolve(left, rt);
    } else {
        Type lt = expr_resolve(left, TYPE_ERROR);
        expr_resolve(right, lt);
    }
}

/* ======================= Statements ======================= */

void check_assignment(Expr *e, Type dest, const char *name, int line) {
    /* Decided before resolving, while e is still a literal */
    int reinterpreted = dest == TYPE_INT8 && e->kind == EXPR_LITERAL
                        && e->value >= 128 && e->value <= 255;
    long long value = e->value;
    char *text = reinterpreted ? strdup(e->text) : NULL;

    Type t = expr_resolve(e, dest);

    if (reinterpreted) {
        semantic_warning(line, "literal '%s' reinterpreted as %lld in int8",
                         text, value - 256);
        free(e->place);
        e->place = decimal(value - 256);    /* the TAC shows the real value */
    }
    else if (dest == TYPE_UINT8 && t == TYPE_INT8)
        semantic_error(line, "cannot assign int8 to uint8 variable '%s'", name);
    free(text);
}

Type check_comparison(Expr *left, Expr *right, int line) {
    expr_resolve_pair(left, right);

    if (left->type == TYPE_ERROR || right->type == TYPE_ERROR)
        return TYPE_ERROR;                  /* already reported: no cascade */
    if (left->type != right->type) {
        semantic_error(line, "comparison requires operands of the same type (%s, %s)",
                       type_name(left->type), type_name(right->type));
        return TYPE_ERROR;
    }
    return left->type;
}
