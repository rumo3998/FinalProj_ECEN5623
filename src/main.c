#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

/*include all necessary user defined headers*/
#include "circularBuff.h"
#include "colorSpace.h"
#include "diff.h"
#include "dumpPxm.h"
#include "logger.h"
#include "timeUtil.h"
#include "v4l2.h"
#include "main.h"

/*include all necessary standard headers*/
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <semaphore.h>
#include <syslog.h>
#include <sys/time.h>
#include <sys/sysinfo.h>
#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdbool.h>
#include <math.h>

/*Define / init global variables*/
volatile int abortTest = FALSE;
volatile int abortS1 = FALSE, abortS2 = FALSE, abortS3 = FALSE;
sem_t semS1, semS2, semS3;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
sem_t semHumanTrigger;
volatile bool human_trigger = false; /*Flag to indicate if the button has been pressed*/

/*Global timers*/
struct timespec start_time;
struct timespec end_time;

/*Declaration of GLOBAL data and structures*/
circular_buffer_t inputBuf;
circular_buffer_t outputBuf;
circular_buffer_t diffBuf;
unsigned char processing_buffer[1280*960]; /*Global buffer for storing a frame of data*/


typedef struct {
    int threadIdx;
    unsigned long long sequencePeriods;
} threadParams_t;

/*function prototypes*/
void *Sequencer(void *threadp);
void *Service_1(void *threadp);
void *Service_2(void *threadp);
void *Service_3(void *threadp);
void burn_cpu_fibonacci(unsigned int n);
void print_scheduler(void);

/*------------------------Start of program execution---------------------------*/

int main(void) {
    /* Initialize circular buffers */
    cb_init(&inputBuf);
    cb_init(&outputBuf);

    /*Initialize the camera device */
    init_device();

    sem_init(&semHumanTrigger, 0, 0); /*Initialize the semaphore for human trigger*/
    
    struct timespec current_time;
    struct timespec delta_time;
    int i, rc, scope;
    cpu_set_t threadcpu;
    pthread_t threads[NUM_THREADS];
    threadParams_t threadParams[NUM_THREADS];
    pthread_attr_t rt_sched_attr[NUM_THREADS];
    int rt_max_prio, rt_min_prio;
    struct sched_param rt_param[NUM_THREADS];
    struct sched_param main_param;
    pthread_attr_t main_attr;
    pid_t mainpid;
    cpu_set_t allcpuset;

    /*Get current time */
    clock_gettime(CLOCK_MONOTONIC, &start_time);
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    
    LOGINFO("Starting Synchronome project...\n");
    LOGINFO("Mode:%dHz, Frames_req:%d, Feature_Enabled:%d, Current_Time:%f\n",FREQ, 
        CAPTURE_FRAMES, FEATURE_ENABLED, timespec_to_milliseconds(&current_time));
    
    delta_t(&current_time, &start_time, &delta_time);
    LOGCRITICAL("Sequencer @ msec=%f\n", timespec_to_milliseconds(&delta_time));

    LOGINFO("System has %d processors configured and %d available.\n", get_nprocs_conf(), 
    get_nprocs());
    
    CPU_ZERO(&allcpuset);

    for(i=0; i < NUM_CPU_CORES; i++)
       CPU_SET(i, &allcpuset);

   LOGINFO("Using CPUS=%d from total available.\n", CPU_COUNT(&allcpuset));
   
   /*init the semaphores*/
   if (sem_init (&semS1, 0, 0)) { printf ("Failed to initialize S1 semaphore\n"); exit (-1); }
   if (sem_init (&semS2, 0, 0)) { printf ("Failed to initialize S2 semaphore\n"); exit (-1); }
   if (sem_init (&semS3, 0, 0)) { printf ("Failed to initialize S3 semaphore\n"); exit (-1); }

   /*Get the main thread's process ID*/
   mainpid=getpid();
   
    /*Get the priority values for sched_fifo*/
    rt_max_prio = sched_get_priority_max(SCHED_FIFO);
    rt_min_prio = sched_get_priority_min(SCHED_FIFO);
    /*Get the main thread's scheduling parameters*/
    rc=sched_getparam(mainpid, &main_param);
    main_param.sched_priority=rt_max_prio;
    rc=sched_setscheduler(getpid(), SCHED_FIFO, &main_param);
    if(rc < 0) perror("main_param");
    print_scheduler();

   /*Get the main thread's scope*/
    pthread_attr_init(&main_attr);
    pthread_attr_getscope(&main_attr, &scope);
   if(scope == PTHREAD_SCOPE_SYSTEM){
        LOGINFO("PTHREAD SCOPE SYSTEM\n");
   }
   else if(scope == PTHREAD_SCOPE_PROCESS){
        LOGINFO("PTHREAD SCOPE PROCESS\n");
   }
   else{
         LOGINFO("PTHREAD SCOPE UNKNOWN\n");
   }
       
   LOGINFO("rt_max_prio=%d\n", rt_max_prio);
   LOGINFO("rt_min_prio=%d\n", rt_min_prio);

/*------configure the threads and their attributes like affinity---------------*/
   
    /*put my sequencer on core 3, not 0 which may have more interrupts */
    CPU_ZERO(&threadcpu);
    CPU_SET(3, &threadcpu);

    /*creates  the attr to initialize thread 0 */
    rc=pthread_attr_init(&rt_sched_attr[0]);
    rc=pthread_attr_setinheritsched(&rt_sched_attr[0], PTHREAD_EXPLICIT_SCHED);
    rc=pthread_attr_setschedpolicy(&rt_sched_attr[0], SCHED_FIFO);
    
    /*pin the sequencer / thread 0 to core 3*/
    rc=pthread_attr_setaffinity_np(&rt_sched_attr[0], sizeof(cpu_set_t), &threadcpu);

    /*set the sched_fifo priority to max*/
    rt_param[0].sched_priority=rt_max_prio;
    pthread_attr_setschedparam(&rt_sched_attr[0], &rt_param[0]);
    threadParams[0].threadIdx=0;

    /*Pin camera acquisition thread on core 1*/
    CPU_ZERO(&threadcpu);
    CPU_SET(1, &threadcpu);

    /*creates  the attr to initialize thread 0 */
    rc=pthread_attr_init(&rt_sched_attr[1]);
    rc=pthread_attr_setinheritsched(&rt_sched_attr[1], PTHREAD_EXPLICIT_SCHED);
    rc=pthread_attr_setschedpolicy(&rt_sched_attr[1], SCHED_FIFO);
    
    /*camera acquisition thread 1 to core 1*/
    rc=pthread_attr_setaffinity_np(&rt_sched_attr[1], sizeof(cpu_set_t), &threadcpu);

    /*set the sched_fifo priority to max*/
    rt_param[1].sched_priority=rt_max_prio;
    pthread_attr_setschedparam(&rt_sched_attr[1], &rt_param[1]);
    threadParams[1].threadIdx=1;

    /*put my frame processor on core 1*/
    CPU_ZERO(&threadcpu);
    CPU_SET(1, &threadcpu);

    /*creates the attr to initialize thread 2 */
    rc=pthread_attr_init(&rt_sched_attr[2]);
    rc=pthread_attr_setinheritsched(&rt_sched_attr[2], PTHREAD_EXPLICIT_SCHED);
    rc=pthread_attr_setschedpolicy(&rt_sched_attr[2], SCHED_FIFO);
    
    /*pin the frame processor/ thread 2 to core 1*/
    rc=pthread_attr_setaffinity_np(&rt_sched_attr[2], sizeof(cpu_set_t), &threadcpu);

    /*set the sched_fifo priority to max*/
    rt_param[2].sched_priority=rt_max_prio;
    pthread_attr_setschedparam(&rt_sched_attr[2], &rt_param[2]);
    threadParams[2].threadIdx=2;

    /*put my writeback on core 0 */
    CPU_ZERO(&threadcpu);
    CPU_SET(0, &threadcpu);

    /*creates  the attr to initialize thread 3 */
    rc=pthread_attr_init(&rt_sched_attr[3]);
    rc=pthread_attr_setinheritsched(&rt_sched_attr[3], PTHREAD_EXPLICIT_SCHED);
    rc=pthread_attr_setschedpolicy(&rt_sched_attr[3], SCHED_FIFO);
    
    /*pin the writeback / thread 3 to core 1*/
    rc=pthread_attr_setaffinity_np(&rt_sched_attr[3], sizeof(cpu_set_t), &threadcpu);

    /*set the sched_other priority to 0*/
    rt_param[3].sched_priority=rt_max_prio-1;
    pthread_attr_setschedparam(&rt_sched_attr[3], &rt_param[3]);
    threadParams[3].threadIdx=3;


    LOGINFO("Service threads will run on %d CPU cores\n", 3);

    // Create Service threads which will block awaiting release for:
    // Servcie_1 = RT_MAX, Camera acquisition
    rc=pthread_create(&threads[1], &rt_sched_attr[1], Service_1, (void *)&(threadParams[1]));
    if(rc < 0)
        perror("pthread_create for service 1");
    else
        LOGINFO("pthread_create successful for service 1\n");


    // Service_2 = RT_MAX frame processing
    //
    rc=pthread_create(&threads[2], &rt_sched_attr[2], Service_2, (void *)&(threadParams[2]));
    if(rc < 0)
        perror("pthread_create for service 2");
    else
        LOGINFO("pthread_create successful for service 2\n");


    // Service_3 = best effort, writeback
    //
    rc=pthread_create(&threads[3], &rt_sched_attr[3], Service_3, (void *)&(threadParams[3]));
    if(rc < 0)
        perror("pthread_create for service 3");
    else
        LOGINFO("pthread_create successful for service 3\n");

    
    // Create Sequencer thread, which like a cyclic executive, is highest prio
    LOGINFO("Start sequencer\n");
    threadParams[0].sequencePeriods = SEQ_RUN; /*number of periods needed to run the test*/

    /*printf to console*/
    printf("Starting the test...\n");
    printf("Running the test for %d frames at %dHz, with %d additional frames for startup and shutdown\n", 
        CAPTURE_FRAMES, FREQ, START_UP_FRAMES + LAST_FRAMES);
    printf("Running....\n");

    /*System start time*/
    clock_gettime(CLOCK_MONOTONIC, &start_time);

    // Sequencer = RT_MAX
    //
    rc=pthread_create(&threads[0], &rt_sched_attr[0], Sequencer, (void *)&(threadParams[0]));
    if(rc < 0)
        perror("pthread_create for sequencer service 0");
    else
        LOGINFO("pthread_create successful for sequencer service 0\n");
/*------------------------End of thread creation---------------------------------*/

    human_trigger = false; /*bool for human trigger*/
/*--------------------------Human triggered mode---------------------------------*/
 
    /*Wait for user input to start the sequencer*/
    while(1){
        if(getchar() == '\n') { /*Wait for user input to start the sequencer*/
            human_trigger = true; /*Set the human trigger to true to start the sequencer*/
            sem_post(&semHumanTrigger); /*Signal the human trigger semaphore for the sequencer*/
            sem_post(&semHumanTrigger); /*Signal the human trigger semaphore for the camera*/
            printf("Human trigger activated to start the sequencer...\n");
            LOGINFO("Human trigger activated to start the sequencer...\n");
            break;
        }
    }

    /*Join all threads*/
    for(i=0;i<NUM_THREADS;i++)
        pthread_join(threads[i], NULL);

    /*Get the end time of the test*/
    clock_gettime(CLOCK_MONOTONIC, &end_time);
    delta_t(&end_time, &start_time, &delta_time);
    LOGCRITICAL("Total execution time: %f ms\n", timespec_to_milliseconds(&delta_time));
    printf("Total execution time: %f ms\n", timespec_to_milliseconds(&delta_time));
    LOGCRITICAL("Total frames captured: %d\n", read_frame_count);
    printf("Total frames captured: %d\n", read_frame_count);
    LOGCRITICAL("Total frames written: %d\n", frames_written);
    printf("Total frames written: %d\n", frames_written);
    if(frames_written > 0)
    {
        LOGCRITICAL("Average processing time per frame: %f ms\n", 
            timespec_to_milliseconds(&delta_time) / (double)frames_written);
        printf("Average processing time per frame: %f ms\n", 
            timespec_to_milliseconds(&delta_time) / (double)frames_written);
    }
    else
    {
        LOGCRITICAL("No frames were written, cannot compute average processing time per frame.\n");
        printf("No frames were written, cannot compute average processing time per frame.\n");
    }
    LOGINFO("\nTEST COMPLETE\n");
    printf("\nTEST COMPLETE\n");

    /*Uninitialize the camera device and circular buffers*/
    uninit_device();
    cb_uninit(&inputBuf);
    cb_uninit(&outputBuf);
    return 0;
}

/*------------------------Start of RT Services---------------------------------*/


/* Sequencer = RT_MAX, controls the frame acquisition and processing */
void *Sequencer(void *threadp)
    {
    struct timespec delay_time = {0,33333333L}; // delay for 33.33 msec, 30 Hz
    struct timespec remaining_time;
    struct timespec start_sleep, end_sleep, sleep_delta;
    struct timespec start_seq, end_seq, seq_delta;
    double residual;
    int rc, delay_cnt = 0;
    unsigned long long seqCnt=0;
    threadParams_t *threadParams = (threadParams_t *)threadp;
    bool run_triggered = false;

    /* Sequencer loop, runs for the number of periods specified in threadParams */
    do
    {
        if(!run_triggered){
            sem_wait(&semHumanTrigger); /*Wait for the human trigger semaphore to be posted*/
            run_triggered = true;
        }

        delay_cnt=0;
        residual=0.0;

        clock_gettime(CLOCK_MONOTONIC, &start_sleep);

        do {
            rc = nanosleep(&delay_time, &remaining_time);
            if (rc == -1 && errno == EINTR)
            {
                residual = remaining_time.tv_sec + ((double)remaining_time.tv_nsec 
                / (double)NANOSEC_PER_SEC);
                if(residual > 0.0) LOGINFO("residual=%lf, sec=%d, nsec=%d\n", residual, 
                    (int)remaining_time.tv_sec, (int)remaining_time.tv_nsec);
                delay_cnt++;
            }
            else if (rc < 0)
            {
                perror("Sequencer nanosleep");
                break;
            }
            else
            {
                residual = 0.0;
            }
        } while((residual > 0.0) && (delay_cnt < 100));
        seqCnt++; /*increment the sequencer count*/

        if (rc < 0 && errno != EINTR) {
            break;
        }

        clock_gettime(CLOCK_MONOTONIC, &end_sleep);
        delta_t(&end_sleep, &start_sleep, &sleep_delta);
        LOGINFO("Sequencer cycle %llu sleep execution time: %f ms\n", seqCnt, 
            timespec_to_milliseconds(&sleep_delta));

        clock_gettime(CLOCK_MONOTONIC, &start_seq);

        if((seqCnt % PROC_FREQ) == 0) sem_post(&semS1); /* Release Service_1 every 1/30th of a second */
        if((seqCnt % PROC_FREQ_2) == 0) sem_post(&semS2); /*Run at 1hz, every 30th cycle of the sequencer */
        if((seqCnt % PROC_FREQ_3) == 0) sem_post(&semS3); /*Run at 1hz, every 30th cycle of the sequencer */

        clock_gettime(CLOCK_MONOTONIC, &end_seq);
        delta_t(&end_seq, &start_seq, &seq_delta);
        LOGINFO("Sequencer cycle %llu work execution time: %f ms\n", seqCnt, 
            timespec_to_milliseconds(&seq_delta));

    } while(!abortTest && (seqCnt < threadParams->sequencePeriods));

    abortS1=TRUE; abortS2=TRUE; abortS3=TRUE;
    sem_post(&semS1);sem_post(&semS2);sem_post(&semS3);

    pthread_exit((void *)0);
}

/* Service_1 = RT_MAX, Camera acquisition and queueing into input buffer */
void *Service_1(void *threadp)
{
    (void)threadp; 
    int rc = 0;
    unsigned long long S1Cnt = 0;
    bool run_triggered = false;


    /* Wait for the human trigger to start capturing frames */
    if(!run_triggered){
        sem_wait(&semHumanTrigger); /*Wait for the human trigger semaphore to be posted*/
        run_triggered = true;
        if(start_capturing() < 0) {
            perror("start_capturing");
            return NULL;
        } /*Start capturing frames from the camera after human trigger*/
    }

    while(!abortS1)
    {
        sem_wait(&semS1);
        if(abortS1) break;
        
        /*read a frame from the camera*/
        /*logging done internal to the camera driver*/
        rc = select_read_frame();
        if(rc == -1) {
            continue; // Skip this cycle if frame read failed
        }
        S1Cnt++;    
    }
    pthread_exit((void *)0);
}

frame_t processing_frame[3]; /*Global frame for processing*/
/* Service_2 = RT_MAX, Frame processing */
frame_t *selected_frame; /*Global frame for processing*/
int processed_frames = 0; /*Global counter for frames written to disk*/

void *Service_2(void *threadp) {
    (void)threadp;
    unsigned long long S2Cnt = 0;
    int frames_collected = 0;
    struct timespec t_start, t_end, t_delta;
    struct timespec t_start_proc, t_end_proc, t_delta_proc;
    struct timespec time_in_flight, time_in_flight_delta;

    while(!abortS2) {
        sem_wait(&semS2);
        if(abortS2) break;
        S2Cnt++;

        /*Get the current time for logging*/
        clock_gettime(CLOCK_MONOTONIC, &t_start);
        clock_gettime(CLOCK_MONOTONIC, &t_start_proc);

        frames_collected = 0;
        for(int i = 0; i < 3; i++) {
            if(abortS2) {
                break;
            }
            if(cb_try_dequeue(&inputBuf, &processing_frame[i]) == -1) {
                LOGINFO("Service_2: Dequeue failed for frame %d\n", i);
                continue;
            }
            frames_collected++;
        }

        clock_gettime(CLOCK_MONOTONIC, &t_end_proc);
        delta_t(&t_end_proc, &t_start_proc, &t_delta_proc);
        LOGINFO("Service_2: Frame inputbuffer dequeue / processing execution time: %f ms, Number of collected frames: %d\n", 
            timespec_to_milliseconds(&t_delta_proc), frames_collected);

        clock_gettime(CLOCK_MONOTONIC, &t_start_proc); /*log the time of the frame read*/
        switch(frames_collected) {
            case 3:
                selected_frame = &processing_frame[1];
                yuyv2gray(selected_frame, RAW_FRAME_SIZE);
#if (FEATURE_ENABLED == 1)
                yy_neg(selected_frame, FRAME_SIZE);
#endif
                break;
            case 2:
            case 1:
                selected_frame = &processing_frame[0];
                yuyv2gray(selected_frame, RAW_FRAME_SIZE);
#if (FEATURE_ENABLED == 1)
                yy_neg(selected_frame, FRAME_SIZE);
#endif 
                break;
            default:
                LOGINFO("Service_2: No frames available for processing\n");
                selected_frame = NULL;
                break;
        }

        clock_gettime(CLOCK_MONOTONIC, &t_end_proc);
        delta_t(&t_end_proc, &t_start_proc, &t_delta_proc);
        LOGINFO("Service_2: Frame transformation execution time: %f ms\n", timespec_to_milliseconds(&t_delta_proc));

        clock_gettime(CLOCK_MONOTONIC, &t_start_proc); /*log the time of the frame read*/

        if(selected_frame != NULL) {
            selected_frame->frame_number = processed_frames; /*Assign the frame number to the selected frame*/
        }

        if(processed_frames < (CAPTURE_FRAMES+1) && selected_frame != NULL) {
            /*Enqueue the processed frame into the output buffer*/
            if(cb_enqueue(&outputBuf, selected_frame) == -1) {
                LOGINFO("Service_2: Enqueue failed for processed frame\n");
            } else {
                processed_frames++;
            }
        } else if(processed_frames >= CAPTURE_FRAMES+1) {
            LOGINFO("Service_2: Maximum frames written reached, skipping enqueue\n");
            abortS2 = TRUE; // Set abort flag to exit the loop
        }


#if (ADDITIONAL_WORKLOAD_ENABLED == 1)
        burn_cpu_fibonacci(29900000);
#endif

        clock_gettime(CLOCK_MONOTONIC, &t_end_proc);
        delta_t(&t_end_proc, &t_start_proc, &t_delta_proc);
        LOGINFO("Service_2: Frame outputBuf enqueue execution time: %f ms\n", timespec_to_milliseconds(&t_delta_proc));

    
        clock_gettime(CLOCK_MONOTONIC, &t_end);
        delta_t(&t_end, &t_start, &t_delta);
        LOGINFO("Service_2: Frame %d Total execution time: %f ms\n", processed_frames-1, timespec_to_milliseconds(&t_delta));

        if(selected_frame != NULL) {
            clock_gettime(CLOCK_MONOTONIC, &time_in_flight);
            delta_t(&time_in_flight, &selected_frame->timestamp, &time_in_flight_delta);
            LOGINFO("Frame %d time in flight: %f ms\n", selected_frame->frame_number, timespec_to_milliseconds(&time_in_flight_delta));
        }
    }
    pthread_exit((void *)0);
}


frame_t writeback_frame; /*Global frame for writeback*/
void *Service_3(void *threadp)
{
    (void)threadp;
    /*Used to log timing jitter and for syslog analysis*/
    struct timespec t_start, t_end, t_delta;
    struct timespec t_start_wb_proc, t_end_wb_proc, t_wb_proc_delta;
    unsigned long long S3Cnt=0;

    while(!abortS3)
    {
        sem_wait(&semS3);
        if(abortS3) break;

        clock_gettime(CLOCK_MONOTONIC, &t_start); /*log the time of the frame read*/

        /*log timing of writeback*/
        clock_gettime(CLOCK_MONOTONIC, &t_start_wb_proc);
        if(cb_try_dequeue(&outputBuf, &writeback_frame))
        {
            LOGINFO("Service_3: Dequeue failed\n");
            continue;
        }
        S3Cnt++;
        clock_gettime(CLOCK_MONOTONIC, &t_end_wb_proc);
        delta_t(&t_end_wb_proc, &t_start_wb_proc, &t_wb_proc_delta);
        LOGINFO("Dequeue Frame:%d cycle %llu from outputBuf execution time: %f ms\n", 
            writeback_frame.frame_number, S3Cnt, timespec_to_milliseconds(&t_wb_proc_delta));

        /*log timing of writeback*/
        clock_gettime(CLOCK_MONOTONIC, &t_start_wb_proc);
        dump_pgm(&writeback_frame, FRAME_SIZE, writeback_frame.frame_number, &writeback_frame.timestamp); /*dump image with frame number and 
        its original acq time*/

        if(frames_written >= CAPTURE_FRAMES+1) {
            LOGINFO("Service_3: Final frame written, shutting down pipeline\n");
            abortTest = TRUE;
            abortS1 = TRUE;
            abortS2 = TRUE;
            abortS3 = TRUE;
            sem_post(&semS1);
            sem_post(&semS2);
            sem_post(&semS3);
            break;
        }

        /*log timing of writeback*/
        clock_gettime(CLOCK_MONOTONIC, &t_end_wb_proc);
        delta_t(&t_end_wb_proc, &t_start_wb_proc, &t_wb_proc_delta);
        LOGINFO("Writeback Frame: %d cycle %llu execution time: %f ms\n", writeback_frame.frame_number, S3Cnt,
            timespec_to_milliseconds(&t_wb_proc_delta));

        clock_gettime(CLOCK_MONOTONIC, &t_end);
        delta_t(&t_end, &t_start, &t_delta);
        LOGINFO("Service_3: Frame %d Total execution time: %f ms\n", writeback_frame.frame_number, 
            timespec_to_milliseconds(&t_delta));
    }
    pthread_exit((void *)0);
}

/*print_scheduler*/
void print_scheduler(void)
{
    int schedType;

    schedType = sched_getscheduler(getpid());

    switch(schedType)
    {
        case SCHED_FIFO:
            LOGINFO("Pthread Policy is SCHED_FIFO\n");
            break;
        case SCHED_OTHER:
            LOGINFO("Pthread Policy is SCHED_OTHER\n"); exit(-1);
            break;
        case SCHED_RR:
            LOGINFO("Pthread Policy is SCHED_RR\n"); exit(-1);
            break;
        default:
            LOGINFO("Pthread Policy is UNKNOWN\n"); exit(-1);
    }
}

/*burn_cpu_fibonacci*/
void burn_cpu_fibonacci(unsigned int iterations) {
    volatile unsigned int a = 0, b = 1, next = 0;
    for (unsigned int i = 0; i < iterations; i++) {
        next = a + b;
        a = b;
        b = next;
    }
}
