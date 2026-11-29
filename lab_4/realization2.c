#include "contract.h"
#include <math.h>
#include <stdlib.h>

float pi(int k){
    double res = 1.0;
    for (int i = 1; i < k + 1; ++i){
        res *= 4 * pow(i, 2) / (4 * pow(i, 2) - 1);
    }
    return res * 2;
}

char *convert(int x){
    char buffer[32];
    int i = 0;
    do{
        buffer[i++] = (char)(x % 3) + '0';
        x /= 3;
    }while (x != 0);
    char *res = (char *)malloc(sizeof(char) * i+1);
    if (!res){
        return NULL;
    }
    int j = i - 1;
    res[i] = '\0';
    i = 0;
    while (j >= 0){
        res[i++] = buffer[j--];
    }
    return res;
}
