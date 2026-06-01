#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "parser.h"

void print_prompt() {
    printf("mini-shell> ");
    // Çıktı tamponunu (buffer) hemen ekrana basması için fflush kullanıyoruz
    fflush(stdout); 
}

int read_command(char *cmd_str) {
    // EOF (Ctrl+D) sinyali gelirse veya hata olursa 0 döndür
    if (fgets(cmd_str, MAX_CMD_LEN, stdin) == NULL) {
        return 0; 
    }
    // Enter tuşuna basıldığında eklenen '\n' karakterini temizliyoruz
    cmd_str[strcspn(cmd_str, "\n")] = 0;
    return 1;
}

void parse_command(char *cmd_str, char **args) {
    int i = 0;
    // Komutu boşluk, tab ve newline karakterlerine göre bölüyoruz
    char *token = strtok(cmd_str, " \t\r\n\a");
    while (token != NULL) {
        args[i] = token;
        i++;
        token = strtok(NULL, " \t\r\n\a");
    }
    args[i] = NULL; // execvp için dizinin sonu zorunlu olarak NULL olmalı!
}

