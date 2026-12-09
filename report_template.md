# Final Project Report: Store Inventory and Multi-Batch Pricing System

## 0. Basic Information

| Item | Content |
| --- | --- |
| Name | 温力翰 |
| Student ID | 115550001 |
| GitHub repo URL | <https://github.com/Dream-yee/final-project> |
| Development environment | macOS, VS Code, Apple clange version 21.0.0 |
| Did you use AI? | YES |

## 1. Program Structure
| File | Job | Main functions / contents |
| --- | --- | --- |
| `<main.c>` | 獲取指令 | 讀檔並得到指令後呼叫函式 |
| `<store.c>` | 做任何與商店內容有關的程式 | 匯入產品、設定價錢及促銷、購物車新增物品及結帳、庫存的回報及存取 |
| `<store.h>` | 讓main.c可以調用store.c的函式 | 宣告store.c應該有哪些函式可被使用 |

main.c 會把每一行分開讀，先判斷單行第一個字是哪一個指令，再把該行剩下的參數讀進來，並呼叫個別的函式。

## 2. Data Structures
```c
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

Cart carts[10];
```

<img src="./IMG_4423.jpg" alt="替代文字" width="500">

### Q: How do you keep the batches of a product in FIFO order?
讓Product去記錄 linked list 頭尾的 batch 為何，這樣新增的時候從指定的Product找尾端batch去新增一個新的batch在後面，並將product記錄的最尾的batch改成新增的這個。  
並且最前面的batch用完就free掉並把頭換成下一個batch

### Q: When is a batch freed, and how do you free all memory at QUIT?
batch一用完就會free, free的方法是先free product 內部的每個 batch, 再來 free product 本身, cart 沒有用動態記憶體配置所以不用free.

## 3. Key Logic

### 3.1 IMPORT
主要處理的函式: "store.c: import()"

1. 一次讀整行並且用strstr找出 ###, @@@, &&& 的位置
2. 用memcpy先存進 pid 跟 name，用 find_product(pid) 確定是否有這個 product
3. 把 quantity 跟 unit cost 用 strtol 去得到。
4. store.c: find_project(pid) 如果有找到那就直接往後加一個新的 batch
5. 如果沒有這個 product, 用 store.c: new_product(pid, name) 創一個新的，price設為-1

Batch 使用的是統一的全域編號，從 1 開始，每讀一行就加 1。

### 3.2 CHECKOUT
主要處理的函式: "store.c: checkout()"

1. 先將 cart 內的商品以 pid 排序，為了達到錯誤處理的要求。
2. 遍歷每個 pid 用 store.c: find_product() 去看 product 存不存在以及庫存夠不夠
4. 如果有任何錯誤，直接關掉 cart 並不動任何庫存。
5. 算 promo 及總金額
6. 把庫存扣掉，FIFO 的方法是先找到要的 Product, 然後從 batch 的頭開始扣，如果拿光了就free 然後頭變成下一個。
7. 用 store.c: pick_gift() 找到賣掉的利潤會最少的拿去當贈品，一樣要符合 FIFO 只能從最舊的 batch 去找。


### 3.3 SAVE and LOAD
主要處理的函式: "store.c: save()" 及 "store.c: load()"

SAVE 的時候已有記錄 batch 的 id 對應了什麼用的 quantity 跟 unit_cost，並且從一個 product 的首個 batch 記錄到尾端的 batch 就可以確定 FIFO order.  
讀產品名字為了要包含空格，使用fgets讀整行。

### 3.4 Error Handling

在以下這些指令及條件會有對應的ERROR:
1. IMPORT, SAVE, LOAD 給的 file 找不到或異常會給出 FILE_OPEN 的 ERROR
2. PRICE, QUERY 一開始如果發現沒有符合的 pid 會出現 NO_PRODUCT
3. PROMO 一開始若發現沒有符合兩者任一一個 pid 就會出現 NO_PRODUCT
4. ADD 如果沒有購物車符合給定的 cid 會出現 NO_CART
5. ADD 如果有該購物車但給定的 pid 沒辦法找到任何商品就會給出 NO_PRODUCT
6. CHECKOUT 如果 cid 找不到任何購物車會出現 NO_CART
7. CHECKOUT 如果發現存貨不足以購買這麼多數量會出現 INSUFFICIENT
8. CHECKOUT 如果發現商品還沒標價會給出 NO_PRICE

## 4. Testing

```text
Program: /Users/dreamyee/SynologyDrive/NYCU/大一/上課/final-project/inventory
Tests:   /Users/dreamyee/SynologyDrive/NYCU/大一/上課/final-project/tests

PASS P01
PASS P02
PASS P03
PASS P04
PASS P05
PASS P06
PASS P07
PASS P08
PASS P09
PASS P10

Result: 10 of 10 tests passed.
```

## 5. Problems and Fixes

### Problem 1: 資料結構

- **Problem:** Product 跟 Batch 之間的關係及用 Linked List 施作有點複雜
- **Cause:** 我不熟悉怎麼寫 Linked List
- **Fix:** 請 claude 幫我看我寫的對不對

## 6. AI Usage

| Item | Content |
| --- | --- |
| AI tools used | Claude |
| Overall amount | 每個功能寫完之後就會請他幫我確定一下我寫得有沒有問題, 以及一些繁複的內容也是請AI做的 |

| # | What you used it for | What you adopted, changed or rejected | How you verified it |
| --- | --- | --- | --- |
| 1 | Debug | 基本上他改的我都接受了 | 看他修改的東西是否比我的架構好而且更清楚 |
| 2 | CHECKOUT, SAVE, LOAD 的施做 | 全部都接受了 | 大略檢查一下內容是否正確，跟AI確定我有疑慮的地方 |

