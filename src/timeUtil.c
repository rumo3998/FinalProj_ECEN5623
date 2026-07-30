/**
 * timeUtil.c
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

 /*Include libraries and headers*/
 #include "timeUtil.h"

/*Define constants for time utilities*/
#define NSEC_PER_SEC  (1000000000)
#define NSEC_PER_MSEC (1000000)
#define NSEC_PER_USEC (1000)

//float conversion values
#define MSEC_PER_SEC  (1000.0)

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
int delta_t(struct timespec *stop, struct timespec *start, struct timespec *delta_t)
{

    time_t dt_sec = stop->tv_sec - start->tv_sec;
    long dt_nsec = stop->tv_nsec - start->tv_nsec;

  /*Case 1: less than a second of change*/
  if(dt_sec == 0)
  {

    if(dt_nsec >= 0 && dt_nsec < NSEC_PER_SEC)
	{
        delta_t->tv_sec = 0;
		delta_t->tv_nsec = dt_nsec;
	}
    else if(dt_nsec > NSEC_PER_SEC)
    {
        delta_t->tv_sec = 1;
		delta_t->tv_nsec = dt_nsec-NSEC_PER_SEC;
	}
    else /*dt_nsec < 0*/
    {
        return(-1);  
	}
  }
  /*case 2: more than a second of change, check for roll-over*/
  else if(dt_sec > 0)
  {
	  if(dt_nsec >= 0 && dt_nsec < NSEC_PER_SEC)
	  {
		  delta_t->tv_sec = dt_sec;
		  delta_t->tv_nsec = dt_nsec;
	  }

	  else if(dt_nsec > NSEC_PER_SEC)
	  {
		  delta_t->tv_sec = delta_t->tv_sec + 1;
		  delta_t->tv_nsec = dt_nsec-NSEC_PER_SEC;
	  }

	  else // dt_nsec < 0 means roll over
	  {
		  delta_t->tv_sec = dt_sec-1;
		  delta_t->tv_nsec = NSEC_PER_SEC + dt_nsec;
	  }
  }
    return(0);
}

/**
 * @brief Converts a timespec value to seconds.
 *
 * This function converts a timespec value to seconds.
 *
 * @param ts Pointer to the timespec value.
 * @return double which represents the time in seconds.
 */
double timespec_to_seconds(struct timespec *ts)
{
    return ((double)ts->tv_sec + (double)ts->tv_nsec / (double)NSEC_PER_SEC);
}


/**
 * @brief Converts a timespec value to milliseconds.
 *
 * This function converts a timespec value to milliseconds.
 *
 * @param ts Pointer to the timespec value.
 * @return double which represents the time in milliseconds.
 */
double timespec_to_milliseconds(struct timespec *ts)
{
    return ((double)ts->tv_sec * MSEC_PER_SEC + (double)ts->tv_nsec / (double)NSEC_PER_MSEC);
}
