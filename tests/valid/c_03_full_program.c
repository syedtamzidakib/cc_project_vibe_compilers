// A normal-looking C program: #include and int main() are optional but allowed
#include <stdio.h>

int total = 0;          // a global variable (allowed in C)

int main(void) {
    int count = 3;
    float price = 2.5;
    while (count > 0) {
        total = total + count;
        count = count - 1;
    }
    printf("total = %d, price = %f, both = %f\n", total, price, total * price);
    return 0;
}
