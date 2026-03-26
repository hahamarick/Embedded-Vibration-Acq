
#include "Vibration_Acquisition_System.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include"Acquistion_Function.h"
#ifdef WIN32
#include <signal.h>
#include <Windows.h>
#include "service.h"
#endif

#include <mosquitto/mosquitto.h>
#include "mqtt_client.h"

#include "base_utility.h"
#include "timer_c.h"
#include "vector_c.h"
#include "thread/thread_api.h"


#include "log.h"
#include "store_csv.h"

#include "ini_parser.h"
#include "object.h"
#include "json.h"

//#ifdef ODK
//#include "dllAPI.h"
//#endif

#define TIME_IN_SECOND( v )      ( v  * 1000 )
#define AVERAGECN 3

//#define SHMEMSIZE 1000000

/* Global variables for use in callbacks. See sub_client.c for an example of
* using a struct to hold variables for use in callbacks. */
/* mosquitto parameter */
int msg_count = 0;
struct mosq_config cfg;
struct mosquitto *mosq = NULL;
//static char *topic = NULL;
//static char *message = NULL;
//static long msglen = 0;
//static int qos = 0;
//static int retain = 0;

static int mid_sent = 0;
static bool connected = false;
//static char *username = NULL;
//static char *password = NULL;
//static bool quiet = false;
//bool pub_flag = false;
bool m_fft_process = false;  /* fft task */

/* timer patrameter */
bool m_exit = false;   /* program exit flag */
bool m_end_thread = false;   /* thread is destroyed flag */
thread_fd_pointer m_thread_ponter = NULL;    /* timer thread pointer */
thread_fd_pointer m_mqtt_thread_ponter = NULL;    /* timer thread pointer */
vector_c* m_timer_collection = NULL;    /* timer collection pool */
timer_c* m_timer_data_report = NULL;    /* time structure for data report */

static char m_payload[MAX_PAYLOAD_SIZE] = { 0 };  
uint32_t m_len = 0;
vector_c *m_FFdata = NULL;
vector_c *m_FAdata = NULL;
vector_c *m_Tmdata = NULL;
vector_c *m_motorSpeed = NULL;
vector_c *m_motorTemp = NULL;

/* vibration parameters */
int Fmax = 4096;
int Line = 4096;
int numID = 2;
int ChCount = 4;
int OctaveCn = 30;
int timeCn = 7;
int temperatureCn = 8;
int speedCn = 8;
int SpeedCount = 1;
float NBF = 2.0f;	
float freqMin = 10.0f;
float freqMax = 1000.0f;
char PLC_Name[32] = "P001";
uint32_t SamplingRate = 30;
uint32_t StoreInterval = 0;
VIBRATION_PRARMETER * vb_obj = NULL;

int run;

/* odk paprmeter */
//int * odk_mem ;

/* Signal handler for SIGINT and SIGTERM - just stop gracefully. */
void handle_sigint(int signal)
{
	run = 0;
}

/* initial mqtt pararmeter */
void mqtt_parameter_init()
{

	memset(&cfg, 0, sizeof(struct mosq_config));
	init_config(&cfg);

	cfg.message = m_payload;
	cfg.msglen = m_len;
	cfg.qos = 0;
	cfg.pub_mode = MSGMODE_CMD;
	cfg.debug = false;
	cfg.retain = false;
	cfg.username = NULL;
	cfg.password = NULL;
	cfg.quiet = false;

	cfg.clean_session = true;
	cfg.no_retain = true;
	cfg.topic_count = 1;
	cfg.topics = malloc(cfg.topic_count * sizeof(char *));
	//topic = cfg.topic;
	//message = cfg.message;
	//msglen = cfg.msglen;
	//qos = cfg.qos;
	//retain = cfg.retain;
	//username = cfg.username;
	//password = cfg.password;
	//quiet = cfg.quiet;

}

/* load configuration from config.ini file */
int load_config_file(char * ini_name)
{
	/* Some temporary variables to hold query results */
	dictionary  *   ini;
	int i;
	double d;
	char *s;

	ini = iniparser_load(ini_name);
	if (ini == NULL) {
		fprintf(stderr, "Can't parse file: %s\n", ini_name);
		write_log("Can't parse config.ini file.", ERROR);
		return -1;
	}

	mqtt_parameter_init();

	/* Get system attributes */
	fprintf(stdout, "********************************\n");
	fprintf(stdout, " System parameters\n");
	fprintf(stdout, "********************************\n");

	/* plc name for tag prefix information */
	s = iniparser_getstring(ini, "System:plcName", "plc");
	sprintf(PLC_Name, "%s", s);
	printf("PLC_Name:\t[%s]\n", PLC_Name);

	/*  mqtt broker host name or ip address */
	s = iniparser_getstring(ini, "System:mqttServer", "127.0.0.1");
	cfg.host = (char*)malloc(sizeof(char) * strlen(s) + 1);
	strcpy(cfg.host, s);
	printf("MqttServer:\t[%s]\n", cfg.host);
	/* mqtt client id name */
	s = iniparser_getstring(ini, "System:mqttClientID", "ClientID");
	cfg.id = (char*)malloc(sizeof(char) * strlen(s) + 1);
	strcpy(cfg.id, s);
	printf("MqttClientID:\t[%s]\n", cfg.id);

	/* mqtt publish topic */
	s = iniparser_getstring(ini, "System:mqttTopicPub", "topicpub");
	cfg.topic = (char*)malloc(sizeof(char) * strlen(s) + 1);
	strcpy(cfg.topic, s);
	printf("MqttTopicPub:\t[%s]\n", cfg.topic);

	/* mqtt subscribe topic */
	/*s = iniparser_getstring(ini, "System:mqttTopicSub", "topicsub"); */
	char topic_tmp[64];
	sprintf(topic_tmp, "Control_req/%s", PLC_Name);
	cfg.topics[0] = (char*)malloc(sizeof(char) * strlen(topic_tmp) + 1);
	strcpy(cfg.topics[0], topic_tmp);
	printf("MqttTopicSub_Control_req:\t[%s]\n", cfg.topics[0]);

	/* mqtt publish control topic */
	sprintf(topic_tmp, "Control_rsp/%s", PLC_Name);
	cfg.control_topic = (char*)malloc(sizeof(char) * strlen(topic_tmp) + 1);
	strcpy(cfg.control_topic, topic_tmp);
	printf("MqttTopicPub_Control_rsp:\t[%s]\n", cfg.control_topic);

	fprintf(stdout, "\n********************************\n");
	fprintf(stdout, " Vibration parameters\n");
	fprintf(stdout, "********************************\n");
	/* Get Parameter attributes */
	/* SamplingRate */
	i = iniparser_getint(ini, "Parameter:SamplingRate", 60);
	SamplingRate = (uint32_t)i;
	printf("SamplingRate:\t[%d]\n", SamplingRate);

	/* store interval time = SamplingRate * StoreInterval */
	i = iniparser_getint(ini, "Parameter:StoreInterval", 0);
	StoreInterval = (uint32_t)i;
	printf("StoreInterval:\t[%d]\n", StoreInterval);

	i = iniparser_getint(ini, "Parameter:Fmax", 2048);
	Fmax = i;
	printf("Fmax:\t[%d]\n", Fmax);

	i = iniparser_getint(ini, "Parameter:Line", 16384);
	Line = i;
	printf("Line:\t[%d]\n", Line);

	i = iniparser_getint(ini, "Parameter:OctaveCn", 30);
	OctaveCn = i;
	printf("OctaveCn:\t[%d]\n", OctaveCn);

	d = iniparser_getdouble(ini, "Parameter:NBF", 2.0f);
	NBF = (float)d;
	printf("NBF:\t[%g]\n", NBF);

	d = iniparser_getdouble(ini, "Parameter:freqMin", 10.0f);
	freqMin = (float)d;
	printf("freqMin:\t[%g]\n", freqMin);

	d = iniparser_getdouble(ini, "Parameter:freqMax", 1000.0f);
	freqMax = (float)d;
	printf("freqMax:\t[%g]\n", freqMax);

	i = iniparser_getint(ini, "Parameter:SpeedCount", 1);
	SpeedCount = i;
	printf("SpeedCount:\t[%d]\n\n", SpeedCount);
	
	iniparser_freedict(ini);

	return 0;
}

/* save pararmeter into  config.ini file */
int save_config(char * ini_name)
{
	dictionary  *   ini;
	FILE    *   fp;
	char         s[50];

	ini = iniparser_load(ini_name);
	if (ini == NULL) {
		fprintf(stderr, "cannot parse file:\n");
		return -1;
	}

	sprintf(s, "%d", SamplingRate);
	iniparser_set(ini, "Parameter:SamplingRate", s);
	sprintf(s, "%d", StoreInterval);
	iniparser_set(ini, "Parameter:StoreInterval", s);
	sprintf(s, "%d", Fmax);
	iniparser_set(ini, "Parameter:Fmax", s);
	sprintf(s, "%d", Line);
	iniparser_set(ini, "Parameter:Line", s);
	/*sprintf(s, "%d", OctaveCn);
	iniparser_set(ini, "Parameter:OctaveCn", s); */
	sprintf(s, "%g", NBF);
	iniparser_set(ini, "Parameter:NBF", s);
	sprintf(s, "%g", freqMin);
	iniparser_set(ini, "Parameter:freqMin", s);
	sprintf(s, "%g", freqMax);
	iniparser_set(ini, "Parameter:freqMax", s);

	/* write to configure file */
	fp = fopen(ini_name, "w");
	if (fp == NULL)
	{
		fprintf(stderr, "open file failure\n");
		return -1;
	}

	iniparser_dump_ini(ini, fp);
	fclose(fp);


	iniparser_freedict(ini);

	return 0;

}

/* update current parametr and call  function  save_config to save parameter */
void parameter_update_and_save(VIBRATION_PRARMETER* vb)
{
	SamplingRate = vb->SamplingRate;
	StoreInterval = vb->StoreInterval;
	Fmax = vb->Fmax;
	Line = vb->Line;
	NBF = vb->NBF;
	freqMin = vb->freqMin;
	freqMax = vb->freqMax;
	save_config("config.ini");

	/* update sampling timer */
	timer_enabled(m_timer_data_report, TIME_IN_SECOND(SamplingRate), true);
}

/* allocation memory space for vibration calculation */
void vibration_init()
{
	char Time_Tag[7][10] = { "SigAvg", "SigMin", "SigMax", "Freq1X_A", "OA_Arms", "Freq1X_V", "OA_Vrms" };
	m_FFdata = vector_instance_new(ChCount * numID * OctaveCn, NULL);
	m_FAdata = vector_instance_new(ChCount * numID * OctaveCn, NULL);
	m_Tmdata = vector_instance_new(ChCount * numID * 7, NULL);
	m_motorSpeed = vector_instance_new(speedCn, NULL);
	m_motorTemp = vector_instance_new(temperatureCn, NULL);

	vb_obj = (VIBRATION_PRARMETER*)malloc(sizeof(VIBRATION_PRARMETER));

	for (int i = 0; i < OctaveCn; ++i)
	{
		for (int j = 0; j < ChCount * numID; j++)
		{
			data_obj *m_FFobj = (data_obj*)malloc(sizeof(data_obj));
			data_obj *m_FAobj = (data_obj*)malloc(sizeof(data_obj));

#ifdef FPC_MODE
			//sprintf(m_FFobj->tag, "%s.%d.Vibration.RealTime.%s%02d", PLC_Name, j + 1, "Freq", i + 1);
			//sprintf(m_FAobj->tag, "%s.%d.Vibration.RealTime.%s%02d", PLC_Name, j + 1, "Freq", i + 1 + OctaveCn);
			sprintf(m_FFobj->tag, "%s.%d.Vibration.RealTime.%s%02d", PLC_Name, j + 1, "Freq", i * 2 + 1);
			sprintf(m_FAobj->tag, "%s.%d.Vibration.RealTime.%s%02d", PLC_Name, j + 1, "Freq", i * 2 + 2);
#else
			sprintf(m_FFobj->tag, "%s.%02d.Vibration.%s%02d", PLC_Name, j + 1, "FreqFF", i + 1);
			sprintf(m_FAobj->tag, "%s.%02d.Vibration.%s%02d", PLC_Name, j + 1, "FreqFA", i + 1);
#endif


/*
#ifdef FPC_MODE
			sprintf(m_FFobj->tag, "%s.%02d.Vibration.RealTime.%s%02d", PLC_Name, j + 1, "Freq", i + 1);
			sprintf(m_FAobj->tag, "%s.%02d.Vibration.RealTime.%s%02d", PLC_Name, j + 1, "Freq", i + 1 + OctaveCn);
#else
			sprintf(m_FFobj->tag, "%s.%02d.Vibration.%s%02d", PLC_Name, j + 1, "FreqFF", i + 1);
			sprintf(m_FAobj->tag, "%s.%02d.Vibration.%s%02d", PLC_Name, j + 1, "FreqFA", i + 1);
#endif
*/


			m_FFobj->quality = 0;
			m_FAobj->quality = 0;
			m_FFobj->value = 0.0f;
			m_FAobj->value = 0.0f;

			vector_push(m_FFdata, m_FFobj);
			vector_push(m_FAdata, m_FAobj);
		}
	}

	for (int i = 0; i < timeCn; ++i)
	{
		for (int j = 0; j < ChCount * numID; j++)
		{
			data_obj *m_obj = (data_obj*)malloc(sizeof(data_obj));
#ifdef FPC_MODE
			sprintf(m_obj->tag, "%s.%d.Vibration.RealTime.%s", PLC_Name, j + 1, Time_Tag[i]);
#else
			sprintf(m_obj->tag, "%s.%02d.Vibration.%s", PLC_Name, j + 1, Time_Tag[i]);
#endif


/*
#ifdef FPC_MODE
			sprintf(m_obj->tag, "%s.%02d.Vibration.RealTime.%s", PLC_Name, j + 1, Time_Tag[i]);
#else
			sprintf(m_obj->tag, "%s.%02d.Vibration.%s", PLC_Name, j + 1, Time_Tag[i]);
#endif
*/

			m_obj->quality = 0;

			m_obj->value = 0.0f;

			vector_push(m_Tmdata, m_obj);
		}
	}

	for (int i = 0; i < speedCn; ++i)
	{
		data_obj *m_speed = (data_obj*)malloc(sizeof(data_obj));
#ifdef FPC_MODE		
		sprintf(m_speed->tag, "%s.%d.Motor.RealTime.Speed", PLC_Name, i + 1);
#else
		sprintf(m_speed->tag, "%s.%02d.motor.speed", PLC_Name, i + 1);
#endif

/*
#ifdef FPC_MODE		
		sprintf(m_speed->tag, "%s.%02d.Motor.RealTime.Speed", PLC_Name, i + 1);
#else
		sprintf(m_speed->tag, "%s.%02d.motor.speed", PLC_Name, i + 1);
#endif
*/




		m_speed->quality = 0;
		
		m_speed->value = 0.0f;
		
		vector_push(m_motorSpeed, m_speed);
	}

	for (int i = 0; i < temperatureCn; ++i)
	{
		data_obj *m_temp = (data_obj*)malloc(sizeof(data_obj));
#ifdef FPC_MODE
		//sprintf(m_temp->tag, "%s.%d.Motor.RealTime.Temperature", PLC_Name, i + 1 + ChCount * numID );
		sprintf(m_temp->tag, "%s.%d.Motor.RealTime.Temperature", PLC_Name, i + 1);
#else
		//sprintf(m_temp->tag, "%s.%02d.motor.tempersture", PLC_Name, i + 1 + ChCount * numID);
		sprintf(m_temp->tag, "%s.%02d.Motor.Temperature", PLC_Name, i + 1);
#endif

/*
#ifdef FPC_MODE
		//sprintf(m_temp->tag, "%s.%02d.Motor.RealTime.Temperature", PLC_Name, i + 1 + ChCount * numID);
		sprintf(m_temp->tag, "%s.%02d.Motor.RealTime.Temperature", PLC_Name, i + 1);
#else
		//sprintf(m_temp->tag, "%s.%02d.motor.tempersture", PLC_Name, i + 1 + ChCount * numID);
		sprintf(m_temp->tag, "%s.%02d.motor.tempersture", PLC_Name, i + 1);
#endif
*/

		m_temp->quality = 0;

		m_temp->value = 0.0f;

		vector_push(m_motorTemp, m_temp);
	}

}

/* free memory of vibration */
void vibration_release()
{
	vector_remove_all(m_FAdata);
	vector_destroy(&m_FAdata);

	vector_remove_all(m_FFdata);
	vector_destroy(&m_FFdata);

	vector_remove_all(m_motorSpeed);
	vector_destroy(&m_motorSpeed);

	vector_remove_all(m_motorTemp);
	vector_destroy(&m_motorTemp);

}

/* put calculation raw data into vibration memory */
void vibration_update_memory(float ** FF, float **FA, float **Tm, float * speed, float * temp)
{
	for (int i = 0; i < OctaveCn; i++)
	{
		for (int j = 0; j < ChCount * numID; j++)
		{
			data_obj *m_data = (data_obj *)vector_get(m_FFdata, i * ChCount * numID + j);

			m_data->value = FF[i][j];

			m_data->quality = 192;

		}
	}

	for (int i = 0; i < OctaveCn; i++)
	{
		for (int j = 0; j < ChCount * numID; j++)
		{
			data_obj *m_data = (data_obj *)vector_get(m_FAdata, i * ChCount * numID + j);

			m_data->value = FA[i][j];

			m_data->quality = 192;

		}
	}

	for (int i = 0; i < timeCn; ++i)
	{
		for (int j = 0; j < ChCount * numID; j++)
		{
			data_obj *m_obj = (data_obj *)vector_get(m_Tmdata, i * ChCount * numID + j);

			m_obj->value = Tm[i][j];

			m_obj->quality = 192;
		}
	}

	for (int i = 0; i < speedCn; ++i)
	{
		data_obj *m_obj = (data_obj *)vector_get(m_motorSpeed, i);

		m_obj->value = speed[i];

		m_obj->quality = 192;
	}

	for (int i = 0; i < temperatureCn; ++i)
	{
		data_obj *m_obj = (data_obj *)vector_get(m_motorTemp, i);

		m_obj->value = temp[i];

		m_obj->quality = 192;
	}

}

/* do fft task and publish to broker */
uint32_t vibration_fft_cal()
{
	uint32_t len = 0;
	static uint16_t counter = 0;
	float *motorspeed;
	float *motortemperature;
	int retval = 0;				// ¦^¶Ç­È

	float **freqextractFArray_AVG;
	float **freqextractAArray_AVG;
	float **timeArray_AVG;

	float **freqextractFArray_ACQ[AVERAGECN];
	float **freqextractAArray_ACQ[AVERAGECN];
	float **timeArray_ACQ[AVERAGECN];

	char TimeStamp[128] = { 0 };
	char filename[128] = { 0 };
	struct tm tm;
	time_t t = time(NULL);
	tm = *localtime(&t);
	// added by 2017-01-10 using synchronous multi-PLC time
	tm.tm_min = (int)(tm.tm_min / 5) * 5;	
	tm.tm_sec = 0;
	//---------------------------------------------------
	sprintf(TimeStamp, "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday
		, tm.tm_hour, tm.tm_min, tm.tm_sec);

	
	int SpeedLimit_LOW = 3;
	int SpeedLimit_HIGH = 70;
	/* average x time signal */
	for (int i = 0; i < AVERAGECN; i++)
	{
		motorspeed = getRawColumn(speedCn);		
		/* get motor speed data */
		for (int k = 0; k < speedCn; k++)
		{
			motorspeed[k] =  (float)SpeedCount;
		}		
		retval = 1;
#ifdef LOG
		if (retval != 0)
			write_log("MOTOR SPEED ACQUISITION FAILURE", TYPE_RECORD);
		else
			write_log("MOTOR SPEED ACQUISITION SUCCESS", TYPE_RECORD);
#endif
		for (int k = 0; k < speedCn; k++)
		{			
			if (motorspeed[k] < SpeedLimit_LOW || motorspeed[k] > SpeedLimit_HIGH)
			{
#ifdef ACQUISITION_DEBUG
				printf("CH = %d SPEED RPM ERROR!\r\n", k);
#endif
				retval = -1;
			}
		}
#ifdef LOG
		if (retval != 0)
		{
			write_log("MOTOR SPEED RPM ERROR", TYPE_RECORD);
		}
#endif

#ifdef DISPLAY_OUTPUT
		printf("\n\nmotor speed result : \n");
		debugprint(motorspeed, speedCn);						/* display result */ 
#endif
#ifdef SAVE
		sprintf(filename, "%04d%02d%02d%02d%02d-MotorSpeed.csv",
			tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
		retval = saveArray(filename, motorspeed, speedCn);
		if (retval != 0)
			printf("Save MotorSpeed failure!\r\n");
#endif

		freqextractFArray_ACQ[i] = getMemory(OctaveCn, ChCount * numID);
		freqextractAArray_ACQ[i] = getMemory(OctaveCn, ChCount * numID);
		timeArray_ACQ[i] = getMemory(timeCn, ChCount * numID);
		/* get vibration singal  */
		//retval = vibration_Acquistion_function(Fmax, Line, AVERAGECN, ChCount * numID, numID, OctaveCn,		
		//	timeCn, NBF, freqMin, freqMax, motorspeed,
		//	freqextractFArray_ACQ[i], freqextractAArray_ACQ[i], timeArray_ACQ[i], odk_mem);

		retval = vibration_Acquistion_function(Fmax, Line, AVERAGECN, ChCount * numID, numID, OctaveCn,
			timeCn, NBF, freqMin, freqMax, motorspeed,
			freqextractFArray_ACQ[i], freqextractAArray_ACQ[i], timeArray_ACQ[i]);

	}

	/* calculate average */
	freqextractFArray_AVG = AverageCal(freqextractFArray_ACQ, OctaveCn, ChCount * numID, AVERAGECN);		// cal freqextractFArray_AVG
	freqextractAArray_AVG = AverageCal(freqextractAArray_ACQ, OctaveCn, ChCount * numID, AVERAGECN);		// cal freqextractAArray_AVG
	timeArray_AVG = AverageCal(timeArray_ACQ, timeCn, ChCount * numID, AVERAGECN);						    // cal timeArray_AVG	
#ifdef DISPLAY_OUTPUT
	printf("\n\nmotor feature result : \n");
	printMemory(freqextractFArray_AVG, 30, ChCount * numID);		// display result
	printMemory(freqextractAArray_AVG, 30, ChCount * numID);		// display result
	printMemory(timeArray_AVG, 7, ChCount * numID);					// display result
#endif
#ifdef LOG
	if (retval != 0)
		write_log("MOTOR VIBRATION ACQUISITION FAILURE", TYPE_RECORD);
	else
		write_log("MOTOR VIBRATION ACQUISITION SUCCESS", TYPE_RECORD);
#endif

	/* get temperature data */
#ifdef ODK
	motortemperature = getRawColumn(temperatureCn);         /* memory allocation */       
	retval = getTemperature(motortemperature, odk_mem);		/* get tempeature data */    	 
#ifdef LOG
	if (retval != 0)
		write_log("MOTOR TEMPERATURE ACQUISITION FAILURE", TYPE_RECORD);
	else
		write_log("MOTOR TEMPERATURE ACQUISITION SUCCESS", TYPE_RECORD);
#endif
#else

	motortemperature = getIO(temperatureCn);
	//motortemperature = getTemperature_demo(temperatureCn, 50.2f);	
	
/*	
	motortemperature = getRawColumn(temperatureCn);         // memory allocation 
	for (int k = 0; k < temperatureCn; k++)
	{
		motortemperature[k] = 0.0f;
		retval = 1;
	}
*/


#endif
#ifdef DISPLAY_OUTPUT
	printf("\n\nmotor temperature result : \n");
	debugprint(motortemperature, speedCn);						// display result
#endif
#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-MotorTemperature.csv",
		tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
	retval = saveArray(filename, motortemperature, speedCn);
	if (retval != 0)
		printf("Save MotorTemperature failure!\r\n");
#endif

	/* update data in memory vector */	
	// added by 2017-01-09 motor speed convert from hz to rpm(x60)
	for (int i = 0; i < speedCn; i++)
	{
		motorspeed[i] *= 60;
	}
	//------------------------------------------------------------
	vibration_update_memory(freqextractFArray_AVG, freqextractAArray_AVG, timeArray_AVG,
		motorspeed, motortemperature);

	if (StoreInterval != 0)
		++counter;
	/* write rawdta to file */
	if (counter >= StoreInterval  && StoreInterval != 0)
	{		
		wirite_all_to_file(&tm, freqextractFArray_AVG, freqextractAArray_AVG, timeArray_AVG,
			motorspeed, motortemperature);
		counter = 0;
	}

	// free memory	
	free(motorspeed);
	free(motortemperature);
	for (int i = 0; i < AVERAGECN; i++)
		freeMemory(freqextractFArray_ACQ[i], OctaveCn);
	for (int i = 0; i < AVERAGECN; i++)
		freeMemory(freqextractAArray_ACQ[i], OctaveCn);
	for (int i = 0; i < AVERAGECN; i++)
		freeMemory(timeArray_ACQ[i], timeCn);
	freeMemory(freqextractFArray_AVG, OctaveCn);
	freeMemory(freqextractAArray_AVG, OctaveCn);
	freeMemory(timeArray_AVG, timeCn);

#ifdef FPC_MODE
	char* s;

	/* publish every channel  result */
	for (int i = 1; i <= ChCount * numID; i++)
	{
		
		s = json_rawdata_part_one(TimeStamp, m_FFdata, m_FAdata, m_Tmdata, i, ChCount * numID);
		if (strlen(s) > 0 && connected == true)
		{
			mosquitto_publish(mosq, &mid_sent, cfg.topic, strlen(s), s, cfg.qos, cfg.retain);
			++mid_sent;
			Sleep(1000);
			free(s);
		}
	}

	/* publish  speed and temperature */
	s = json_rawdata_part_two(TimeStamp, m_motorSpeed, m_motorTemp);
	mosquitto_publish(mosq, &mid_sent, cfg.topic, strlen(s), s, cfg.qos, cfg.retain);
	++mid_sent;
	Sleep(1000);
	free(s);


#else
	len = json_rawdata_to_string(m_payload, TimeStamp, m_FFdata, m_FAdata, m_Tmdata, m_motorSpeed, m_motorTemp);
	mosquitto_publish(mosq, &mid_sent, cfg.topic, len, m_payload, cfg.qos, cfg.retain);
	++mid_sent;
#endif

	return len;

}

/* timer  handler */
void* timer_handler_run(void* o)
{
	struct timespec timespec_start;
	struct timespec timespec_end;

	int32_t i = 0;
	int32_t count = 0;

	while (m_exit == false)
	{
		clock_gettime(CLOCK_MONOTONIC, &timespec_start);

		// put your code

		count = vector_length(m_timer_collection);

		for (i = 0; i < count; ++i)
		{
			timer_c* timer = vector_get(m_timer_collection, i);

			if (timer == NULL)
			{
				continue;
			}

			if (timer->enabled == false)
			{
				continue;
			}

			struct timespec timer_end;

			clock_gettime(CLOCK_MONOTONIC, &timer_end);

			int32_t diff = abs((int32_t)((timer_end.tv_sec * 1000 + (timer_end.tv_nsec / 1000000)) - (timer->start.tv_sec * 1000 + (timer->start.tv_nsec / 1000000))));

			if (diff == 0)
			{
				usleep(1);
				continue;
			}

			timer->elapsed -= diff;

			clock_gettime(CLOCK_MONOTONIC, &timer->start);

			if (timer->elapsed > 0)
			{
				continue;
			}

			timer_enabled(timer, timer->interval, false);

			if (timer->timeup != NULL)
			{
				timer->timeup(o, timer);
			}
		}

		clock_gettime(CLOCK_MONOTONIC, &timespec_end);

		int32_t tdiff = abs((int32_t)((timespec_end.tv_sec * 1000 + (timespec_end.tv_nsec / 1000000)) - (timespec_start.tv_sec * 1000 + (timespec_start.tv_nsec / 1000000))));

		if (tdiff == 0)
		{
			usleep(5000);
		}
	}

	m_end_thread = true;

	return NULL;
}

/* vibrtation calculation  time up */
void on_data_report_timeup(void* sender, timer_c* timer)
{

	m_fft_process = true;
	m_len = vibration_fft_cal();

/*	if (m_len > 0)
	{
		pub_flag = true;
	}  */

	timer_enabled(m_timer_data_report, m_timer_data_report->interval, true);

	m_fft_process = false;
}

void mqtt_connect_callback(struct mosquitto *mosq, void *obj, int result)
{
	int i;
	struct mosq_config *cfg;

	assert(obj);
	cfg = (struct mosq_config *)obj;

	if (!result){
		/* connect to brker success */
		fprintf(stdout, "mqtt broker connecting...\n");
		connected = true;
		/* subscribe topics to broker */
		for (i = 0; i<cfg->topic_count; i++){
			mosquitto_subscribe(mosq, NULL, cfg->topics[i], cfg->qos);
		}
	}
	else{
		if (result && !cfg->quiet){
			fprintf(stderr, "%s\n", mosquitto_connack_string(result));
		}
	}

}

void mqtt_disconnect_callback(struct mosquitto *mosq, void *obj, int rc)
{
	write_log("mqtt disconect", TYPE_RECORD);
	connected = false;
}

void mqtt_publish_callback(struct mosquitto *mosq, void *obj, int mid)
{
	//fprintf(stderr, "published\n");

	//  if(disconnect_sent == false){
	//	mosquitto_disconnect(mosq);
	//	disconnect_sent = true;
	//}
}

void mqtt_subscribe_callback(struct mosquitto *mosq, void *obj, int mid, int qos_count, const int *granted_qos)
{
  /* 	int i;
	struct mosq_config *cfg;

	assert(obj);
	cfg = (struct mosq_config *)obj;

	if (!cfg->quiet) fprintf( stdout,"Subscribed (mid: %d): %d", mid, granted_qos[0] );
	for (i = 1; i<qos_count; i++){
		if (!cfg->quiet) fprintf( stdout, ", %d", granted_qos[i]);
	}
	if (!cfg->quiet) fprintf( stdout, "\n");

	fflush(stdout); */
}

void mqtt_log_callback(struct mosquitto *mosq, void *obj, int level, const char *str)
{
	printf("%s\n", str);
}

/*  Message Command format    
comman request sample 
{  
   "id": "P0001",
   "command": "write_req",
   "time": "2016-09-20 09:23:53",
   "data": {
      "SamplingRate":"30",
	  "StoreInterval":"0",
	  "Fmax":"2048",
	  "Line":"16384",
	  "NBF":"2.0",
	  "freqMin":"10.0",
	  "freqMax":"1000.0"
	  }
}

comman respnse sample
{  
   "id": "P0001",
   "command": "write_rsp",
   "data_num": "1",
   "time": "2016-09-20 09:24:39",
   "data": {
       "result": "OK",
	   "error_code": "NO_ERROR"
	   }
}
*/
void mqtt_message_callback(struct mosquitto *mosq, void *obj, const struct mosquitto_message *message)
{
	struct mosq_config *cfg_sub;
	int relt =-1;
	static char m_message[2048];
	char * rsp_payload;
	VIBRATION_PRARMETER* new_vb = (VIBRATION_PRARMETER*)malloc(sizeof(VIBRATION_PRARMETER));
	RESULT_TYPE result = 1 ;
	ERROR_CODE code = 1 ;

	/* fft processing .... return busy code */
	if (m_fft_process == true)
	{
		rsp_payload = json_respone_code_to_string(PLC_Name, RESULT_ERROR, CODE_SYSTEM_BUSY);
		if (connected == true)
		{
			mosquitto_publish(mosq, &mid_sent, cfg.control_topic, strlen(rsp_payload), rsp_payload, cfg.qos, cfg.retain);
			++mid_sent;
		}
		free(rsp_payload);
		return;
	}

	assert(obj);
	cfg_sub = (struct mosq_config *)obj;

	if (message->payloadlen && message->payloadlen < 2047)
	{
		if (strcmp(m_message, (char*)message->payload) == 0)
		{
			/*duplicate message */

		}
		else {
			if (strcmp( message->topic, cfg.topics[0]) == 0)
			{	
				/* topic for me */
				strcpy(m_message, (char*)message->payload);
				
				relt = json_string_to_vibration_parameter(PLC_Name, m_message, new_vb, &result, &code);

				if (relt == 0)
				{
					/* update parameter */
					parameter_update_and_save(new_vb);			
					write_log("Parameter is update by remote user", TYPE_RECORD);
				}

				/* publish result   */
				rsp_payload = json_respone_code_to_string(PLC_Name, result, code);
				if ( connected == true)
				{
					mosquitto_publish(mosq, &mid_sent, cfg.control_topic , strlen(rsp_payload), rsp_payload, cfg.qos, cfg.retain);
					++mid_sent;
				}
				free(rsp_payload);
			}
		}
	}
	else {
		/* payload len is zero */
		;
	}

	free(new_vb);

	return;

}

/* for mqtt loop */
void* mqtt_loop(void* o)
{
	int rc = -1;

	mosquitto_lib_init();

	/*client_id_generate(&cfg, "mosqpub");*/

	mosq = mosquitto_new(cfg.id, cfg.clean_session, &cfg);

	if (client_opts_set(mosq, &cfg)){
		fprintf(stderr, "mqtt opt set error\n");
		return NULL;
	}
	
	if (cfg.debug){
		mosquitto_log_callback_set(mosq, mqtt_log_callback);
		mosquitto_subscribe_callback_set(mosq, mqtt_subscribe_callback);
	}
	mosquitto_connect_callback_set(mosq, mqtt_connect_callback);
	mosquitto_disconnect_callback_set(mosq, mqtt_disconnect_callback);
	mosquitto_publish_callback_set(mosq, mqtt_publish_callback);
	mosquitto_message_callback_set(mosq, mqtt_message_callback);

	/* conect broker */
	while (rc != 0)
	{
		rc = client_connect(mosq, &cfg);
		if (rc) {			
			fprintf( stderr, "mqtt connect fail, reconnecting...\n");
			mosquitto_lib_init();
			Sleep(5000);
		}	
	}

	mosquitto_loop_start(mosq);
	
	while (1){

		/* reconnect if network disconnect */
		if (rc){
			rc = mosquitto_reconnect(mosq);
			write_log("mqtt reconecting", TYPE_RECORD);
		}
		
		Sleep(3000);
		rc = mosquitto_loop(mosq, -1, 1);
		

		/* publish message */
/*		if (rc == 0 && pub_flag == true && connected == true)
		{
			mosquitto_publish(mosq, &mid_sent, cfg.topic, m_len, m_payload, cfg.qos, cfg.retain);
			++mid_sent;
			pub_flag = false;  
		}
		else */ if (rc != 0 || connected != true)
		{ 			
			fprintf(stderr, "error..., rc=%d, connected=%d \n", rc, connected);
		}


	}

}

/* main loop */
int main(int argc, char *argv[])
{
	
#ifdef WIN32
	if (argc == 2){
		if (!strcmp(argv[1], "run")){
			service_run();
			return 0;
		}
		else if (!strcmp(argv[1], "install")){
			service_install();
			return 0;
		}
		else if (!strcmp(argv[1], "uninstall")){
			service_uninstall();
			return 0;
		}
	}
#endif

/*	time_t my_time = get_t_time_from_string("2016-09-19 16:25:20");
	time_t now_time = time(NULL);
	
	double diff = fabs( difftime(my_time, now_time) );

	printf("%f\n", diff);

	if (my_time != 0) {
		struct tm my_tm = *localtime(&now_time);
		printf("%d\n", my_tm.tm_sec);
		printf("%d\n", my_tm.tm_min);
	}
	
	system("pause");

	char* pS = json_respone_code_to_string(PLC_Name, RESULT_OK, CODE_NO_ERROR);

	printf("%s", pS);

	free(pS);

	system("pause");


	VIBRATION_PRARMETER * myvb;

	char cmdString[2048];
	FILE *fp1;

	myvb = (VIBRATION_PRARMETER*)malloc(sizeof(VIBRATION_PRARMETER));

	fp1 = fopen("json.txt", "r");

	fread(cmdString, 1,  2047 , fp1);

	printf("%s\n", cmdString);

	fclose(fp1);

	//json_string_to_vibration_parameter(PLC_Name, cmdString, myvb);

	//printf("time:%s\n", myvb->time);

	//system("pause");
	*/

	load_config_file("config.ini");

	/* inital vibration memory */
	vibration_init();

#ifdef ODK
	/* inital odk memory ara */
	odk_mem = getSharedMemory(SHMEMSIZE);
#endif 

//	system("pause");

	/* initial timer collection pool and time interval */
	m_timer_collection = vector_instance_new(10, NULL);
	/* create new timer for publish report */
	m_timer_data_report = timer_new();
	m_timer_data_report->interval = (int32_t)TIME_IN_SECOND(SamplingRate);
	/* regiester into timer collection pool */
	timer_add(m_timer_collection, m_timer_data_report, on_data_report_timeup);

	/* start timer loop */
	m_thread_ponter = thread_create(timer_handler_run, (void*)NULL);

	timer_enabled(m_timer_data_report, m_timer_data_report->interval, true);

	run = 1;

	/* start mqtt loop */
	m_mqtt_thread_ponter = thread_create(mqtt_loop, (void*)NULL);

	write_log("SYSTEM START", TYPE_RECORD);

	
#ifdef WIN32
	signal(SIGINT, handle_sigint);
	signal(SIGTERM, handle_sigint);

	/* User command, daemon usage ... */
	while (run)
	{
		Sleep(3000);
	}
	m_exit = true;
#else
	while (run)
	{
		char buffer[256];

		fprintf(stdout, "#");

		scanf("%s", buffer);

		if (strcmp("help", buffer) == 0)
		{
			fprintf(stdout, "exit: exit program.\n");
		}
		else if (strcmp("exit", buffer) == 0)
		{
			m_exit = true;
			break;
		}
		else
		{
		}
	}
#endif
	/*  Waiting for the  end of thread flag is set as false */
	while (m_end_thread == false)
	{
		usleep(100);
	}

	thread_destroy(&m_thread_ponter);

	int count = vector_length(m_timer_collection);
	int i;
	for (i = 0; i < count; ++i)
	{
		timer_c* timer = vector_get(m_timer_collection, i);

		timer_destroy(&timer);
	}

	vector_remove_all(m_timer_collection);
	vector_destroy(&m_timer_collection);

	vibration_release();

	thread_destroy(&m_mqtt_thread_ponter);
	mosquitto_disconnect(mosq);
	mosquitto_destroy(mosq);
	mosquitto_lib_cleanup();

	write_log("System exit", TYPE_RECORD);

	return 0;

}
