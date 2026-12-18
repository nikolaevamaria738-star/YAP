int n = 2;
while (n <= 30) {
    int d = 2;
    int is_prime = 1;
    while (d * d <= n) {
        if (n % d == 0) is_prime = 0;
        d = d + 1;
    }
    if (is_prime) print(n);
    n = n + 1;
}
