print(1 && 0);
print(1 && 2);
print(0 || 0);
print(0 || 7);
print(!0);
print(!5);
int z = 0;
// ленивое вычисление: деления на ноль не произойдёт
if (0 && (1 / z)) print(100); else print(2);
if (1 || (1 / z)) print(3); else print(100);
