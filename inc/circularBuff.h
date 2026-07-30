/*
 * circularBuff.h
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

 #ifndef CIRCULARBUFF_H
 #define CIRCULARBUFF_H
 #define _POSIX_C_SOURCE 200809L

/*include libraries / other headers*/
#include <stddef.h>
#include <pthread.h>
#include <semaphore.h>
#include "v4l2.h"
#include "colorSpace.h"
#include <string.h>

/*Defines used across c files*/
#define CB_SIZE (64) /*make sure it is a power of 2*/
#define CB_MASK (CB_SIZE - 1)

/*enumerations and strucs used across different source files*/
typedef struct{
    unsigned char frame_data[RAW_FRAME_SIZE];
    int frame_number;
    struct timespec timestamp;
}frame_t;

/**
 * @brief Defines a circular buffer for storing video frames.
 */
typedef struct{
    frame_t bufferSlots[CB_SIZE];
    size_t read;
    size_t write;
    size_t count;
    sem_t not_empty;
    sem_t not_full;
    pthread_mutex_t mutex;
} circular_buffer_t;

/**
 * @brief Initializes a circular buffer.
 *
 * This function initializes a circular buffer for storing video frames.
 *
 */
void cb_init(circular_buffer_t *cb);

/**
 * @brief uninitializes a circular buffer.
 *
 * This function uninitializes a circular buffer for storing video frames.
 *
 */
void cb_uninit(circular_buffer_t *cb);

/**
 * @brief Enqueues a frame into the circular buffer.
 *
 * This function enqueues a frame into the circular buffer.
 *
 * @param cb Pointer to the circular buffer.
 * @param frame The frame to enqueue.
 * @return 0 on success, -1 on failure.
 */
int cb_enqueue(circular_buffer_t *cb, frame_t *frame);

/**
 * @brief Dequeues a frame from the circular buffer.
 *
 * This function dequeues a frame from the circular buffer.
 *
 * @param cb Pointer to the circular buffer.
 * @param frame Pointer to the frame to dequeue.
 * @param frame Pointer to the frame to dequeue.
 * @return 0 on success, -1 on failure.
 */
int cb_dequeue(circular_buffer_t *cb, frame_t *frame);

/**
 * @brief Attempts to dequeue a frame without blocking.
 *
 * This function returns immediately if the buffer is empty.
 *
 * @param cb Pointer to the circular buffer.
 * @param frame Pointer to the frame to dequeue.
 * @return 0 on success, -1 if buffer is empty or arguments are invalid.
 */
int cb_try_dequeue(circular_buffer_t *cb, frame_t *frame);

#endif /* CIRCULARBUFF_H */   