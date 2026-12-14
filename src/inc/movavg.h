#pragma once

// number of measures for computing RMS
#define MOVAVG_MAXSIZE 91 //< size for 55Hz

#define MOVAVG_F_BASE 62.5f
#define MOVAVG_TS_BASE 200e-6f
#define MOVAVG_N 80 //< size for 62.5Hz and 200us of time sample

// a simple circular buffer with one access to eval mobile average
struct movavg {
  float *data;
  float acc; //< the RMS^2 or average value
  int n; //< the actual number of elements
  int size; // the max number of elements, the total size of data vector
  int cursor; // points to the next element to fill
};

typedef struct movavg movavg_t;

// Initializes mobile average structure
void movavg_init(movavg_t * self, float *data, int size);

// inserts a new value into buffer and evals new average value
float movavg_update(movavg_t *self, float v);
