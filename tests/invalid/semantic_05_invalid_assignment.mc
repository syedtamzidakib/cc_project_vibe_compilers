// Semantic error: assigning a value of the wrong type to a variable
int count;
float ratio;
bool flag;
count = true;
count = 3 > 2;
count = 1.5;
flag = 1;
ratio = flag;
ratio = 10;         // allowed: int value into a float variable
