#ifndef STORE_H
#define STORE_H

// IMPORT (output: OK IMPORT <batches>)
void import(char* str);

// PRICE (output: OK PRICE <pid> <price>)
void set_price(char* pid, int price);

// PROMO (output: OK PROMO)
void promo(char* pid_a, int quant, char* pid_b, int p);

// CART (output: OK CART <cid>)
void cart(char* cid);

// ADD (output: OK ADD <cid> <pid> <qty>)
void add(char* cid, char* pid, int qty);

// CHECKOUT (output: receipt, see the pdf)
void checkout(char* cid);

// QUERY (output: see the pdf)
void query(char* pid);

// REPORT (output: see the pdf)
void report(void);

// SAVE (output: OK SAVE)
// save data into specific file, dont save shopping cart.
void save(char* file);

// LOAD (output: OK LOAD)
// replace current data to specific data.
// if works, shut all the cart
void load(char* file);

// QUIT (output: BYE), free all memory
void quit(void);

#endif
