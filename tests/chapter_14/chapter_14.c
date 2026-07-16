int i = 0;

int putchar(int c);
int *print_A(void) {
    putchar(65);
    return &i;
}

int main(void) {
    *print_A() += 5;
    if (i != 5) {
        return 1;
    }
    return 0; // success
}