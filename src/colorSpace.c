/*
 * colorSpace.c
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


/*include header file, provides function prototypes and defines
 *various data types such as structs and enums*/
#include "colorSpace.h"
#include "circularBuff.h"
#include "logger.h"
#include "main.h"


/**
 * @brief Converts a YUYV frame to grayscale format.
 *
 * This function converts a YUYV frame to grayscale format by copying 
 * the 1st and second components.
 *
 * @param ptr Pointer to the input YUYV frame.
 * @param size Size of the input frame in bytes.
 */
void yuyv2gray(void *ptr, int size){
    int i, newi;
    frame_t *frame = (frame_t *)ptr;
   

    /** Pixels are YU and YV alternating, so YUYV which is 4 bytes
     * We want Y, so YY which is 2 bytes 
     * */
    for(i=0, newi=0; i<size; i+=YUYV_MACRO_PIXELS, newi+=YUYV_BYTES)
    {
        frame->frame_data[newi] = frame->frame_data[i];       /*Y1*/
        frame->frame_data[newi+1] = frame->frame_data[i+2];   /*Y2*/
    }
}

/**
 * @brief Inverts a grayscale frame. 
 *
 * This function inverts a grayscale frame by subtracting each pixel value from 255.
 *
 * @param ptr Pointer to the input grayscale frame.
 * @param size Size of the input frame in bytes.
 */
void yy_neg(void *ptr, int size){
    frame_t *frame = (frame_t *)ptr;
    
    for(int i = 0; i < size; i++){
        frame->frame_data[i] = 255 - frame->frame_data[i];
    }
}
