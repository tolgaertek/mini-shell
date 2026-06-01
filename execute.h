#ifndef EXECUTE_H
#define EXECUTE_H

#define HISTORY_MAX_SIZE 10

void add_to_history(char *cmd_str);
void print_history();
int execute_builtin(char **args);
void execute_system_command(char **args);
void execute_piped_command(char **args1, char **args2);
#endif
