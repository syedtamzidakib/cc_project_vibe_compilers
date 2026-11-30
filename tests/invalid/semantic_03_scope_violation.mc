// Semantic error: using a variable outside the block where it was declared
int x = 5;
if (x > 0) {
    int inside = x * 2;
    print inside;
}
print inside;
while (x > 0) {
    int counter = 0;
    x = x - 1;
}
counter = 1;
