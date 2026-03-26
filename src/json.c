/*
* jason.c
*
*  Created on: Jan 15, 2015
*      Author: itri
*/
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <memory.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <string.h>
#include "jansson/jansson.h"
#include "vector_c.h"
#include "object.h"
#include "json.h"
#include "log.h"

char* trim(char* s)
{
	char* p = s;
	int l = strlen(p);

	while (isspace(p[l - 1])) p[--l] = 0;
	while (*p && isspace(*p)) ++p, --l;

	return p;
}

time_t get_t_time_from_string(char *timebuf)
{
	int res;
	int year, month, day, hour, minute, second = 0;
	struct tm tm;

	if (strlen(timebuf) != 19) {
		return 0;
	}

	/* old version */
	res = sscanf(timebuf, "%d-%d-%d %d:%d:%d",
		&year, &month, &day,
		&hour, &minute, &second);

	/* format error */
	if (res != 6) {
		return 0;
	}

	tm.tm_sec = second;
	tm.tm_min = minute;
	tm.tm_hour = hour;
	tm.tm_mday = day;
	tm.tm_mon = month - 1;
	tm.tm_year = year - 1900;
	tm.tm_isdst = -1;

	return mktime(&tm);
}

char* json_respone_code_to_string(char* plc, RESULT_TYPE result, ERROR_CODE code)
{
	json_t* root;
	char* s;
	char m_time[64];
	char m_result[32];
	char m_code[32];
	struct tm tm;
	time_t t = time(NULL);
	tm = *localtime(&t);

	sprintf(m_time, "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday
		, tm.tm_hour, tm.tm_min, tm.tm_sec);

	switch (result)
	{
	case RESULT_OK:
		sprintf(m_result, "%s", "OK" );
		break;
	case RESULT_ERROR:
		sprintf(m_result, "%s", "ERROR");
		break;
	case RESULT_TEST:
		sprintf(m_result, "%s", "TEST");
		break;
	default:
		break;
	}

	switch (code)
	{
	case CODE_NO_ERROR:
		sprintf(m_code, "%s", "NO_ERRROR");
		break;
	case CODE_COMMAND_ERROR:
		sprintf(m_code, "%s", "COMMAND_ERROR");
		break;
	case CODE_DUPLICATE_COMMAND:
		sprintf(m_code, "%s", "DUPLICATE_COMMAND");
		break;
	case CODE_OVERTIME:
		sprintf(m_code, "%s", "OVERTIME");
		break;
	case CODE_SYSTEM_BUSY:
		sprintf(m_code, "%s", "SYSTEM_BUSY");
		break;
	default:
		break;
	}

	root = json_pack("{sssssssss{ssss}}", "id", plc, "command", "write_rsp", "data_num", "1", "time", m_time, "data", "result", m_result, "error_code", m_code);

	s = json_dumps(root, JSON_PRESERVE_ORDER);

	json_decref(root);

	return s;

}

#ifdef FPC_MODE

char* json_rawdata_part_one( char* mydatetime, vector_c* FF, vector_c* FA, vector_c* Tm, int ch, int chcount)
{
	json_t* root;
	json_t* jarray = json_array();
	json_t* jdata;
	data_obj *m_obj;
	char* s;
	int i;
	char TagValue[20] = { 0 };
	char quality[5] = { 0 };
	long len = 0;

	root = json_pack("{s{s{s{ssso}}}}", "ITRI", "Vibration", "RegisterData", "TimeStamp", mydatetime, "RawData", jarray);

	for (i = ch - 1; i < (int)vector_length(Tm); i += chcount)
	{
		m_obj = (data_obj *)vector_get(Tm, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}

	for (i = ch - 1; i < (int)vector_length(FF); i += chcount)
	{
		m_obj = (data_obj *)vector_get(FF, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;

		m_obj = (data_obj *)vector_get(FA, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;

	}
	//for (i = ch - 1; i < (int)vector_length(FA); i += chcount)
	//{
		//m_obj = (data_obj *)vector_get(FA, i);
		//sprintf(TagValue, "%0.4f", m_obj->value);
		//sprintf(quality, "%d", m_obj->quality);
		//jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		//json_array_append_new(jarray, jdata);
		//m_obj->quality = 0;
	//}

	s = json_dumps(root, JSON_PRESERVE_ORDER);
	len = (long)strlen(s);

	if (len == 0 || len > MAX_PAYLOAD_SIZE)
	{
		return NULL;
	}

	json_decref(root);

	return s;

}

char* json_rawdata_part_two(char* mydatetime, vector_c* speed, vector_c* tmp)
{
	json_t* root;
	json_t* jarray = json_array();
	json_t* jdata;
	data_obj *m_obj;
	char* s;
	int i;
	char TagValue[20] = { 0 };
	char quality[5] = { 0 };
	long len = 0;

	root = json_pack("{s{s{s{ssso}}}}", "ITRI", "Vibration", "RegisterData", "TimeStamp", mydatetime, "RawData", jarray);

	for (i = 0; i < (int)vector_length(speed); i++)
	{
		m_obj = (data_obj *)vector_get(speed, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}

	for (i = 0; i <(int)vector_length(tmp); i++)
	{
		m_obj = (data_obj *)vector_get(tmp, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}


	s = json_dumps(root, JSON_PRESERVE_ORDER);
	len = (long)strlen(s);

	if (len == 0 || len > MAX_PAYLOAD_SIZE)
	{
		return NULL;
	}

	json_decref(root);

	return s;

}

#else 
long json_rawdata_to_string(char* pPayload, char* mydatetime, vector_c* FF, vector_c* FA, vector_c* Tm, vector_c* speed, vector_c* tmp)
{
	json_t* root;
	json_t* jarray = json_array();
	json_t* jdata;
	data_obj *m_obj;
	char* s;
	int i;
	char TagValue[20] = { 0 };
	char quality[5] = { 0 };
	long len = 0;

	root = json_pack("{s{s{s{ssso}}}}", "ITRI", "Vibration", "RegisterData", "TimeStamp", mydatetime, "RawData", jarray);

	for (i = 0; i < (int)vector_length(FF); i++)
	{
		m_obj = (data_obj *)vector_get(FF, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}

	for (i = 0; i < (int)vector_length(FA); i++)
	{
		m_obj = (data_obj *)vector_get(FA, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}

	for (i = 0; i < (int)vector_length(Tm); i++)
	{
		m_obj = (data_obj *)vector_get(Tm, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}

	for (i = 0; i < (int)vector_length(speed); i++)
	{
		m_obj = (data_obj *)vector_get(speed, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}

	for (i = 0; i <(int)vector_length(tmp); i++)
	{
		m_obj = (data_obj *)vector_get(tmp, i);
		sprintf(TagValue, "%0.4f", m_obj->value);
		sprintf(quality, "%d", m_obj->quality);
		jdata = json_pack("{ssssss}", "TagName", m_obj->tag, "TagValue", TagValue, "Quality", quality);
		json_array_append_new(jarray, jdata);
		m_obj->quality = 0;
	}


	s = json_dumps(root, JSON_PRESERVE_ORDER);
	len = (long)strlen(s);

	if (len == 0 || len > MAX_PAYLOAD_SIZE)
	{
		return 0;
	}
	memcpy(pPayload, s, len);

	pPayload[len] = '\0';
	free(s);

	json_decref(root);

	return len;
}
#endif 

int paser_write_req(json_t* json_req, VIBRATION_PRARMETER * vb)
{
	size_t i = 0;

	const char* str;

	json_t* json_data = json_object_get(json_req, "data");
	json_t* json_time = json_object_get(json_req, "time");

	json_t* json_samplingrate = json_object_get(json_data, "SamplingRate");
	json_t* json_store_interval = json_object_get(json_data, "StoreInterval");
	json_t* json_store_fmax = json_object_get(json_data, "Fmax");
	json_t* json_store_line = json_object_get(json_data, "Line");
	json_t* json_store_nbf = json_object_get(json_data, "NBF");
	json_t* json_store_freqmin = json_object_get(json_data, "freqMin");	
	json_t* json_store_freqmax = json_object_get(json_data, "freqMax");

	if (json_samplingrate == NULL || json_store_interval == NULL || json_store_fmax == NULL ||
		json_store_line == NULL || json_store_nbf == NULL || json_store_freqmin == NULL || json_store_freqmax == NULL || json_time==NULL)
	{
		return -1 ;
	}
	else
	{
		str = json_string_value(json_samplingrate);
		vb->SamplingRate = (uint32_t)strtol(str, NULL, 0);

		str = json_string_value(json_store_interval);
		vb->StoreInterval = (uint32_t)strtol(str, NULL, 0);

		str = json_string_value(json_store_fmax);
		vb->Fmax= (uint32_t)strtol(str, NULL, 0);

		str = json_string_value(json_store_line);
		vb->Line = (uint32_t)strtol(str, NULL, 0);

		str = json_string_value(json_store_nbf);
		vb->NBF =strtof(str, NULL);

		str = json_string_value(json_store_freqmin);
		vb->freqMin = strtof(str, NULL);

		str = json_string_value(json_store_freqmax);
		vb->freqMax = strtof(str, NULL);

		str = json_string_value(json_time);
		strcpy(vb->time, str);

	}

	/*json_decref(json_samplingrate);
	json_decref(json_store_interval);
	json_decref(json_store_fmax); 
	json_decref(json_store_line);
	json_decref(json_store_nbf);
	json_decref(json_store_freqmin);
	json_decref(json_store_freqmax);*/

		return  0;
}

int json_string_to_vibration_parameter(char* plc, char * jString, VIBRATION_PRARMETER * vb, RESULT_TYPE* reult, ERROR_CODE* code)
{
	json_error_t json_error;

	json_t* json_req = json_loads(jString, JSON_PRESERVE_ORDER, &json_error);

	int relt = -1;

	if (json_req == NULL || json_error.column != -1)
	{
		return relt;
	}

	const json_t* json_command = json_object_get(json_req, "command");
	const json_t* json_id = json_object_get(json_req, "id");
	const visible_string* id = json_string_value(json_id);

	if (strcmp(plc , id) == 0)
	{
		const visible_string* command = json_string_value(json_command);

		if (strcmp(command, "write_req") == 0)
		{
			if (paser_write_req(json_req, vb) != -1)
			{

				time_t my_time = get_t_time_from_string(vb->time);
				time_t now_time = time(NULL);
				double diff = fabs(difftime(my_time, now_time));

				if (my_time == 0)
				{
					*reult = RESULT_ERROR;
					*code = CODE_COMMAND_ERROR;
				}
				else if ( diff > 60)
				{
					*reult = RESULT_ERROR;
					*code = CODE_OVERTIME;					
				}				
				else
				{
					*reult = RESULT_OK;
					*code = CODE_NO_ERROR;
					relt = 0;
				}
			}
			else
			{
				
			}
		/*	printf("SamplingRate: %ld\n", myvb->SamplingRate);
			printf("StoreInterval: %ld\n", myvb->StoreInterval);
			printf("Fmax: %ld\n", myvb->Fmax);
			printf("Line: %ld\n", myvb->Line);
			printf("NBF: %f\n", myvb->NBF);
			printf("freqMin: %f\n", myvb->freqMin);
			printf("freqMax:%f\n", myvb->freqMax); */
		}

	}
	else
	{
		*reult = RESULT_ERROR;
		*code = CODE_COMMAND_ERROR;
		// not for me
	}

	json_decref(json_req);
	return relt;
}
