// test-lang: cpp   (this file is compiled as the WRONG language on purpose)
// The manual's sample program (Section 5.5), written in Java
int x;
int y;
boolean flag;

x = 10;
y = 0;
flag = true;

while (x > 0) {
    y = y + x;
    x = x - 1;
}

if (flag == true) {
    System.out.println(y);
} else {
    System.out.println(x);
}
