// C scanf errors: the format must match the variables; bool cannot be read
int n;
float f;
bool ok;
scanf("%d", &f);
scanf("%f", &n);
scanf("%d %d", &n);
scanf("%d", &ok);
scanf("%d", &missing);
