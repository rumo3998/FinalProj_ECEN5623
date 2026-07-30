/*
 * timeUtil.h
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
#ifndef TIMEUTIL_H_
#define TIMEUTIL_H_

/*Include header files for time utilities*/
#include <time.h>
#include <sys/time.h>

/**
 * @brief Takes the difference between two timespec values.
 *
 * This function calculates the difference between two timespec values and stores the result in a third timespec value.
 *
 * @param stop Pointer to the stopping timespec value.
 * @param start Pointer to the starting timespec value.
 * @param delta_t Pointer to the timespec value to store the difference.
 * @return int 0 on success, -1 on failure.
 */
int delta_t(struct timespec *stop, struct timespec *start, struct timespec *delta_t);

/**
 * @brief Converts a timespec value to seconds.
 *
 * This function converts a timespec value to seconds.
 *
 * @param ts Pointer to the timespec value.
 * @return double which represents the time in seconds.
 */
double timespec_to_seconds(struct timespec *ts);

/**
 * @brief Converts a timespec value to milliseconds.
 *
 * This function converts a timespec value to milliseconds.
 *
 * @param ts Pointer to the timespec value.
 * @return double which represents the time in milliseconds.
 */
double timespec_to_milliseconds(struct timespec *ts);

#endif /* TIMEUTIL_H_ */