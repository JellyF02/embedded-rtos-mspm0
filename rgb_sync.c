#include <stdio.h>
#include <stdlib.h> 
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <sched.h>  
#include <FreeRTOS.h>
#include <task.h>
#include <stdbool.h> 
#include <stdint.h>  
#include "ti_msp_dl_config.h"

#define THREADSTACKSIZE 1024

/* Red LED (Active LOW) */
#define RED_PORT    GPIOA
#define RED_PIN     DL_GPIO_PIN_0
#define RED_IOMUX   IOMUX_PINCM1

/* Green LED (Active HIGH) */
#define GREEN_PORT  GPIOB      
#define GREEN_PIN   DL_GPIO_PIN_27
#define GREEN_IOMUX IOMUX_PINCM57 

/* Blue LED (Active HIGH) */
#define BLUE_PORT   GPIOB         
#define BLUE_PIN    DL_GPIO_PIN_22
#define BLUE_IOMUX  IOMUX_PINCM58 

typedef struct {
    GPIO_Regs * port;
    uint32_t pin;
    bool isActiveLow; 
} LedConfig_t;

sem_t semCommon;

void *TimingTask(void *arg0);
void *LedControlTask(void *arg0);
void safe_usleep(uint32_t usec); 

LedConfig_t redConfig   = {RED_PORT,   RED_PIN,   true};
LedConfig_t greenConfig = {GREEN_PORT, GREEN_PIN, false};
LedConfig_t blueConfig  = {BLUE_PORT,  BLUE_PIN,  false};

int main(void)
{
    pthread_t threadRed, threadGreen, threadBlue, threadTiming;
    pthread_attr_t attrs;
    struct sched_param priParam;
    int ret;

    SYSCFG_DL_init();

    srand(12345);

    ret = sem_init(&semCommon, 0, 0);

    pthread_attr_init(&attrs);
    pthread_attr_setdetachstate(&attrs, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attrs, THREADSTACKSIZE);
   
    /* Set Priority */
    priParam.sched_priority = 1;
    pthread_attr_setschedparam(&attrs, &priParam);

    /* Create the 3 LED Tasks */
    ret = pthread_create(&threadRed,   &attrs, LedControlTask, (void*)&redConfig);
    ret = pthread_create(&threadGreen, &attrs, LedControlTask, (void*)&greenConfig);
    ret = pthread_create(&threadBlue,  &attrs, LedControlTask, (void*)&blueConfig);

    /* Create the Timing Task */
    ret = pthread_create(&threadTiming, &attrs, TimingTask, NULL);

    /* Start the Scheduler */
    vTaskStartScheduler();

    while (1);
}

void *LedControlTask(void *arg0)
{
    LedConfig_t *config = (LedConfig_t *)arg0;
    usleep(rand() % 200000);

    if (config->isActiveLow) {
        DL_GPIO_setPins(config->port, config->pin);
    } else {
        DL_GPIO_clearPins(config->port, config->pin);
    }
   
    /* Enable Output */
    DL_GPIO_enableOutput(config->port, config->pin);

    while (1) {
        /* Wait for signal */
        sem_wait(&semCommon);

        /* Toggle the pin */
        DL_GPIO_togglePins(config->port, config->pin);
        sched_yield();
    }
}

void *TimingTask(void *arg0)
{
    (void)arg0;
   
    while (1) {
        int freq = (rand() % 10) + 1;
        uint32_t period_us = 1000000 / freq;
        uint32_t on_time_us = 10000;
        uint32_t off_time_us = period_us - on_time_us;

        /* Post 3 times to wake up Red, Green, and Blue */
        sem_post(&semCommon);
        sem_post(&semCommon);
        sem_post(&semCommon);

        /* Wait 10ms (LEDs remain ON) */
        safe_usleep(on_time_us);

        /* Post 3 times to signal next toggle (Back to OFF) */
        sem_post(&semCommon);
        sem_post(&semCommon);
        sem_post(&semCommon);

        /* Wait the rest of the period (LEDs remain OFF) */
        safe_usleep(off_time_us);
    }
}

/* Sleep helper */
void safe_usleep(uint32_t usec) {
    if (usec < 500000) {
        usleep(usec);
    } else {
        usleep(usec / 2);
        usleep(usec - (usec / 2));
    }
}

