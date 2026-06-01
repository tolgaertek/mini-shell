#ifndef PARSER_H
#define PARSER_H

#define MAX_CMD_LEN 1024
#define MAX_ARGS 64

void print_prompt();
int read_command(char *cmd_str);
void parse_command(char *cmd_str, char **args);

#endif

