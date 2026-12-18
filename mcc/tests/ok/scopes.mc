int x = 1;
{
    int x = 2;
    print(x);
    { int x = 3; print(x); }
    print(x);
}
print(x);
// переменная без инициализатора равна 0 на каждой итерации
int i = 0;
while (i < 3) {
    int c;
    print(c);
    c = 99;
    i = i + 1;
}
