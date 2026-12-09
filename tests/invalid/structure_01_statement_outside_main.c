// When a program has main(), statements outside it are not allowed (a global variable is fine)
#include <stdio.h>
int count = 1;
count = 2;
int main() {
    printf("%d\n", count);
    return 0;
}
