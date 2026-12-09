#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "store.h"

typedef struct Batch {
    int id;                /* 批次 ID */
    int qty;               /* 剩餘數量 */
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char pid[16];          /* 最多 15 字元 + '\0' */
    char name[32];         /* 最多 31 字元 + '\0' */
    int price;             /* 沒價格時用 -1,和存檔格式一致 */
    Batch *batch_head, *batch_tail;    /* 這個商品的批次串列(FIFO) */
    struct Product *next;
} Product;

typedef struct Cart {
    char cid[16];
    char pid[1005][16]; // pid[x] with quantity qty[x]
    int qty[1005];
    int pid_cnt;
    int using;
} Cart;

/* 商品串列：依 pid 由小到大排好，結尾是 NULL */
Product *product_head = NULL;
Cart carts[10];

/* 下一個要用的批次 ID，從 1 開始 (SAVE 時寫成 NEXT_BATCH) */
int next_batch = 1;

/* 全系統只有一個促銷：買 promo_a 至少 promo_n 個，promo_b 打 promo_p% */
int promo_on = 0;
char promo_a[16], promo_b[16];
int promo_n = 0, promo_p = 0;

/* 累計的營收、銷貨成本、贈品成本 (REPORT / SAVE 會用到) */
int total_revenue = 0, total_cogs = 0, total_gift_cost = 0;

static void get_str(char* dst, size_t size, const char *src, const char *end)
{
    size_t len = (size_t)(end - src);
    if (len >= size) len = size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}


static int parse_int(const char *s)
{
    char *end;
    long v = strtol(s, &end, 10);
    if (end == s || *end != '\0') return 0;   /* 沒有數字，或後面有雜字 */
    return (int)v;
}

/* 找商品，找不到回傳 NULL */
static Product *find_product(const char *pid)
{
    Product *p = product_head;
    while (p != NULL && strcmp(p->pid, pid) != 0) {
        p = p->next;
    }
    return p;
}

/* 建一個新商品，並依 pid 順序插進串列 */
static Product *new_product(const char *pid, const char *name)
{
    Product *p = malloc(sizeof(Product));
    if (p == NULL) exit(1);
    strcpy(p->pid, pid);
    strcpy(p->name, name);
    p->price = -1;                 /* 還沒有價格 */
    p->batch_head = NULL;
    p->batch_tail = NULL;

    /* 找插入位置：prev 是前一個，cur 是第一個 pid 比新商品大的 */
    Product *prev = NULL;
    Product *cur = product_head;
    while (cur != NULL && strcmp(cur->pid, pid) < 0) {
        prev = cur;
        cur = cur->next;
    }
    p->next = cur;
    if (prev == NULL) product_head = p;   /* 插在最前面 */
    else prev->next = p;
    return p;
}

/* 在商品的批次串列尾端加一個批次 (參考作業 Appendix B 的 add_job) */
static void add_batch(Product *p, int id, int qty, int unit_cost)
{
    Batch *b = malloc(sizeof(Batch));
    if (b == NULL) exit(1);
    b->id = id;
    b->qty = qty;
    b->unit_cost = unit_cost;
    b->next = NULL;
    if (p->batch_tail == NULL) p->batch_head = b;   /* 原本沒有批次 */
    else p->batch_tail->next = b;
    p->batch_tail = b;
}

/*
 * 解析一行：<pid>###<name>@@@<qty>&&&<unit_cost>
 * 成功回傳 1，格式錯誤回傳 0
 */
static int parse_line(const char *line)
{
    const char *sep1 = strstr(line, "###");
    if (!sep1) return 0;
    const char *sep2 = strstr(sep1 + 3, "@@@");
    if (!sep2) return 0;
    const char *sep3 = strstr(sep2 + 3, "&&&");
    if (!sep3) return 0;

    char pid[16];
    get_str(pid, sizeof(pid), line, sep1);
    char name[32];
    get_str(name, sizeof(name), sep1 + 3, sep2);
    char quantity_str[16];
    get_str(quantity_str, sizeof(quantity_str), sep2 + 3, sep3);
    int quantity = parse_int(quantity_str);
    int unit_cost = parse_int(sep3 + 3);

    Product *pdct = find_product(pid);
    if (pdct == NULL) {
        pdct = new_product(pid, name);
    }
    add_batch(pdct, next_batch, quantity, unit_cost);
    next_batch++;
    return 1;
}

void import(char *file)
{
    FILE *fp = fopen(file, "r");
    if (!fp) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    char line[300];
    int count = 0;

    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        if (parse_line(line)) count++;
    }
    printf("OK IMPORT %d\n", count);
    fclose(fp);
}

void set_price(char* pid, int price) {
    Product *pdct = find_product(pid);
    if (pdct == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    pdct->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

/* 新的促銷直接取代舊的；作業保證 A、B 都存在且不同 */
void promo(char* pid_a, int quant, char* pid_b, int p) {
    strcpy(promo_a, pid_a);
    strcpy(promo_b, pid_b);
    promo_n = quant;
    promo_p = p;
    promo_on = 1;
    printf("OK PROMO\n");
}

void cart(char* cid) {
    for(int i = 0; i < 10; i++) {
        if(carts[i].using == 0) {
            carts[i].using = 1;
            carts[i].pid_cnt = 0;
            strcpy(carts[i].cid, cid);
            printf("OK CART %s\n", cid);
            return;
        }
    }
}

void add(char* cid, char* pid, int quantity) {
    int idx = 0;
    for(; idx < 10; idx++) {
        if(strcmp(carts[idx].cid, cid) == 0 && carts[idx].using == 1) break;
    }
    if(idx == 10) {
        printf("ERR NO_CART\n");
        return;
    }
    
    Product* product_node = find_product(pid);

    if(product_node == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    
    /* 同一個商品已經在車裡：數量加上去 */
    for(int i = 0; i < carts[idx].pid_cnt; i++) {
        if(strcmp(carts[idx].pid[i], pid) == 0) {
            carts[idx].qty[i] += quantity;
            printf("OK ADD %s %s %d\n", cid, pid, carts[idx].qty[i]);
            return;
        }
    }

    int pid_idx_now = carts[idx].pid_cnt;
    strcpy(carts[idx].pid[pid_idx_now], pid);
    carts[idx].qty[pid_idx_now] = quantity;
    carts[idx].pid_cnt++;
    printf("OK ADD %s %s %d\n", cid, pid, quantity);
}

/* 商品目前的總庫存 */
static int stock_of(const Product *p)
{
    int sum = 0;
    for (const Batch *b = p->batch_head; b != NULL; b = b->next) sum += b->qty;
    return sum;
}

/*
 * 依 FIFO 從最舊的批次拿走 qty 個，回傳成本。
 * 用完的批次立刻 free (參考 Appendix B 的 finish_first_job)。
 * 呼叫前必須確定庫存夠。
 */
static int take_fifo(Product *p, int qty)
{
    int cost = 0;
    while (qty > 0) {
        Batch *b = p->batch_head;
        int take = (b->qty < qty) ? b->qty : qty;
        cost += take * b->unit_cost;
        b->qty -= take;
        qty -= take;
        if (b->qty == 0) {
            p->batch_head = b->next;
            if (p->batch_head == NULL) p->batch_tail = NULL;   /* 拿光了 */
            free(b);
        }
    }
    return cost;
}

/* 關閉購物車 (成功或失敗都要做) */
static void close_cart(Cart *c)
{
    c->using = 0;
    c->pid_cnt = 0;
}

/* 選一個贈品：有價格、有庫存，「價格 - 最舊批次成本」最小；平手取 pid 最小 */
static Product *pick_gift(void)
{
    Product *best = NULL;
    int best_margin = 0;
    /* 商品串列已依 pid 排序，用 < 比較就會在平手時留下 pid 較小的 */
    for (Product *p = product_head; p != NULL; p = p->next) {
        if (p->price < 0 || p->batch_head == NULL) continue;
        int margin = p->price - p->batch_head->unit_cost;
        if (best == NULL || margin < best_margin) {
            best = p;
            best_margin = margin;
        }
    }
    return best;
}

void checkout(char* cid) {
    int idx = 0;
    for(; idx < 10; idx++) {
        if(strcmp(carts[idx].cid, cid) == 0 && carts[idx].using == 1) break;
    }
    if(idx == 10) {
        printf("ERR NO_CART\n");
        return;
    }
    Cart *c = &carts[idx];
    int n = c->pid_cnt;

    /* 0. 把車裡的商品依 pid 排序 (selection sort)，之後檢查和收據都照這個順序 */
    for (int i = 0; i < n; i++) {
        int min = i;
        for (int j = i + 1; j < n; j++) {
            if (strcmp(c->pid[j], c->pid[min]) < 0) min = j;
        }
        if (min != i) {
            char tmp_pid[16];
            strcpy(tmp_pid, c->pid[i]);
            strcpy(c->pid[i], c->pid[min]);
            strcpy(c->pid[min], tmp_pid);
            int tmp_qty = c->qty[i];
            c->qty[i] = c->qty[min];
            c->qty[min] = tmp_qty;
        }
    }

    /* 1. 檢查：每個商品先看有沒有價格，再看庫存夠不夠。第一個錯誤就停，什麼都不改 */
    for (int i = 0; i < n; i++) {
        Product *p = find_product(c->pid[i]);
        if (p->price < 0) {
            printf("ERR NO_PRICE\n");
            close_cart(c);
            return;
        }
        if (stock_of(p) < c->qty[i]) {
            printf("ERR INSUFFICIENT %s\n", c->pid[i]);
            close_cart(c);
            return;
        }
    }

    /* 2. 計價：車裡 A 至少 N 個時，B 打 P% */
    int promo_apply = 0;
    if (promo_on) {
        for (int i = 0; i < n; i++) {
            if (strcmp(c->pid[i], promo_a) == 0 && c->qty[i] >= promo_n) promo_apply = 1;
        }
    }

    printf("RECEIPT %s\n", cid);
    int total = 0;
    for (int i = 0; i < n; i++) {
        Product *p = find_product(c->pid[i]);
        if (promo_apply && strcmp(c->pid[i], promo_b) == 0) {
            int sub_total = (p->price * c->qty[i] * promo_p + 50) / 100;
            printf("  %s x%d @%d *%d%% = %d\n", c->pid[i], c->qty[i], p->price, promo_p, sub_total);
            total += sub_total;
        } else {
            int sub_total = p->price * c->qty[i];   /* P = 100 時 (x*100+50)/100 就是 x */
            printf("  %s x%d @%d = %d\n", c->pid[i], c->qty[i], p->price, sub_total);
            total += sub_total;
        }
    }

    /* 3. 扣庫存 (FIFO)，算 COST */
    int cost = 0;
    for (int i = 0; i < n; i++) {
        cost += take_fifo(find_product(c->pid[i]), c->qty[i]);
    }
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    /* 4. 贈品：每滿 1000 元送 1 個，每次重新選 */
    int gifts = total / 1000;
    int given = 0, gift_cost = 0;
    for (; given < gifts; given++) {
        Product *g = pick_gift();
        if (g == NULL) break;                  /* 沒東西可送了 */
        int unit_cost = take_fifo(g, 1);
        gift_cost += unit_cost;
        printf("GIFT %s @%d\n", g->pid, unit_cost);
    }
    if (given == 0) printf("GIFT none\n");
    if (given < gifts) printf("GIFT_SHORT %d\n", gifts - given);

    /* 5. 總計 */
    printf("PROFIT %d\n", total - cost - gift_cost);
    total_revenue += total;
    total_cogs += cost;
    total_gift_cost += gift_cost;

    close_cart(c);

    // sorry im lazy
}

void query(char* pid) {
    Product* pdct = find_product(pid);
    //QUERY <pid> <name> price=<price> stock=<stock>
    //  #<batch_id> qty=<qty> cost=<unit_cost>

    if(pdct == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    int stock = stock_of(pdct);

    if(pdct->price < 0) {
        printf("QUERY %s %s price=none stock=%d\n", pdct->pid, pdct->name, stock);
    } else {
        printf("QUERY %s %s price=%d stock=%d\n", pdct->pid, pdct->name, pdct->price, stock);
    }

    for(Batch* batch = pdct->batch_head; batch != NULL; batch = batch->next) {
        printf("  #%d qty=%d cost=%d\n", batch->id, batch->qty, batch->unit_cost);
    }
}

void report(void) {
    //REPORT
    //  <pid> stock=<stock> value=<value>
    //REVENUE / COGS / GIFTCOST / PROFIT
    printf("REPORT\n");

    for(Product* p = product_head; p != NULL; p = p->next) {
        int stock = 0, value = 0;
        for(Batch* b = p->batch_head; b != NULL; b = b->next) {
            stock += b->qty;
            value += b->qty * b->unit_cost;
        }
        if(stock > 0) {
            printf("  %s stock=%d value=%d\n", p->pid, stock, value);
        }
    }

    printf("REVENUE %d\n", total_revenue);
    printf("COGS %d\n", total_cogs);
    printf("GIFTCOST %d\n", total_gift_cost);
    printf("PROFIT %d\n", total_revenue - total_cogs - total_gift_cost);
}


/* 釋放所有商品和它們的批次 (先 free 內層批次，再 free 商品，參考 Appendix B) */
static void free_all_products(void)
{
    Product *p = product_head;
    while (p != NULL) {
        Product *next_p = p->next;
        Batch *b = p->batch_head;
        while (b != NULL) {
            Batch *next_b = b->next;
            free(b);
            b = next_b;
        }
        free(p);
        p = next_p;
    }
    product_head = NULL;
}

void save(char* file) {
    FILE *fp = fopen(file, "w");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    fprintf(fp, "NEXT_BATCH %d\n", next_batch);

    /* PRODUCTS：商品串列已依 pid 排序，賣完的也要存；沒價格存 -1 */
    int product_cnt = 0, batch_cnt = 0;
    for (Product *p = product_head; p != NULL; p = p->next) {
        product_cnt++;
        for (Batch *b = p->batch_head; b != NULL; b = b->next) batch_cnt++;
    }
    fprintf(fp, "PRODUCTS %d\n", product_cnt);
    for (Product *p = product_head; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->pid, p->price);
        fprintf(fp, "%s\n", p->name);      /* 名字自己一行，保留空白 */
    }

    if (promo_on) {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n", promo_a, promo_n, promo_b, promo_p);
    } else {
        fprintf(fp, "PROMO 0\n");
    }

    fprintf(fp, "TOTALS %d %d %d\n", total_revenue, total_cogs, total_gift_cost);

    /* BATCHES：依 pid 順序，每個商品內照 FIFO 順序 (用完的批次已經 free 掉了) */
    fprintf(fp, "BATCHES %d\n", batch_cnt);
    for (Product *p = product_head; p != NULL; p = p->next) {
        for (Batch *b = p->batch_head; b != NULL; b = b->next) {
            fprintf(fp, "%s %d %d %d\n", p->pid, b->id, b->qty, b->unit_cost);
        }
    }

    fclose(fp);
    printf("OK SAVE\n");
}

/* 讀一行並去掉換行；檔案結束回傳 0 */
static int read_line(FILE *fp, char *buf, int size)
{
    if (fgets(buf, size, fp) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

void load(char* file) {
    FILE *fp = fopen(file, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");      /* 開不了：什麼都不改 */
        return;
    }

    /* 作業保證 LOAD 的檔案完整且正確，所以開得了就先清掉現有資料 */
    free_all_products();
    for (int i = 0; i < 10; i++) close_cart(&carts[i]);
    promo_on = 0;

    char line[300];
    int cnt;

    read_line(fp, line, sizeof line);
    sscanf(line, "NEXT_BATCH %d", &next_batch);

    read_line(fp, line, sizeof line);
    sscanf(line, "PRODUCTS %d", &cnt);
    for (int i = 0; i < cnt; i++) {
        char pid[16];
        int price;
        read_line(fp, line, sizeof line);
        sscanf(line, "%15s %d", pid, &price);
        read_line(fp, line, sizeof line);   /* 整行就是名字，可能有空白 */
        Product *p = new_product(pid, line);
        p->price = price;
    }

    read_line(fp, line, sizeof line);
    sscanf(line, "PROMO %d", &cnt);
    if (cnt == 1) {
        read_line(fp, line, sizeof line);
        sscanf(line, "%15s %d %15s %d", promo_a, &promo_n, promo_b, &promo_p);
        promo_on = 1;
    }

    read_line(fp, line, sizeof line);
    sscanf(line, "TOTALS %d %d %d", &total_revenue, &total_cogs, &total_gift_cost);

    read_line(fp, line, sizeof line);
    sscanf(line, "BATCHES %d", &cnt);
    for (int i = 0; i < cnt; i++) {
        char pid[16];
        int id, qty, unit_cost;
        read_line(fp, line, sizeof line);
        sscanf(line, "%15s %d %d %d", pid, &id, &qty, &unit_cost);
        add_batch(find_product(pid), id, qty, unit_cost);   /* 照檔案順序接在尾端 = 保持 FIFO */
    }

    fclose(fp);
    printf("OK LOAD\n");
}

void quit(void) {
    free_all_products();
    for (int i = 0; i < 10; i++) close_cart(&carts[i]);
    printf("BYE\n");
}
