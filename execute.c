#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include "execute.h"
#include "logger.h"

char *history[HISTORY_MAX_SIZE];
int history_count = 0;

void add_to_history(char *cmd_str) {
    char *cmd_copy = strdup(cmd_str); 
    if (cmd_copy == NULL) {
        perror("mini-shell bellek hatasi");
        return;
    }

    if (history_count < HISTORY_MAX_SIZE) {
        history[history_count] = cmd_copy;
        history_count++;
    } else {
        free(history[0]);
        for (int i = 1; i < HISTORY_MAX_SIZE; i++) {
            history[i - 1] = history[i];
        }
        history[HISTORY_MAX_SIZE - 1] = cmd_copy;
    }
}

void print_history() {
    for (int i = 0; i < history_count; i++) {
        printf("%d: %s\n", i + 1, history[i]);
    }
}

int execute_builtin(char **args) {
    if (args[0] == NULL) return 0;

    if (strcmp(args[0], "exit") == 0) {
        printf("mini-shell kapatiliyor...\n");
        exit(0);
    }

    if (strcmp(args[0], "cd") == 0) {
        if (args[1] == NULL) {
            fprintf(stderr, "mini-shell: 'cd' komutu icin arguman bekleniyor\n");
        } else {
            if (chdir(args[1]) != 0) {
                perror("mini-shell cd hatasi"); 
            }
        }
        return 1; 
    }

    if (strcmp(args[0], "history") == 0) {
        print_history();
        return 1; 
    }

    return 0; 
}

void execute_system_command(char **args) {
    int bg = 0;
    int i = 0;

    while (args[i] != NULL) {
        i++;
    }
    if (i > 0 && strcmp(args[i-1], "&") == 0) {
        bg = 1;
        args[i-1] = NULL; 
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("mini-shell fork hatasi");
    } else if (pid == 0) {
        if (execvp(args[0], args) == -1) {
            perror("mini-shell komut hatasi"); 
            exit(EXIT_FAILURE);
        }
    } else {
        if (!bg) {
            struct timeval start, end;
            gettimeofday(&start, NULL); 

            int status;
            waitpid(pid, &status, 0);

            gettimeofday(&end, NULL); 
            
            long seconds = end.tv_sec - start.tv_sec;
            long microseconds = end.tv_usec - start.tv_usec;
            double elapsed = seconds + microseconds * 1e-6;

            char log_msg[256];
            snprintf(log_msg, sizeof(log_msg), "INFO: Komut '%s' calistirildi | PID: %d | Islem Suresi: %.4f sn", args[0], pid, elapsed);
            add_log(log_msg); 

        } else {
            printf("[Arka plan sureci baslatildi] PID: %d\n", pid);
            char log_msg[256];
            snprintf(log_msg, sizeof(log_msg), "INFO: Arka plan komutu '%s' baslatildi | PID: %d", args[0], pid);
            add_log(log_msg);
        }
    }
}

void execute_piped_command(char **args1, char **args2) {
    int pipefd[2]; 
    pid_t p1, p2;

    if (pipe(pipefd) < 0) {
        perror("mini-shell pipe hatasi");
        return;
    }

    p1 = fork();
    if (p1 < 0) return;

    if (p1 == 0) {
        close(pipefd[0]); 
        dup2(pipefd[1], STDOUT_FILENO); 
        close(pipefd[1]);

        if (execvp(args1[0], args1) == -1) {
            perror("mini-shell pipe komut 1 hatasi");
            exit(EXIT_FAILURE);
        }
    }

    p2 = fork();
    if (p2 < 0) return;

    if (p2 == 0) {
        close(pipefd[1]); 
        dup2(pipefd[0], STDIN_FILENO); 
        close(pipefd[0]);

        if (execvp(args2[0], args2) == -1) {
            perror("mini-shell pipe komut 2 hatasi");
            exit(EXIT_FAILURE);
        }
    }

    close(pipefd[0]); 
    close(pipefd[1]); 
    waitpid(p1, NULL, 0); 
    waitpid(p2, NULL, 0);
}

