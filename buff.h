#ifndef BUFF_H
#define BUFF_H

#define BUFF_SIZE 5

typedef int item_t;

typedef struct {
    int in;
    int out;
    item_t arr[BUFF_SIZE];
} shared_buffer;

void init_buffer(shared_buffer *b);
void put_item(shared_buffer *b, item_t x);
item_t get_item(shared_buffer *b);

#endif
