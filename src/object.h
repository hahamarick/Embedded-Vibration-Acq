#ifndef _OBJECT_H
#define _OBJECT_H

#include <stdint.h>

#define MAX_PAYLOAD_SIZE   262144    /* 2^18, 260K bytes */

typedef struct  _data_obj{
	char tag[64];
	float value;
	uint16_t quality;
}data_obj;


typedef struct _para_obj{
	uint32_t SamplingRate;
	uint32_t StoreInterval;
	int Fmax;
	int Line;	
	float NBF;
	float freqMin ;
	float freqMax;
	char time[64];
	char pretime[64];
}VIBRATION_PRARMETER;

#endif