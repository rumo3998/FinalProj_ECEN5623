/*
 * main.h
 * 
 * Copyright 2026  <raspberry-ruben@raspberrypi>
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 * 
 * 
 */
/*Include header files for main.c*/
#include <semaphore.h>
#include <pthread.h>
#include "circularBuff.h"
#include <time.h>

#ifndef MAIN_H
#define MAIN_H

#define USEC_PER_MSEC (1000)
#define NANOSEC_PER_SEC (1000000000)
#define TRUE (1)
#define FALSE (0)

// Total thread execution handles: Sequencer + Camera Worker + Service_1 + Service_2
#define NUM_THREADS (4) 
#define NUM_CPU_CORES (4)

/*--------------------------Compilation Directives-----------------------------*/
#define FRAME_MODE (1) /*Change this to change the number of frames to capture*/
/*Select the number of frames to capture*/
#if (FRAME_MODE == 1)
    #define CAPTURE_FRAMES (180)
#elif (FRAME_MODE == 2)
    #define CAPTURE_FRAMES (1800)
#endif

/*Finish configuration of frames to capture, note additional frames are included
since these will need to be dropped since the camera initialization is delayed*/
#define START_UP_FRAMES (30)
#define LAST_FRAMES (1)
#define FRAMES_TO_ACQUIRE (START_UP_FRAMES + LAST_FRAMES + CAPTURE_FRAMES)

#define SEQ_FREQ (30) 
#define FREQ_1HZ (1)
#define FREQ_10HZ (10)


#define CAPTURE_MODE (1) /*This is the 1Hz mode*/
#if (CAPTURE_MODE == 1)
    #define FREQ (FREQ_1HZ)
    #define SEQ_RUN ((FRAMES_TO_ACQUIRE) * (SEQ_FREQ) / (FREQ))
    #define PROC_FREQ (10) /*Run Service_1 at 3Hz, every 10th cycle of the sequencer */
    #define PROC_FREQ_2 (30) /*Run Service_2 at 1Hz, every 30th cycle of the sequencer */
    #define PROC_FREQ_3 (30) /*Run Service_3 at 1Hz, every 30th cycle of the sequencer */
#elif (CAPTURE_MODE == 2) /*This is the 10Hz mode*/
    #define FREQ (FREQ_10HZ)
    #define SEQ_RUN ((FRAMES_TO_ACQUIRE) * (SEQ_FREQ) / (FREQ))
    #define PROC_FREQ (1) /*Run Service_1 at 30Hz, since it mods the seqcnt */
    #define PROC_FREQ_2 (3) /*Run Service_2 at 10Hz, every 3rd cycle of the sequencer */
    #define PROC_FREQ_3 (3) /*Run Service_3 at 10Hz, every 3rd cycle of the sequencer */
#endif

#define FEATURE_ENABLED (0)
#define ADDITIONAL_WORKLOAD_ENABLED (0)

/*--------------------------End of Compilation Directives-----------------------*/

/*-------------------------------GLOBAL Variables-------------------------------*/
extern volatile int abortTest;
extern volatile int abortS1;
extern volatile int abortS2;
extern volatile int abortS3;
extern sem_t semS1;
extern sem_t semS2;
extern sem_t semS3; 
extern circular_buffer_t inputBuf;
extern circular_buffer_t outputBuf;
extern circular_buffer_t diffBuf;
extern struct timespec start_time;
extern struct timespec end_time;
extern struct timespec t_start;
extern struct timespec t_end;
extern struct timespec t_delta;
extern unsigned char processing_buffer[1280*960]; /*Global buffer for storing a frame of data*/



#endif /* UTILITIES_H */
