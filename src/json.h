/*
* json.h
*
*  Created on: Jan 15, 2015
*      Author: itri
*/
#ifndef JSON_H_
#define JSON_H_

#include <stdint.h>
#include <jansson/jansson.h>
#include "vector_c.h"
#include "object.h"


typedef enum {
	RESULT_OK,
	RESULT_ERROR,
	RESULT_TEST
}RESULT_TYPE;

typedef enum {
	CODE_NO_ERROR,
	CODE_COMMAND_ERROR,
	CODE_DUPLICATE_COMMAND,	
	CODE_OVERTIME,
	CODE_SYSTEM_BUSY
}ERROR_CODE;


time_t get_t_time_from_string(char *timebuf);

#ifdef FPC_MODE
  char* json_rawdata_part_one(char* mydatetime, vector_c* FF, vector_c* FA, vector_c* Tm, int ch, int chcount);
  char* json_rawdata_part_two(char* mydatetime, vector_c* speed, vector_c* tmp);
#else
  long json_rawdata_to_string(char* pPayload, char* mydatetime,
	vector_c* FF, vector_c* FA, vector_c* Tm,
	vector_c* speed, vector_c* tmp);
#endif

int json_string_to_vibration_parameter(char* plc, char * jString, VIBRATION_PRARMETER * vb, RESULT_TYPE* reult, ERROR_CODE* code);

char*  json_respone_code_to_string(char* plc, RESULT_TYPE relut, ERROR_CODE code);

#endif /* JSON_H_ */