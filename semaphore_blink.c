#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

#include <FreeRTOS.h>
#include <task.h>

#include "ti_msp_dl_config.h"

#define THREADSTACKSIZE 1024

/* Red LED (PA0, active-low) */
#define LED1_PORT   GPIOA
#define LED1_PIN    DL_GPIO_PIN_0
#define LED1_PINCM  IOMUX_PINCM1

/* Global Semaphore */
sem_t semLED;

/* Task Prototypes */
void *TimingTask(void *arg0);
void *ControlTask(void *arg0);

int main(void)
{
    pthread_t timingThread, controlThread;
    pthread_attr_t attrs;
    struct sched_param priParam;
    int ret;

    SYSCFG_DL_init();

    /* Initialize the Semaphore */
    // pshared = 0 (shared between threads), value = 0 (starts empty)
    ret = sem_init(&semLED, 0, 0);
    if (ret == -1) {
        while (1); // Trap if semaphore init fails
    }

    /* Initialize Pthread Attributes */
    pthread_attr_init(&attrs);
    priParam.sched_priority = 1;
    pthread_attr_setschedparam(&attrs, &priParam);
    pthread_attr_setdetachstate(&attrs, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attrs, THREADSTACKSIZE);

    /* Create Timing Task */
    ret = pthread_create(&timingThread, &attrs, TimingTask, NULL);
    if (ret) while (1);

    /* Create Control Task */
    ret = pthread_create(&controlThread, &attrs, ControlTask, NULL);
    if (ret) while (1);

    /* Start Scheduler */
    vTaskStartScheduler();

    return 0;
}

void *TimingTask(void *arg0)
{
    (void)arg0;

    while (1) {
        sleep(1);
        sem_post(&semLED);
    }
}

void *ControlTask(void *arg0)
{
    (void)arg0;

    /* Hardware Initialization logic */
    DL_GPIO_enablePower(LED1_PORT);
    DL_GPIO_initDigitalOutput(LED1_PINCM);
    DL_GPIO_enableOutput(LED1_PORT, LED1_PIN);
    DL_GPIO_setPins(LED1_PORT, LED1_PIN);

    while (1) {
        sem_wait(&semLED);

        /* Toggle the LED */
        DL_GPIO_togglePins(LED1_PORT, LED1_PIN);
    }
}

