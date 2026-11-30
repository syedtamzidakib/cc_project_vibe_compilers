// Operator precedence, parentheses, unary operators and int -> float conversion
int a = 7;
int b = 3;
float f;
bool p;
bool q = true;

f = a / b + 1.5;          // (a / b) is int, then converted to float for + 1.5
f = 2;                    // int value stored in a float variable
a = (a + b) * (a - b) % 4;
a = -a + -(b * 2);
p = a < b || !q && b <= 10;
p = (f > 1.0) == q;
print a;
print f;
print p;
