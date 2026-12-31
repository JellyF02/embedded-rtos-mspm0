#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <FreeRTOS.h>
#include <task.h>

#include "ti_msp_dl_config.h"

#define THREADSTACKSIZE 2048

#define FACT_NUM 165
#define NTASKS 3

struct app_task_params {
    int index;
    double partial_result;
    int start;
    int end;
};

struct app_task_params task_params_list[NTASKS];

// Synchronization Semaphore
sem_t semDone;

void *FactorialTask(void *arg0);

int main(void)
{
    pthread_t threads[NTASKS];
    pthread_attr_t attrs;
    struct sched_param priParam;
    int ret;
    int i;
   
    //Calculate segment size: 165 / 3 = 55
    int segment_size = FACT_NUM / NTASKS;

    SYSCFG_DL_init();

    ret = sem_init(&semDone, 0, 0);

    pthread_attr_init(&attrs);
    pthread_attr_setdetachstate(&attrs, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attrs, THREADSTACKSIZE);
    priParam.sched_priority = 1;
    pthread_attr_setschedparam(&attrs, &priParam);

    // create tasks
    for (i = 0; i < NTASKS; i++) {
        task_params_list[i].index = i;
        task_params_list[i].partial_result = 1.0; // Start multiplication at 1.0
       
        /* Calculate Start/End
           Task 0: 1 to 55
           Task 1: 56 to 110
           Task 2: 111 to 165
        */
        task_params_list[i].start = (i * segment_size) + 1;
       
        /* Handle the last task to catch any remainder (though 165%3 is 0) */
        if (i == NTASKS - 1) {
            task_params_list[i].end = FACT_NUM;
        } else {
            task_params_list[i].end = (i + 1) * segment_size;
        }

        /* Pass the address of the specific struct element */
        ret = pthread_create(&threads[i], &attrs, FactorialTask, (void *)&task_params_list[i]);
        if (ret != 0) {
            /* If this fails, increase Heap in FreeRTOSConfig.h */
            while(1);
        }
    }

    /* Start Scheduler */
    vTaskStartScheduler();

    while (1);
}


void *FactorialTask(void *arg0)
{
    /* Cast argument back to our struct pointer */
    struct app_task_params *params = (struct app_task_params *)arg0;
    int i;
    int count = 0;

    /* Print Task Info */
    printf("[Task %d] Start: Computing %d to %d\n",
           params->index, params->start, params->end);

    /* COMPUTATION LOOP */
    for (i = params->start; i <= params->end; i++) {
        /* Multiply */
        params->partial_result *= (double)i;
       
        /* Simulate Load */
        usleep(1000);

        /* Print */
        count++;
        if (count % 10 == 0) {
            printf("[Task %d] Progress: %d steps done...\n", params->index, count);
        }
    }

    printf("[Task %d] Computation Complete. Partial Result: %e\n",
           params->index, params->partial_result);

    /* SYNCHRONIZATION LOGIC */
    if (params->index != 0) {
        sem_post(&semDone);
       
        /* Exit the thread */
        pthread_exit(NULL);
    }
    else {
        int t;
        for (t = 1; t < NTASKS; t++) {
            sem_wait(&semDone);
        }

        double final_result = 1.0;

        /* Multiply all partial results together */
        for (t = 0; t < NTASKS; t++) {
            final_result *= task_params_list[t].partial_result;
        }

        printf("\n----------------------------------------\n");
        printf("ALL TASKS COMPLETE.\n");
        printf("Factorial of %d is: %e\n", FACT_NUM, final_result);
        printf("----------------------------------------\n");

        while(1);
    }

    return NULL;
}


