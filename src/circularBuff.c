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

/*include libraries / other headers*/
#include "circularBuff.h"
#include <errno.h>
/**
 * @brief Initializes a circular buffer.
 *
 * This function initializes a circular buffer for storing video frames.
 *
 */
void cb_init(circular_buffer_t *cb)
{
    if(cb == NULL)
    {
    return;
    }
    
    cb->read = 0;
    cb->write = 0;
    cb->count = 0;
    
    /*initialize buffer slots to zero */
    memset(cb->bufferSlots, 0, sizeof(cb->bufferSlots));


    /*Initialize mutex and semaphores */
    pthread_mutex_init(&cb->mutex, NULL);
    sem_init(&cb->not_empty, 0, 0);
    sem_init(&cb->not_full, 0, CB_SIZE);
}

/**
 * @brief uninitializes a circular buffer.
 *
 * This function uninitializes a circular buffer for storing video frames.
 *
 */
void cb_uninit(circular_buffer_t *cb)
{
    if(cb == NULL)
    {
    return;
    }
    
    cb->read = 0;
    cb->write = 0;
    cb->count = 0;

    /*De-initialize mutex and semaphores */
    pthread_mutex_destroy(&cb->mutex);
    sem_destroy(&cb->not_empty);
    sem_destroy(&cb->not_full);
}

/**
 * @brief Enqueues a frame into the circular buffer.
 *
 * This function enqueues a frame into the circular buffer.
 *
 * @param cb Pointer to the circular buffer.
 * @param frame The frame to enqueue.
 * @return 0 on success, -1 on failure.
 */
int cb_enqueue(circular_buffer_t *cb, frame_t *frame){

    if(cb == NULL || frame == NULL)
    {
    return -1;
    }

    /*wait on sem(&cb->not_full)*/
    sem_wait(&cb->not_full);
    
    /*lock the mutex to add data to the CB*/
    pthread_mutex_lock(&cb->mutex);
    
    /*copy the frame into the ring / circular buffer*/
    memcpy(&cb->bufferSlots[cb->write & CB_MASK], frame, sizeof(frame_t));
    
    /*uses bitwise trick based on cb size being a power of 2 */
    cb->write = (cb->write + 1); 
    cb->count++;

    /*Unlock mutex*/
    pthread_mutex_unlock(&cb->mutex);

    /*post on sem(not_empty)*/
    sem_post(&cb->not_empty);
    return 0;
}

/**
 * @brief Dequeues a frame from the circular buffer.
 *
 * This function dequeues a frame from the circular buffer.
 *
 * @param cb Pointer to the circular buffer.
 * @param frame Pointer to the frame to dequeue.
 * @return 0 on success, -1 on failure.
 */
int cb_dequeue(circular_buffer_t *cb, frame_t *frame){

      if(cb == NULL || frame == NULL)
    {
    return -1;
    }

    /*wait for the buffer to not be empty, if 0 entries then not_empty would be
    false*/
    sem_wait(&cb->not_empty);

    /*lock the mutex to remove data from the CB*/
    pthread_mutex_lock(&cb->mutex);

    /*copy the frame from the ring / circular buffer*/
    memcpy(frame, &cb->bufferSlots[cb->read & CB_MASK], sizeof(frame_t));

    /*uses bitwise trick based on cb size being a power of 2 */
    cb->read = (cb->read + 1);
    cb->count--;
    
    /*unlock the mutex*/
    pthread_mutex_unlock(&cb->mutex);
    /*post on the sem(&cb->not_full) since we are taking from the buffer */
    sem_post(&cb->not_full);
    return 0;
}

int cb_try_dequeue(circular_buffer_t *cb, frame_t *frame)
{
    if(cb == NULL || frame == NULL)
    {
        return -1;
    }

    if(sem_trywait(&cb->not_empty) != 0)
    {
        return -1;
    }

    pthread_mutex_lock(&cb->mutex);

    memcpy(frame, &cb->bufferSlots[cb->read & CB_MASK], sizeof(frame_t));
    cb->read = (cb->read + 1);
    cb->count--;

    pthread_mutex_unlock(&cb->mutex);
    sem_post(&cb->not_full);
    return 0;
}
