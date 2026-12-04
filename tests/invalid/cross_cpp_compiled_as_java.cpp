// test-lang: java   (this file is compiled as the WRONG language on purpose)
// The manual's sample program (Section 5.5), written in C++
int x;
int y;
bool flag;

x = 10;
y = 0;
flag = true;

while (x > 0) {
    y = y + x;
    x = x - 1;
}

if (flag == true) {
    cout << "y = " << y << endl;
} else {
    cout << "x = " << x << endl;
}
