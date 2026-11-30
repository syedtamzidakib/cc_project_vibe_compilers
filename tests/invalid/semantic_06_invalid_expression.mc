// Semantic error: operators applied to operands of the wrong type
int a = 4;
float f = 2.5;
bool p = true;
bool q;
q = a && p;
q = !a;
a = p + 1;
a = a % f;
q = p < true;
q = p == a;
f = -p;
