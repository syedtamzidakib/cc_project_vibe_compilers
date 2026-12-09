// test-run   C++ input with cin (statements only, no main - also allowed)
int age;
float height;
bool student;
cin >> age >> height;
cin >> student;
cout << "age " << age << ", height " << height << ", student " << student << endl;
if (age >= 18 && student)
    cout << "adult student" << endl;
