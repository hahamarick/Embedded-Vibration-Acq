
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef WIN32
#include <direct.h>
#endif
#include <time.h>
#include "log.h"

int printf_log(char* message, MESSAGE_TYPE type)
{
	char type_string[10] = { 0 };
	char log_time[30] = { 0 };
	struct tm tm;
	time_t t = time(NULL);

	tm = *localtime(&t);

	sprintf(log_time, "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday
		, tm.tm_hour, tm.tm_min, tm.tm_sec);

	switch (type)
	{
	case TYPE_ERROR:
		sprintf(type_string, "[ERROR]");
		break;
	case TYPE_SYSTEM:
		sprintf(type_string, "[SYSTEM]");
		break;
	case TYPE_RECORD:
		sprintf(type_string, "[RECORD]");
		break;
	case TYPE_TEST:
		sprintf(type_string, "[TEST]");
		break;
	default:
		sprintf(type_string, "[N/A]");
		break;
	}
	printf(" %s\t%s\t%s\r\n", log_time, type_string, message);
	return 0;

}

int write_log(char*message, MESSAGE_TYPE type)
{
	FILE *fp1;
	char buffer[128];
	char type_string[16] = { 0 };
	char folder_path[32] = { 0 };
	char file_path[64] = { 0 };
	char log_time[32] = { 0 };
	struct stat s;

	struct tm tm;
	time_t t = time(NULL);

	tm = *localtime(&t);

	sprintf(log_time, "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday
		, tm.tm_hour, tm.tm_min, tm.tm_sec);
	sprintf(folder_path, "D:\\log/%04d%02d" , tm.tm_year + 1900, tm.tm_mon + 1);

	/* check the folder */	
	if (stat(folder_path, &s) != 0)
	{
		fprintf( stderr, "log folder is not exist ! \n");
		if (stat("D:\\log", &s) != 0)
		{
#ifdef WIN32
			if( _mkdir("D:\\log") != 0)
#else
			if(mkdir(folder_path, S_IRWXU) == 0)
#endif
			{
				fprintf(stderr, "create log folder fail.\n");
				return -1;			
			}		
		}
#ifdef WIN32		
		if ( _mkdir(folder_path) != 0)
#else
		if (mkdir(folder_path, S_IRWXU) == 0)
#endif
		{
			fprintf( stderr, "create folder fail.\n");
			return -1;
		}
	}

	sprintf(file_path, "%s/%04d%02d%02d.txt", folder_path, tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
	/*  open a new file */

	fp1 = fopen(file_path, "a+");
	if (fp1 == NULL)
	{
		fprintf( stderr, "open file failure\n" );
		return -1;
	}
	else
	{
		switch (type)
		{
		case TYPE_ERROR:
			sprintf(type_string, "[ERROR]");
			break;
		case TYPE_SYSTEM:
			sprintf(type_string, "[SYSTEM]");
			break;
		case TYPE_RECORD:
			sprintf(type_string, "[RECORD]");
			break;
		case TYPE_TEST:
			sprintf(type_string, "[TEST]");
			break;
		default:
			sprintf(type_string, "[N/A]");
			break;
		}
		sprintf(buffer, "%s\t%s\t%s\r\n", log_time, type_string, message);
		fputs(buffer, fp1);
		fclose(fp1);
	}
	return 0;
}
