/* A BrainFxxk interpreter */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    size_t size;
    char *head;
    char *ptr;
} mem;

/* build_jump_table: jump[i] is the matching bracket of inst[i] */
static size_t *build_jump_table(const char *inst, size_t len) {
    size_t *jump = (size_t*)calloc(len, sizeof(size_t));
    size_t *stack = (size_t*)malloc(len * sizeof(size_t));
    size_t top = 0;

    for (size_t i = 0; i < len; i++) {
        if (inst[i] == '[') {
            stack[top++] = i;
        } else if (inst[i] == ']') {
            size_t open = stack[--top];
            jump[open] = i;
            jump[i] = open;
        }
    }

    free(stack);
    return jump;
}

/* bfi: execute a inst on target */
int exec(const char *inst, mem *target) {
    size_t len = strlen(inst);
    size_t *jump = build_jump_table(inst, len);

    for (size_t pc = 0; pc < len; pc++) {
        switch (inst[pc]) {
        case '+':
            (*target->ptr)++;
            break;
        case '-':
            (*target->ptr)--;
            break;
        case '>':
            (target->ptr)++;
            break;
        case '<':
            (target->ptr)--;
            break;
        case '.':
            putchar((int)*target->ptr);
            break;
        case ',':
            *target->ptr = (char)getchar();
            break;
        case '[':
            if (*target->ptr == 0) pc = jump[pc];
            break;
        case ']':
            if (*target->ptr != 0) pc = jump[pc];
            break;
        default:
            break;
        }
    }

    free(jump);
    return 0;
}

int main() {
    char m_head[100] = {0};   /* BF 语义要求纸带初始全为 0 */
    mem m = {
        .head = m_head,
        .ptr = m_head,
        .size = 100,
    };
    exec("++++++++++[>+++++++>++++++++++>+++<<<-]>++.>+.+++++++..+++.>++.<<+++++++++++++++.>.+++.------.--------.>+.", &m);
    return 0;
}

