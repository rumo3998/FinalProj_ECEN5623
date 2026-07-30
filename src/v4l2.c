#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
/*
 * v4l2.c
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
#include <stdio.h>
#include <string.h>
#include <sys/stat.h> /*describes the device on which the file resides*/
#include <stdbool.h> 
#include <sys/mman.h>
#include <syslog.h>
#include <stdlib.h>
#include <assert.h>
#include <fcntl.h>    /* low-level i/o */
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>
#include <time.h>


/*include header file, provides function prototypes and defines
 *various data types such as structs and enums*/
#include "v4l2.h"
#include "colorSpace.h"
#include "circularBuff.h"
#include "logger.h"
#include "main.h"
#include "timeUtil.h"

/*Defines*/
#define CLEAR(x) memset(&(x), 0, sizeof(x))

/*Declaration and or initialization*/
static char dev_name[] = "/dev/video0";
bool fmt_forced = true;
int fd = -1;
struct buffer          *buffers;
unsigned int     n_buffers;
struct v4l2_requestbuffers req;
struct v4l2_format fmt;
struct v4l2_buffer frame_buf;
int read_frame_count = -START_UP_FRAMES; /*Start counting frames after the startup frames have been dropped*/
frame_t *frame; /*frame pointer*/
struct timespec t_start, t_end, t_delta;

/*---------------------Helper functions-------------------------------*/

/**
 * @brief Wrapper for ioctl to repeatedly try syscall even if interrupted.
 * 
 *
 * Does low level system calls to the video capture device.
 * This function provides the communication channel to the kernel driver.
 *
 * @note Will retry if errno indicates a fail due to interrupt otherwise
 * it will exit the program on failure for other error types
 */
static int xioctl(int fh, int request, void *arg)
{
        int r;

        do 
        {
            r = ioctl(fh, request, arg);

        } while (-1 == r && EINTR == errno);

        return r;
}

/**
 * @brief fprint to stderror with errno
 * 
 * @note Following the fprint to stderror the function will exit with
 * the a failing exit status EXIT_FAILURE
 */
void errno_exit(const char *s)
{
        fprintf(stderr, "%s error %d, %s\n", s, errno, strerror(errno));
        exit(EXIT_FAILURE);
}

/* forward declaration for the helper used below */
static void init_mmap(void);

/*------------------------Open / close--------------------------------*/
/**
 * @brief Opens the video capture device and verifies that it is a character
 * device.
 *
 * This function checks whether the configured device path exists and is a
 * character device. If valid, it opens the device in read/write mode with
 * non-blocking I/O and stores the file descriptor in the global variable.
 *
 * @note Exits the program on failure if the device cannot be identified,
 * is not a character device, or cannot be opened. static / private to this file
 */
static int open_device(void){	
	
	/*structure that is populated w/ the description of the device
	 * on where the file resides*/
        struct stat st; 
	
	/*-1 on error, 0 on success with the info being added in stat buff*/
        if (-1 == stat(dev_name, &st)) { 
                fprintf(stderr, "Cannot identify '%s': %d, %s\n",
                         dev_name, errno, strerror(errno));
                return -1;
        }
	
	/*check if the file is pointing to anything other than a file that
	 * is written in distinct bytes / characters.*/
        if (!S_ISCHR(st.st_mode)) {
                fprintf(stderr, "%s is no device\n", dev_name);
                return -1;
        }
	
	/*open file /dev/video0 and have it set with nonblocking reads*/
        fd = open(dev_name, O_RDWR /* required */ | O_NONBLOCK, 0);

        if (-1 == fd) {
                fprintf(stderr, "Cannot open '%s': %d, %s\n",
                         dev_name, errno, strerror(errno));
                return -1;
        }

        return 0;
}

/**
 * @brief Closes the video capture device
 * 
 * This function closes the file descriptor and then checks whether this
 * occurred successfully.
 * 
 * @note Exists the program on failure, if not then sets fd prior to 
 * returning. static / private to this file
 * 
 */
static void close_device(void)
{
        if (-1 == close(fd))
                errno_exit("close");

        fd = -1;
}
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
int init_device(void){
	/*call to open_device*/
	if (open_device() != 0) {
		return -1;
	}
	
	/*populates a struct w/ capabilities, then */
	struct v4l2_capability cap;
	/*describes the cropping capture api, for a given buf type*/
	struct v4l2_cropcap cropcap;
	/*used with s/g_crop for the active crop region */
	struct v4l2_crop crop;
	unsigned int min;
	
	/*check for v4l2 device and that video capture is supported*/
	if (-1 == xioctl(fd, VIDIOC_QUERYCAP, &cap))
	{
		if (EINVAL == errno) {
			fprintf(stderr, "%s is no V4L2 device\n",
				dev_name);
			close_device();
			return -1;
		}
        else{
                fprintf(stderr, "VIDIOC_QUERYCAP error %d, %s\n", errno, strerror(errno));
                close_device();
                return -1;
        }
	}

	if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE))
	{
		fprintf(stderr, "%s is no video capture device\n",
			 dev_name);
		close_device();
		return -1;
	}
	
	/*Ensure the camera supports streaming*/
	if (!(cap.capabilities & V4L2_CAP_STREAMING))
	{
		fprintf(stderr, "%s does not support streaming i/o\n",
                         dev_name);
                close_device();
                return -1;
	}

	/* Select video input, video standard and tune here. */


	CLEAR(cropcap);
    
	/*checks the video cap buf type capabilities and modifies cropcap
	* following that it sets crop to a v4l2 buf type video cap with 
	* default rectangle
	* */
	cropcap.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	
	if (0 == xioctl(fd, VIDIOC_CROPCAP, &cropcap))
	{
		crop.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		crop.c = cropcap.defrect; /* reset to default */

		if (-1 == xioctl(fd, VIDIOC_S_CROP, &crop))
		{
			switch (errno)
			{
				case EINVAL:
				/* Cropping not supported. */
				break;
				default:
				/* Errors ignored. */
				break;
			}
		}
	}
	else
	{
		/* Errors ignored. */
	}

	/* clear out the v4l2_format struct and then set it to a 
	* v4l2 buf type video capture     *
	* */
	CLEAR(fmt);
	fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

	if (fmt_forced)
	{
		LOGINFO("FORCING FORMAT\n");
		fmt.fmt.pix.width = HRES;
		fmt.fmt.pix.height = VRES;

        /*Specify the Pixel Coding Format here, then specify that the 
	 * video format will not be interlaced by setting field to none*/
		fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
		fmt.fmt.pix.field       = V4L2_FIELD_NONE;
	
		/*set the video format*/
		if (-1 == xioctl(fd, VIDIOC_S_FMT, &fmt)) {
			fprintf(stderr, "VIDIOC_S_FMT error %d, %s\n", errno, strerror(errno));
			close_device();
			return -1;
		}

		/* Note VIDIOC_S_FMT may change width and height. */
	}
	else
	{
		LOGINFO("ASSUMING FORMAT\n");
		/* Preserve original settings as set by v4l2-ctl for example */
		if (-1 == xioctl(fd, VIDIOC_G_FMT, &fmt)) {
			fprintf(stderr, "VIDIOC_G_FMT error %d, %s\n", errno, strerror(errno));
			close_device();
			return -1;
		}
	}

	/* Buggy driver paranoia. */
	min = fmt.fmt.pix.width * 2;
	if (fmt.fmt.pix.bytesperline < min)
		fmt.fmt.pix.bytesperline = min;
	min = fmt.fmt.pix.bytesperline * fmt.fmt.pix.height;
	if (fmt.fmt.pix.sizeimage < min)
		fmt.fmt.pix.sizeimage = min;
	
	/*Initialize the request buffers to be used with the c270 camera*/
	init_mmap();
	return 0;
}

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
 * thru the use of a a metadata array called buffers. static / private to this file 
 */
static void init_mmap(void)
{
        

        CLEAR(req);

        req.count = NUM_REQ_BUF;
        req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        req.memory = V4L2_MEMORY_MMAP;

        /*request buffers for v4l2 video capture*/
	if (-1 == xioctl(fd, VIDIOC_REQBUFS, &req)) 
        {
                if (EINVAL == errno) 
                {
                        fprintf(stderr, "%s does not support "
                                 "memory mapping\n", dev_name);
                        exit(EXIT_FAILURE);
                } else 
                {
                        errno_exit("VIDIOC_REQBUFS");
                }
        }

        /*system call to reqbufs is not guaranteed to provide req buf
	 * check that sufficient qtys were allocated*/
	if (req.count < MIN_REQ_BUF) 
        {
                fprintf(stderr, "Insufficient buffer memory on %s\n", dev_name);
                exit(EXIT_FAILURE);
        }

        buffers = calloc(req.count, sizeof(*buffers));

        if (!buffers) 
        {
                fprintf(stderr, "Out of memory\n");
                exit(EXIT_FAILURE);
        }

        /*cycle thru the number of allocated buffers which are >2 and create
	 * a mapping to user space with meta data*/
	for (n_buffers = 0; n_buffers < req.count; ++n_buffers) {
                struct v4l2_buffer buf;

                CLEAR(buf);

                buf.type        = V4L2_BUF_TYPE_VIDEO_CAPTURE;
                buf.memory      = V4L2_MEMORY_MMAP;
                buf.index       = n_buffers;

                if (-1 == xioctl(fd, VIDIOC_QUERYBUF, &buf))
                        errno_exit("VIDIOC_QUERYBUF");

                buffers[n_buffers].length = buf.length;
                buffers[n_buffers].start =
                        mmap(NULL /* start anywhere */,
                              buf.length,
                              PROT_READ | PROT_WRITE /* required */,
                              MAP_SHARED /* recommended */,
                              fd, buf.m.offset);

                if (MAP_FAILED == buffers[n_buffers].start)
                        errno_exit("mmap");
        }
}

/**
 * @brief Unitializes the C270 camera.
 * 
 * Deallocates the memory buffers that were previously allocated
 * in the init_mmap() function call.
 * 
 * @note uninit_device, relies on munmap(); 
 */
void uninit_device(void)
{
        unsigned int i;
        for (i = 0; i < n_buffers; ++i)
	{
		if (-1 == munmap(buffers[i].start, buffers[i].length))
			errno_exit("munmap");
        }
	
	/*frees the req memory buffers and then closes the file descriptor
	 * /dev/video0*/
        free(buffers);
	close_device();	
}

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
int start_capturing(void)
{
	unsigned int i;
	enum v4l2_buf_type type;
	
	/*queues all the alocated buffers*/	
	for (i = 0; i < n_buffers; ++i) 
	{
		LOGCRITICAL("allocated buffer %d\n", i);
		struct v4l2_buffer buf;

		CLEAR(buf);
		buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
		buf.memory = V4L2_MEMORY_MMAP;
		buf.index = i;

		if (-1 == xioctl(fd, VIDIOC_QBUF, &buf)) {
			fprintf(stderr, "VIDIOC_QBUF error %d, %s\n", errno, strerror(errno));
			return -1;
		}
	}
	
	/*turns on the video stream*/
	type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	if (-1 == xioctl(fd, VIDIOC_STREAMON, &type)) {
		fprintf(stderr, "VIDIOC_STREAMON error %d, %s\n", errno, strerror(errno));
		return -1;
	}
	return 0;
}

/**
 * @brief Stops the C270 camera video stream.
 *  * 
 * @note sets type to V4L2_BUF_TYPE_VIDEO_CAPTURE which is then used with
 * VIDIOC_STREAMOFF 
 */
void stop_capturing(void)
{
	enum v4l2_buf_type type;
	type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
	
	if (-1 == xioctl(fd, VIDIOC_STREAMOFF, &type))
		errno_exit("VIDIOC_STREAMOFF");	
}

/*-----------------------------read-----------------------------------*/
/**
 * @brief Reads a frame of data that is stored from the C270 camera video stream.
 *  * 
 * @note This function will take care of copying the meta data for the kernel
 * space allocated queue into userspace. 
 * 
 * @return pointer to the buffer containing the frame data and an int representing
 * the success of the operation
 */
int read_frame(void)
{
    int rc;
    CLEAR(frame_buf);
    frame_buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    frame_buf.memory = V4L2_MEMORY_MMAP;
	

	rc = xioctl(fd, VIDIOC_DQBUF, &frame_buf);

    if (rc < 0) {
        if (errno == EAGAIN || errno == EINTR) {
            return -1; // Safe recovery path: driver is still exposing a frame
        } else {
            errno_exit("VIDIOC_DQBUF catastrophic failure");
        }
    }

	/*Enqueue the frame into the input circular buffer*/
	if(read_frame_count >= 0) {
		frame = (frame_t *)buffers[frame_buf.index].start;
	}

	/*Keep track of the number of frames read*/
	read_frame_count++;

    return 0; // Return success safely
}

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
int select_read_frame(void){
	
	fd_set fds;
	struct timeval tv;
	int rc;
	frame_t captured_frame;

	FD_ZERO(&fds);
	FD_SET(fd, &fds);

	/* Set timeout to 2 seconds */
	tv.tv_sec = 2;
	tv.tv_usec = 0;

	/*check to see if the camera is ready to read from*/
	rc = select(fd + 1, &fds, NULL, NULL, &tv);

	if (rc == -1) {
		if (errno == EINTR) {
			return -1; // Interrupted by signal, safe to retry
		} else {
			errno_exit("select");
		}
	}

	if (rc == 0) {
		fprintf(stderr, "select timeout\n");
		return -1; // Timeout occurred
	}


	clock_gettime(CLOCK_MONOTONIC, &t_start); /*log the time of the frame read*/

	/* If we reach here, the camera is ready to read a frame */
	if(read_frame() == -1){
		return -1; // Failed to read frame
	}

	/* If a frame was successfully read, enqueue it into the input circular buffer */
	if(read_frame_count > 0){
		/* Successfully read a frame, now enqueue it into the input circular buffer */
	
		LOGINFO("Enqueuing frame %d into input buffer\n", read_frame_count);
		/* Copy only the valid pixel payload out of the mmap buffer before enqueueing. */
		memset(&captured_frame, 0, sizeof(captured_frame));
		memcpy(captured_frame.frame_data, frame->frame_data, RAW_FRAME_SIZE);
		captured_frame.frame_number = read_frame_count;
		clock_gettime(CLOCK_MONOTONIC, &captured_frame.timestamp);

		/* Enqueue the frame into the input circular buffer */
		cb_enqueue(&inputBuf, &captured_frame);
		clock_gettime(CLOCK_MONOTONIC, &t_end); /*log the time of the frame read*/
		delta_t(&t_end, &t_start, &t_delta);
		LOGINFO("Frame %d read execution time: %f ms\n", read_frame_count, timespec_to_milliseconds(&t_delta));
	}

    /* Immediately return the processed buffer slot back to the kernel queue */
    if(xioctl(fd, VIDIOC_QBUF, &frame_buf) == -1){
        perror("Critical: VIDIOC_QBUF fallback failed");
        return -1;
    }

	/*also wc, the read frame should not have to read more than 3x Frames to acquire
	if so abort S1*/
	if(read_frame_count > 3 * CAPTURE_FRAMES) {
		abortS1 = TRUE;
	}
	
	return 0; // Successfully read a frame
}
