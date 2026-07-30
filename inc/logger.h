/*
 * logger.h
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
#ifndef LOGGER_H_
#define LOGGER_H_

/*Include header files for logging*/
#include <stdio.h>
#include <syslog.h>

/*VARIADIC macro to handle logging. Expands to nothing outside of LOG. */
#ifdef LOG
	#define LOGINFO(fmt, ...) syslog(LOG_INFO, "INFO: " fmt, ##__VA_ARGS__)
    #define LOGCRITICAL(fmt, ...) syslog(LOG_CRIT, "CRITICAL: " fmt, ##__VA_ARGS__)
    #define LOGDEBUG(fmt, ...) syslog(LOG_DEBUG, "DEBUG: " fmt, ##__VA_ARGS__)
#else
	#define LOGINFO(fmt, ...)
    #define LOGCRITICAL(fmt, ...)
    #define LOGDEBUG(fmt, ...)
#endif

#endif /* LOGGER_H_ */