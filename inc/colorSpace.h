/*
 * colorSpace.h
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

 #ifndef COLORSPACE_H
 #define COLORSPACE_H

 /*Number of bytes for various pixel formats. */
 #define RGB_BYTES         3
 #define YUYV_BYTES        2
 #define YUYV2RGB_BYTES    6
 #define YUYV_MACRO_PIXELS 4


/**
 * @brief Converts a YUYV frame to grayscale format.
 *
 * This function converts a YUYV frame to grayscale format by copying 
 * the 1st and second components.
 *
 * @param ptr Pointer to the input YUYV frame.
 * @param size Size of the input frame in bytes.
 */
void yuyv2gray(void *ptr, int size);

/**
 * @brief Transforms a YY frame by inverting it. 
 *
 * This function inverts a grayscale frame by subtracting each pixel value from 255.
 *
 * @param ptr Pointer to the input grayscale frame.
 * @param size Size of the input frame in bytes.
 */
void yy_neg(void *ptr, int size); 

#endif /* COLORSPACE_H */   
