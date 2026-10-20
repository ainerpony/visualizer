#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>

// Reference: https://en.wikipedia.org/wiki/Circular_buffer
typedef struct
{
    float *items;
    size_t head;
    size_t tail;

    size_t size;
    size_t capacity;

    size_t sample_count;
} Ring_Buffer;

void rb_init(Ring_Buffer *buffer, size_t size)
{
    buffer->items = (float*)calloc(size, sizeof(float));
    buffer->head = 0;
    buffer->tail = 0;

    buffer->size = 0;
    buffer->capacity = size;

    buffer->sample_count = 0;
}

void rb_free(Ring_Buffer *buffer)
{
    free(buffer->items);
    buffer->items = NULL;
}

bool rb_is_full(Ring_Buffer *buffer)
{
    return buffer->size == buffer->capacity;
}

bool rb_is_empty(Ring_Buffer *buffer)
{
    return buffer->size == 0;
}

void rb_push(Ring_Buffer *buffer, float item)
{
    if (rb_is_full(buffer))
        assert(!rb_is_full(buffer));

    buffer->items[buffer->tail] = item;

    buffer->tail = (buffer->tail+1) % buffer->capacity;
    buffer->size += 1;
}

float rb_pop(Ring_Buffer *buffer)
{
    if (rb_is_empty(buffer))
        assert(!rb_is_empty(buffer));

    float value = buffer->items[buffer->head];
    buffer->head = (buffer->head+1) % buffer->capacity;
    buffer->size -= 1;

    return value;
}

#endif