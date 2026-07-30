#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
/*
 * v4l2.h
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

#ifndef V4L2_H
#define V4L2_H

/*include libraries / other headers*/
#include <stddef.h>

/*Defines used across c files*/
#define HRES 640
#define VRES 480
#define HRES_STR "640"
#define VRES_STR "480"
#define NUM_REQ_BUF (6)
#define MIN_REQ_BUF (2)
#define PIXELS (HRES * VRES)
#define RAW_FRAME_SIZE (PIXELS*2)
#define FRAME_SIZE (PIXELS) 

/*Interface*/
extern struct buffer          *buffers;
extern unsigned int     n_buffers;
extern struct v4l2_requestbuffers req;
extern struct v4l2_format fmt;
extern int read_frame_count;
/*meta data for the allocated buffers in kernel space*/
struct buffer
{
        void *start;
        size_t length;      
};

/*------------------------Open / close--------------------------------*/
/*helper functions that should not be visible to any other file except
 * the .c where they are statically defined*/
/**
 * @brief Opens the video capture device and verifies that it is a character device.
 *
 * This function checks whether the configured device path exists and is a
 * character device. If valid, it opens the device in read/write mode with
 * non-blocking I/O and stores the file descriptor in the global variable.
 *
 * @note Exits the program on failure if the device cannot be identified,
 * is not a character device, or cannot be opened.
 */
//void open_device(void);

/**
 * @brief Closes the video capture device
 * 
 * This function closes the file descriptor and then checks whether this
 * occurred successfully.
 * 
 * @note Exists the program on failure, if not then sets fd prior to 
 * returning. 
 * 
 */
//void close_device(void);

/*------------------------Inits / Uninits-----------------------------*/

/**
 * @brief Initializes the C270 camera.
 * 
 * Queries the camera to check capabilities such as video capture and 
 * streaming modes. Optionally sets a format and calls the init_mmap 
 * to initialize the input buffers. 
 * 
 * @note open_device must be called prior to init_device, afterwards
 * the input buffers will be ready, mmap is used, which specifies that the
 * kernel will own and allocate the memory buffers in kernel space 
 */
int init_device(void);

/**
 * @brief Initializes the request buffers used with the C270 camera.
 * 
 * Starts by populating the v4l2_requestbuffers struct and requesting the
 * number of buffers specified by count, with type and memory type specified
 * as well.  
 * 
 * @note xioctl VIDIOC_REQBUFS is best effort, it will try to supply the 
 * number of buffers request, but if there is insufficient memory, it will
 * allocate what it can. A min of 2 buffers is needed. The memory buffers 
 * are located in kernel space and following allocation are mapped to userspace
 * thru the use of a a metadata array called buffers.  
 */
//void init_mmap(void); //removed since it is a helper function that should not be visible

/**
 * @brief Unitializes the C270 camera.
 * 
 * Deallocates the memory buffers that were previously allocated
 * in the init_mmap() function call.
 * 
 * @note uninit_device, relies on munmap(); 
 */
void uninit_device(void);

/*------------------------Start / Stop--------------------------------*/
/**
 * @brief Starts the C270 camera video stream.
 * 
 * Queues all the allocated memory buffers and then enables the capture 
 * to begin. If successful begins to fill the buffers with acquired frames.
 * Takes a pointer to a buf_type.
 * 
 * @note sets type to V4L2_BUF_TYPE_VIDEO_CAPTURE which is then used with
 * VIDIOC_STREAMON 
 */
int start_capturing(void);

/**
 * @brief Stops the C270 camera video stream.
 *  * 
 * @note sets type to V4L2_BUF_TYPE_VIDEO_CAPTURE which is then used with
 * VIDIOC_STREAMOFF 
 */
void stop_capturing(void);

/*-----------------------------read-----------------------------------*/
/**
 * @brief Reads a frame of data that is stored from the C270 camera video stream.
 *  * 
 * @note This function will take care of copying the meta data for the kernel
 * space allocated queue into userspace. 
 * 
 * @return provides an integer indicating the success or failure of the operation
 */
int read_frame(void);

/*-----------------------------read-----------------------------------*/
/**
 * @brief Timed wait for a frame read from the C270 camera video stream.
 *  * 
 * @note This function will attempt to read a frame from the camera with a timeout. If a frame
 * is available, it will be copied into a global buffer. If no frame is available within the
 *  specified timeout, the function will return an error. 
 * 
 * @return provides an integer indicating the success or failure of the operation
 */
int select_read_frame(void);

/*--------------------------Error reporting---------------------------*/
/**
 * @brief fprint to stderror with errno
 * 
 * @note Following the fprint to stderror the function will exit with
 * the a failing exit status EXIT_FAILURE
 */
void errno_exit(const char *s);

#endif /*V4L2_H*/











































