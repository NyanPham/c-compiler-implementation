int main(void) {
    int a = 5;
    if (a > 4) {
        a -= 4;
        int a = 5;
        
        if (a >>= 4) {
            goto end;
            a -= 4;
        }
    }
end:
    return a;
}