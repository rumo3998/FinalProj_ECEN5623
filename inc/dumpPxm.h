/*
 * dumpPxm.h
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

 #ifndef DUMP_PXM_H
 #define DUMP_PXM_H

 extern int frames_written; /*global variable to keep track of the number of frames written to disk*/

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
void dump_pgm(const void *p, int size, unsigned int tag, struct timespec *time);

#endif /* DUMP_PXM_H */   
