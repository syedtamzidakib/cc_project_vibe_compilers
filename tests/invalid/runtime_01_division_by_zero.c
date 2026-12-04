// test-run   division by zero must stop the program with a runtime error
int x = 0;
printf("before\n");
if (x != 0 && 10 / x > 1) { printf("never\n"); }
printf("%d\n", 10 / x);
printf("after\n");
