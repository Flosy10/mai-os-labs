#include "contract.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

int str_len(const char *str){
    int len = 0;
    while (str[len] != '\0'){
        len ++;
    }
    return len;
}

void print_text(const char *str){
    write(1, str, str_len(str));
}

void print_menu(){
    print_text(
        "Введите команду:\n"
        "1 arg - вычисление числа pi\n"
        "2 arg - перевод числа в другую систему счисления\n"
    );
}

int main(){
    char buffer[64];
    char result[64];
    int command;
    int x;
    ssize_t n;

    while (1){
        print_menu();
        n = read(0, buffer, sizeof(buffer) - 1);
        if (n == 0){
            break;
        }
        if (n == -1){
            print_text("Ошибка чтения\n");
            break;
        }

        buffer[n] = '\0';

        if (sscanf(buffer, "%d %d", &command, &x) != 2){
            print_text("Некорректный ввод\n");
            continue;
        }

        switch(command){
            case 1:{
                float res = pi(x);
                snprintf(result, sizeof(result), "%.6f\n", res);
                print_text(result);
                break;
            }
            case 2:{
                char *ans = convert(x);
                if (ans != NULL){
                    print_text(ans);
                    print_text("\n");
                    free(ans);
                }
                break;
            }
            default:{
                print_text("Такой команды не существует\n");
                break;
            }
        }
    }
    return 0;
}
