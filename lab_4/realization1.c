#include "contract.h"
#include <math.h>
#include <stdlib.h>

float pi(int k){
    double sum = 0.0;
    for (int i = 0; i < k; ++i){
        sum += pow(-1, i) / (2 * i + 1); 
    }
    return 4 * sum;
}

char *convert(int x){
    char buffer[32];
    int i = 0;
    do{
        buffer[i++] = (char)(x % 2) + '0';
        x /= 2;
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
