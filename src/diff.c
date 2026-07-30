/*
 * diff.c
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


 /*Include the necessary headers*/
#include "diff.h"
#include "v4l2.h"
#include "stdlib.h"
#include "string.h"

/**
 * @brief Computes the difference between two YUYV frames.
 *
 * This function computes the absolute difference between two YUYV frames.
 *
 * @param ptr1 Pointer to the first input YUYV frame.
 * @param ptr2 Pointer to the second input YUYV frame.
 * @param diff_output Pointer to the output frame for the difference.
 * @param threshold Threshold value for the difference.
 * @return The number of pixels that exceed the threshold.
 */
size_t process_frame_pipeline(const frame_t *current, const frame_t *previous, frame_t *diff_output, unsigned char threshold)
{
    /*check for null pointers*/
    if (!current || !previous || !diff_output) {
        return 0;
    }

    size_t count = 0;
    size_t i;

    /*compute the difference between the frames*/
    /*Only looks at diff between YY frames, every 4B is 2 pixels */
    for (i = 0; i < FRAME_SIZE; i+=2) {

        /**calculate the difference between the frames  */
        int y0_diff = abs((int)current->frame_data[i] - (int)previous->frame_data[i]);
        int y1_diff = abs((int)current->frame_data[i+1] - (int)previous->frame_data[i + 1]);

        /*tabulate the differences*/
        if(y0_diff > threshold) {
            count++;
        }
        if(y1_diff > threshold) {
            count++;
        }
    }
    return count;
}





