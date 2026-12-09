#include <stdio.h>
#include <string.h>
#include "store.h"

/* main 只負責讀指令，再呼叫 store.c 的函式 */
int main(void) {
    char line[300];
    char cmd[32], a[64], b[64];
    int x, y;

    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (sscanf(line, "%31s", cmd) != 1) continue;   /* 空行 */

        if (strcmp(cmd, "IMPORT") == 0) {
            sscanf(line, "%*s %63s", a);
            import(a);
        } else if (strcmp(cmd, "PRICE") == 0) {
            sscanf(line, "%*s %63s %d", a, &x);
            set_price(a, x);
        } else if (strcmp(cmd, "PROMO") == 0) {
            sscanf(line, "%*s %63s %d %63s %d", a, &x, b, &y);
            promo(a, x, b, y);
        } else if (strcmp(cmd, "CART") == 0) {
            sscanf(line, "%*s %63s", a);
            cart(a);
        } else if (strcmp(cmd, "ADD") == 0) {
            sscanf(line, "%*s %63s %63s %d", a, b, &x);
            add(a, b, x);
        } else if (strcmp(cmd, "CHECKOUT") == 0) {
            sscanf(line, "%*s %63s", a);
            checkout(a);
        } else if (strcmp(cmd, "QUERY") == 0) {
            sscanf(line, "%*s %63s", a);
            query(a);
        } else if (strcmp(cmd, "REPORT") == 0) {
            report();
        } else if (strcmp(cmd, "SAVE") == 0) {
            sscanf(line, "%*s %63s", a);
            save(a);
        } else if (strcmp(cmd, "LOAD") == 0) {
            sscanf(line, "%*s %63s", a);
            load(a);
        } else if (strcmp(cmd, "QUIT") == 0) {
            quit();
            break;
        }
    }
    return 0;
}
