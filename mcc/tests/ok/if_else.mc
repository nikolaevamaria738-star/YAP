int x = 5;
if (x > 3) { print(1); } else { print(2); }
if (x > 10) print(3); else print(4);
// else относится к ближайшему if
if (x > 3) if (x > 100) print(5); else print(6);
if (x == 0) print(7);
print(8);
