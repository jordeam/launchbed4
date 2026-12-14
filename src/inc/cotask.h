#pragma once

#include <stdint.h>
#include <stdbool.h>

// Maximum number of control blocks
#define COTASK_NUM 12

#define MS2TICS(x) (x)

/* Task  */
#define COTASK_READY 0
#define COTASK_KILLED ((uint32_t) 0xfffffffd)
#define COTASK_BLOCKED ((uint32_t) 0xfffffffe)

/* The stask control block */
struct cotask_cb {
  /* if control = 0, the task is ready, if = 0xffffffffU, the task is blocked, else the task is timing */
  uint32_t control;
  void *env; // pointer to environment
  uint32_t (*f)(void *env);
};

/* The stask control block type */
typedef struct cotask_cb cotask_cb_t;

/* task function prototype */
typedef uint32_t (*cotask_fcn_t)(void *env);

/**
 * @brief Time counter in milli seconds, this counter must be incremented by PWM interrupt.
 */
extern volatile uint32_t cotask_counter;

/* this PRECOUNTER means how many interrupts is necessary to increment cotask_counter in one unity i.e. 1ms */
#define COTASK_PRE_COUNTER 5


/**
 * @brief Initializes all data structure for cotask management.
 */
void cotask_init(void);

/**
 * Make rounds of tasks.
 */
void cotask_loop(void);

/**
 * @brief Include a new task in the array of cotask. If unique is true,
 * and if task exists, control and env are replaced by these new values.
 *
 * @param msecs indicates if it will be timing (msec > 0 and < 0xffffffffU),
ready (msec = 0) or blocked (msec = 0xffffffffU)
 *
 * @param unique it this task is to be the oinly one in TCB, it will replace the former if is true.
 *
 * @return true if ok, false if cotask array is full and it was not possible to
 * insert a task there.
 */
bool cotask_add(cotask_fcn_t f, uint32_t control, void* data, bool unique);

/**
 * @brief Replace the current task by this new one. Note that status will be returned from the current replaced task.
 */
void cotask_replace_current(cotask_fcn_t f, void* data);

/**
 * @brief Get the tcb of a task with the same address of function f, if it is
 * there.
 *
 * @return return a pointer to its TCB or NULL otherwise.
 */
cotask_cb_t *cotask_find(cotask_fcn_t f);

/**
 * @brief Kill the current task, visible from the user function.
 */
void cotask_killme(void);

/**
 * @brief Kill a task by searching its function address.
 *
 * @return true if task was found and killed, false otherwise.
*/
bool cotask_kill(cotask_fcn_t f);
