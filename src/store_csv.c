/*
* data_storge.c
*
*  Created on: Nov 5, 2014
*      Author: itri
*/
#include <stdlib.h>
#include <stdio.h>
#ifndef WIN32
#include <unistd.h>
#include <sys/time.h>
#else
#include <direct.h>
#endif
#include <string.h>
#include <time.h>
#include <sys/stat.h> //include for stat
#include "log.h"

extern int ChCount;
extern int OctaveCn;
extern int timeCn;
extern int speedCn;
extern int temperatureCn;

int write_to_file(float** dataAry, int datarow, int channel, char* filename, char* folder_path)
{
	FILE *fp1;
	int i, j;
	char buffer[40];
	struct stat s;


	/* check the folder */
	if (stat(folder_path, &s) != 0)
	{
		fprintf( stderr, "folder is not exist ! \n");
		if (stat("rawdata", &s) != 0)
		{
#ifdef WIN32
			if (_mkdir("rawdata") != 0)
#else
			if (mkdir(folder_path, S_IRWXU) == 0)
#endif
			{
				fprintf(stderr, "create folder fail.\n");
				return -1;
			}
		}
#ifdef WIN32		
		if (_mkdir(folder_path) != 0)
#else
		if (mkdir(folder_path, S_IRWXU) == 0)
#endif
		{
			fprintf(stderr, "create folder fail.\n");
			return -1;
		}
	}


	/*  open a new file */
	fp1 = fopen(filename, "w");
	if (fp1 == NULL)
	{
		write_log("Open storage file failure.", TYPE_ERROR);
		return -1;
	}
	else
	{
		/*for (i = 0; i<channel; i++)
		{
			sprintf(buffer, "CH%02d,", i + 1);
			fputs(buffer, fp1);
		}
		fputs("\n", fp1);*/

		for (j = 0; j<datarow; j++)
		{
				for (i = 0; i<channel; i++)
				{
					sprintf(buffer, "%5.5f,", dataAry[j][i]);				
					fputs(buffer, fp1);
				}
			fputs("\n", fp1);
		}
		fflush(fp1);
		fclose(fp1);
	}
	return 0;
}

int write_to_file_sensor(float* temp, float* speed, char* filename, char* folder_path)
{
	FILE *fp1;
	int i;
	char buffer[40];
	struct stat s;


	/* check the folder */
	if (stat(folder_path, &s) != 0)
	{
		fprintf(stderr, "folder is not exist ! \n");
		if (stat("rawdata", &s) != 0)
		{
#ifdef WIN32
			if (_mkdir("rawdata") != 0)
#else
			if (mkdir(folder_path, S_IRWXU) == 0)
#endif
			{
				fprintf(stderr, "create folder fail.\n");
				return -1;
			}
		}
#ifdef WIN32		
		if (_mkdir(folder_path) != 0)
#else
		if (mkdir(folder_path, S_IRWXU) == 0)
#endif
		{
			fprintf(stderr, "create folder fail.\n");
			return -1;
		}
	}


	/*  write to file */
	fp1 = fopen(filename, "w");
	if (fp1 == NULL)
	{
		write_log("Open storage file failure.", TYPE_ERROR);
		return -1;
	}
	else
	{
		/*for (i = 0; i<channel; i++)
		{
			sprintf(buffer, "CH%02d,",  i + 1 );
			fputs(buffer, fp1);
		}
		fputs("\n", fp1);*/


		for (i = 0; i < temperatureCn; i++)
		{
			sprintf(buffer, "%5.5f,", temp[i]);
			fputs(buffer, fp1);
			
		}
		fputs("\n", fp1);

		for (i = 0; i < speedCn; i++)
		{
			sprintf(buffer, "%5.5f,", speed[i]);
			fputs(buffer, fp1);
		}
		fputs("\n", fp1);

		fflush(fp1);
		fclose(fp1);
	}
	return 0;

}

int wirite_all_to_file(struct tm* time_stamp, float ** FF, float **FA, float **Tm, float * speed, float * temp)
{
	char path[64] = { 0 };
	char name[64] = { 0 };

	sprintf(path, "rawdata/%04d%02d%02d",
		time_stamp->tm_year + 1900, time_stamp->tm_mon + 1, time_stamp->tm_mday);

	/* Write to file system, the root path is rawdata/yyyyMMdd/  */
	sprintf(name, "rawdata/%04d%02d%02d/%04d%02d%02d%02d%02d-freqF.csv",
		time_stamp->tm_year + 1900, time_stamp->tm_mon + 1,
		time_stamp->tm_mday, time_stamp->tm_year + 1900, time_stamp->tm_mon + 1, time_stamp->tm_mday, time_stamp->tm_hour, time_stamp->tm_min);
	write_to_file(FF, OctaveCn, ChCount, name, path);

	sprintf(name, "rawdata/%04d%02d%02d/%04d%02d%02d%02d%02d-freqA.csv",
		time_stamp->tm_year + 1900, time_stamp->tm_mon + 1,
		time_stamp->tm_mday, time_stamp->tm_year + 1900, time_stamp->tm_mon + 1, time_stamp->tm_mday, time_stamp->tm_hour, time_stamp->tm_min);
	write_to_file(FA, OctaveCn, ChCount, name, path);

	sprintf(name, "rawdata/%04d%02d%02d/%04d%02d%02d%02d%02d-Tm.csv",
		time_stamp->tm_year + 1900, time_stamp->tm_mon + 1,
		time_stamp->tm_mday, time_stamp->tm_year + 1900, time_stamp->tm_mon + 1, time_stamp->tm_mday, time_stamp->tm_hour, time_stamp->tm_min);
	write_to_file(Tm, timeCn, ChCount, name, path);

	sprintf(name, "rawdata/%04d%02d%02d/%04d%02d%02d%02d%02d-sensor.csv",
		time_stamp->tm_year + 1900, time_stamp->tm_mon + 1,
		time_stamp->tm_mday, time_stamp->tm_year + 1900, time_stamp->tm_mon + 1, time_stamp->tm_mday, time_stamp->tm_hour, time_stamp->tm_min);
	write_to_file_sensor(temp, speed, name, path);

	return 0;
}