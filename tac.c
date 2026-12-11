/*
   tac.c  -- Three-address code generation. See tac.h for the format.
*/

#include "tac.h"

#include <stdlib.h>
#include <string.h>

/* An instruction is either "target = text" (target != NULL) or a whole line
   in text (labels, goto, if). */
typedef struct {
    char *target;
    char *text;
    int is_label;
} Instruction;

static Instruction *code = NULL;
static int code_count = 0, code_capacity = 0;

static Type *temp_types = NULL;     /* temp_types[i] is the type of %t(i+1) */
static int temp_count = 0, temp_capacity = 0;

static char *format(const char *fmt, const char *a, const char *b, const char *c) {
    int n = snprintf(NULL, 0, fmt, a, b, c);
    char *s = malloc(n + 1);
    snprintf(s, n + 1, fmt, a, b, c);
    return s;
}

static void emit(char *target, char *text, int is_label) {
    if (code_count == code_capacity) {
        code_capacity = code_capacity ? 2 * code_capacity : 64;
        code = realloc(code, code_capacity * sizeof *code);
    }
    code[code_count++] = (Instruction){ target, text, is_label };
}

char *tac_new_temp(Type type) {
    if (temp_count == temp_capacity) {
        temp_capacity = temp_capacity ? 2 * temp_capacity : 16;
        temp_types = realloc(temp_types, temp_capacity * sizeof *temp_types);
    }
    temp_types[temp_count++] = type;
    char number[16];
    snprintf(number, sizeof number, "%d", temp_count);
    return format("%%t%s", number, "", "");
}

void tac_op(const char *dest, const char *left, char op, const char *right) {
    char op_text[2] = { op, '\0' };
    emit(strdup(dest), format("%s %s %s", left, op_text, right), 0);
}

void tac_assign(const char *dest, const char *src) {
    /* If src is the newest temporary and the previous instruction computes
       it, that instruction writes straight into dest and the temporary is
       dropped */
    char newest[16];
    snprintf(newest, sizeof newest, "%%t%d", temp_count);
    Instruction *last = code_count > 0 ? &code[code_count - 1] : NULL;

    if (temp_count > 0 && strcmp(src, newest) == 0 && last != NULL
            && last->target != NULL && strcmp(last->target, src) == 0) {
        free(last->target);
        last->target = strdup(dest);
        temp_count--;
        return;
    }
    emit(strdup(dest), strdup(src), 0);
}

void tac_label(const char *name) {
    emit(NULL, format("%s:", name, "", ""), 1);
}

void tac_goto(const char *label) {
    emit(NULL, format("goto %s", label, "", ""), 0);
}

void tac_if(const char *condition, const char *label) {
    emit(NULL, format("if %s goto %s", condition, label, ""), 0);
}

char *tac_condition(const char *left, const char *relop, const char *right, Type type) {
    const char *suffix = "";
    int order = strcmp(relop, "==") != 0 && strcmp(relop, "!=") != 0;
    if (order && type == TYPE_INT8)
        suffix = "s";
    else if (order && type == TYPE_UINT8)
        suffix = "u";

    char rel[8];
    snprintf(rel, sizeof rel, "%s%s", relop, suffix);
    return format("%s %s %s", left, rel, right);
}

/* ======================= Output ======================= */

static void print_variable(const char *name, Type type, void *out) {
    fprintf((FILE *)out, "%-5s %s\n", type_name(type), name);
}

void tac_print(FILE *out) {
    fprintf(out, "// variables\n");
    var_foreach(print_variable, out);
    if (temp_count > 0) {
        fprintf(out, "// temporaries\n");
        for (int i = 0; i < temp_count; i++)
            fprintf(out, "%-5s %%t%d\n", type_name(temp_types[i]), i + 1);
    }
    fputc('\n', out);

    for (int i = 0; i < code_count; i++) {
        if (code[i].is_label)
            fprintf(out, "%s\n", code[i].text);
        else if (code[i].target != NULL)
            fprintf(out, "    %s = %s\n", code[i].target, code[i].text);
        else
            fprintf(out, "    %s\n", code[i].text);
    }
}

void tac_free(void) {
    for (int i = 0; i < code_count; i++) {
        free(code[i].target);
        free(code[i].text);
    }
    free(code);
    free(temp_types);
    code = NULL;
    temp_types = NULL;
    code_count = code_capacity = temp_count = temp_capacity = 0;
}
