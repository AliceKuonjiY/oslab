#ifndef CREPL_H
#define CREPL_H

int compile_function(const char *name);
void *load_function(const char *name);
int compile_and_load_function(const char *function_def);
int evaluate_expression(const char *expression, int *result);
void main_loop();

#endif // CREPL_H
