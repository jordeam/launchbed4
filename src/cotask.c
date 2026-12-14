#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#include "cotask.h"

volatile uint32_t cotask_counter = 0;

/* cotask last time counter value */
uint32_t cotask_counter_old = 0xffffffffU;

/* cotask control blocks */
cotask_cb_t cotask_cb[COTASK_NUM];

/* cotask current control block pointer */
static cotask_cb_t * cotask_current_tcb;

static void cotask_process_timers(void) {
    int i;
    cotask_cb_t * tcb = cotask_cb;
    for (i = 0; i < COTASK_NUM; i++, tcb++) {
        if (tcb->f == NULL || tcb->control == COTASK_BLOCKED || tcb->control == 0)
            continue;
        tcb->control--;
    }
}

void cotask_init(void) {
    int i;
    for (i=0; i < COTASK_NUM; i++) {
        cotask_cb[i].f = NULL;
        cotask_cb[i].control = COTASK_BLOCKED;
        cotask_cb[i].env = NULL;
    }
    cotask_current_tcb = cotask_cb;
}

cotask_cb_t * cotask_find(cotask_fcn_t f) {
    int i;
    for (i = 0; i < COTASK_NUM; i++)
        if (cotask_cb[i].f == f)
            return &cotask_cb[i];
    return NULL;
}

bool cotask_add(cotask_fcn_t f, uint32_t control_status, void *env, bool unique) {
    /* find an empty tcb */
    int i;
    cotask_cb_t * tcb = NULL;
    if (unique)
        tcb = cotask_find(f);
    if (tcb == NULL)
        /* tcb is null here because it did not find the task, so, let's find an empty tcb */
        for (i = 0; i < COTASK_NUM; i++)
            if (cotask_cb[i].f == NULL) {
                /* empty TCB found */
                tcb = &cotask_cb[i];
                break;
            }
    /* if TCB is NULL by here, there is no space in TCB */
    if (tcb == NULL)
        return false;
    tcb->f = f;
    tcb->control = control_status;
    tcb->env = env;
    /* success */
    return true;
}

void cotask_replace_current(cotask_fcn_t f, void *env) {
    cotask_current_tcb->f = f;
    cotask_current_tcb->env = env;
}

void cotask_killme(void) {
    cotask_current_tcb->f = NULL;
}

bool cotask_kill(cotask_fcn_t f) {
    cotask_cb_t * tcb;
    tcb = cotask_find(f);
    if (tcb) {
        tcb->f = NULL;
        return true;
    }
    else
        return false;
}

void cotask_loop(void) {
  while (true) {
    if (cotask_counter != cotask_counter_old) {
      cotask_process_timers();
      cotask_counter_old = cotask_counter;
    }
    cotask_current_tcb = cotask_cb;
    for (int i = 0; i < COTASK_NUM && cotask_current_tcb != &cotask_cb[COTASK_NUM]; i++, cotask_current_tcb++) {
      /* verify if task exists and is ready */
      if ((uint32_t) cotask_current_tcb->f > 0x08000000u && cotask_current_tcb->control == COTASK_READY) {
        /* calls task */
        uint32_t control = cotask_current_tcb->f(cotask_current_tcb->env);
        if (control == COTASK_KILLED)
          cotask_current_tcb->f = NULL;
        else
          cotask_current_tcb->control = control;
      }
    }
    //    __WFI(); /* dorme e acorda por IRQ */ // Pode até ser usado.
  }
}
