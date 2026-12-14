#include <math.h>
#include <stdbool.h>

#include "movavg.h"

void movavg_init(movavg_t *self, float *data, int size) {
  int i;
  self->data = data;
  self->cursor = 0;
  self->acc = 0.0f;
  self->n = 0;
  self->size = size;
  for (i = 0; i < size; i++)
    self->data[i] = 0.0f;
}

// increment movavg cursor position
static inline void inc(movavg_t * self) {
  self->cursor++;
  if (self->cursor >= self->n) {
    if (self->n < self->size) {
      self->n++;
      if (self->cursor == self->size)
        self->cursor = 0;
      }
    else
      self->cursor = 0;
  }
}

float movavg_update(movavg_t *self, float v) {
  // extract last value from actual AVG value
  self->acc -= self->data[self->cursor];
  // insert new value
  self->data[self->cursor] = v;
  // update rms value
  self->acc += v;
  // increments position
  inc(self);
  return self->acc / self->n;
}
