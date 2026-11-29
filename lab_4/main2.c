#include "contract.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <dlfcn.h>

typedef float (*pi_func)(int k);
typedef char* (*convert_func)(int x);

pi_func pi_ptr = NULL;
convert_func convert_ptr = NULL;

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

void *load_library(const char *path){
    void *library = dlopen(path, RTLD_NOW);

    if (library == NULL){
        print_text(dlerror());
        print_text("\n");
        return NULL;
    }

    pi_func new_pi = dlsym(library, "pi");
    convert_func new_convert = dlsym(library, "convert");

    if (new_pi == NULL || new_convert == NULL){
        print_text("Ошибка получения адресов функций\n");
        dlclose(library);
        return NULL;
    }

    pi_ptr = new_pi;
    convert_ptr = new_convert;

    return library;
}

void print_menu(){
    print_text(
        "Введите команду:\n"
        "0 - переключение библиотек\n"
        "1 arg - вычисление числа pi\n"
        "2 arg - перевод числа в другую систему счисления\n"
    );
}

int main(){
    char buffer[64];
    char result[64];
    int command;
    int x;
    int cur_lib = 1;
    ssize_t n;

    void *library = load_library("./lib1.so");

    if (library == NULL){
        return 1;
    }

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

        int count = sscanf(buffer, "%d %d", &command, &x);

        if (count < 1 || command < 0 || command > 2){
            print_text("Некорректная команда\n");
            continue;
        }

        if (command != 0 && count != 2){
            print_text("Нет аргумента\n");
            continue;
        }

        if (command == 0 && count != 1){
            print_text("Лишний аргумент\n");
            continue;
        }

        switch(command){
            case 0:{
                if (cur_lib == 1){
                    cur_lib = 2;
                    dlclose(library);
                    library = load_library("./lib2.so");
                }else{
                    cur_lib = 1;
                    dlclose(library);
                    library = load_library("./lib1.so");
                }

                if (library == NULL){
                    return 1;
                }

                print_text("Библиотека переключена\n");
                break;
            }
            case 1:{
                float res = pi_ptr(x);
                snprintf(result, sizeof(result), "%.6f\n", res);
                print_text(result);
                break;
            }
            case 2:{
                char *ans = convert_ptr(x);

                if (ans != NULL){
                    print_text(ans);
                    print_text("\n");
                    free(ans);
                }
                break;
            }
        }
    }

    dlclose(library);
    return 0;
}
