// A program with semantic errors, for the demo
int count = 10;
bool ready = count;          // type mismatch: int value into a bool variable
if (count > 5) {
    int bonus = 2;
}
count = count + bonus;       // scope violation: bonus only exists inside the if block
total = count && ready;      // undeclared variable 'total' + invalid expression
