// Grade from a mark in C++
int mark = 72;
float bonus = 2.5;
bool passed = mark >= 40;

if (mark >= 80)
    cout << "A" << endl;
else if (mark >= 60)
    cout << "B" << endl;
else
    cout << "C" << endl;

cout << "Passed: " << passed << ", with bonus: " << mark + bonus << endl;
