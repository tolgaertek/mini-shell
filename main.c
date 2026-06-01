#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include "parser.h"
#include "execute.h"
#include "logger.h"

void sigchld_handler(int sig) {
    (void)sig; 
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int main() {
    char cmd_str[MAX_CMD_LEN];
    char original_cmd[MAX_CMD_LEN];
    char *args[MAX_ARGS];

    signal(SIGCHLD, sigchld_handler);
    init_logger(); // Thread ve Loglama basliyor

    printf("Sistem Programlama: Mini Shell Baslatildi.\n");

    while (1) {
        print_prompt();

        if (!read_command(cmd_str)) {
            printf("\nCikis yapiliyor...\n");
            break;
        }

        if (strlen(cmd_str) == 0) continue;

        strcpy(original_cmd, cmd_str); 
        parse_command(cmd_str, args);

        if (args[0] != NULL) {
            add_to_history(original_cmd); 
            
            if (execute_builtin(args)) {
                continue; 
            }

            int pipe_idx = -1;
            for (int i = 0; args[i] != NULL; i++) {
                if (strcmp(args[i], "|") == 0) {
                    pipe_idx = i;
                    break;
                }
            }

            if (pipe_idx != -1) {
                args[pipe_idx] = NULL; 
                execute_piped_command(args, &args[pipe_idx + 1]);
            } else {
                execute_system_command(args);
            }
        }
    }
    stop_logger(); // Thread temiz sekilde kapatiliyor
    return 0;
}

