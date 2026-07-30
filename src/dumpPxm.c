/*
 * dumpPxm.c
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

 /*Include headers and libraries*/
 #include <time.h>
 #include <stdio.h>
 #include "dumpPxm.h"
 #include "v4l2.h"
 #include <fcntl.h>
 #include <unistd.h>
 #include <string.h>
 #include <errno.h>
 #include <sys/stat.h>

 int frames_written = 0; /*global variable to keep track of the number of frames written to disk*/
/**
 * @brief Dumps a PGM image file.
 *
 * This function dumps a PGM image file with the given parameters.
 *
 * @param p Pointer to the image data.
 * @param size Size of the image data in bytes.
 * @param tag Tag for the image.
 * @param time Pointer to the timespec value containing the timestamp.
 */
void dump_pgm(const void *p, int size, unsigned int tag, struct timespec *time)
{

    /*check for null pointers*/
    if (p == NULL || time == NULL) {
        return;
    }

    int written, total, dumpfd;
    
    char local_dumpname[64];
    char local_header[128];

    snprintf(local_dumpname, sizeof(local_dumpname), "frames/test%04u.pgm", tag);
    dumpfd = open(local_dumpname, O_WRONLY | O_NONBLOCK | O_CREAT, 00666);
    if (dumpfd < 0) {
        return;
    }

    snprintf(local_header, sizeof(local_header),
    "P5\n#%010ld sec %010ld msec \n#raspberry-ruben@raspberrypi\n%d %d\n255\n",
    time->tv_sec,
    (time->tv_nsec / 1000000),
    HRES, VRES);

    written = write(dumpfd, local_header, strlen(local_header));
    if (written < 0) {
        close(dumpfd);
        return;
    }

    total = 0;
    do
    {
        written = write(dumpfd, (const char *)p + total, size - total);
        if (written < 0) {
            break;
        }
        total += written;
    } while(total < size);

    close(dumpfd);

    /*Increment the global frame write count*/
    frames_written++;    /*use this in preceding step to gate the number of frames written*/
}
