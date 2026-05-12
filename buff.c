#include <stdio.h>
#include "buff.h"

void init_buffer(shared_buffer *b) {
    b->in = 0;
    b->out = 0;
    for (int i = 0; i < BUFF_SIZE; i++) {
        b->arr[i] = 0;
    }
}

void put_item(shared_buffer *b, item_t x) {
    b->arr[b->in] = x;
    b->in = (b->in + 1) % BUFF_SIZE;
}

item_t get_item(shared_buffer *b) {
    int temp = b->arr[b->out];
    b->out = (b->out + 1) % BUFF_SIZE;
    return temp;
}
