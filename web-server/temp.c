#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#define MA (1<<16)

int a = MA;
int main() {
    void p (int a) {
        printf("%d\n", a);
    }
    p(3);
}
