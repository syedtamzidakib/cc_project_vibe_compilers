// A normal-looking C program reading input: #include and int main() are optional
#include <stdio.h>

int main() {
    int a;
    int b;
    float price;
    scanf("%d %d", &a, &b);
    scanf("%f", &price);
    printf("a = %d, b = %d, sum = %d\n", a, b, a + b);
    printf("price = %f, total = %f, 100%%\n", price, price * (a + b));
    return 0;
}
