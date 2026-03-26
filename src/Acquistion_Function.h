/* define the function for vibration caluation modules */
#ifndef ACQUISTION_FUNCTION_H
#define ACQUISTION_FUNCTION_H

#include<stdio.h>
#include<stdlib.h>
#include<stdint.h>
#include<math.h>
#include<time.h>
#include<string.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<direct.h>
#include"fftw3.h"
#include <errno.h>
#include "modbus.h"
/*
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>

#include <modbus.h>
*/

#define RTU
#define MAX_READ_REGISTERS 8


float **getMemory(int row, int col);
void freeMemory(float** Array, int row);
float *getRawColumn(int size);
float *getRaw(float** matrix, int row, int col);
float *getColumn(float** matrix, int row, int col);
void debugprint(float* debugVector, int Count);
void printMemory(float** debugArray, int row, int col);
void sigGentfun(int SampRate, int TimeSample, int Ch, float* motorspeed, float spectrum, int* sigTypeVector, float **signalArray);
int save2DArray(char filename[128], float** dataArray, int rows, int cols);
int saveArray(char filename[128], float* dataArray, int rows);
float** FFT_Transform(float* signalVector, int Fs, int Tr, int freqCn, float **dataArray);
float acc2vel(float freqVal, float accampVal);
float** freqExtraction(float* freqVector, float* spectrumVector, float freq1X, int OctaveCn, int vectorInx, float ratioVal, float** dataArray);
float* timeExtraction(float* sigVector, int N);
float vel2acc(float freqVal, float velampVal);
float rmsCal(float* freqVector, float* specVecotor, float NBF, int freqCn, float freqMin, float freqMax);
float* hann_window(float *sigvector, int Tr);

#ifdef ODK
int getVibration(int SampeRate, int TimeSample, int ChCount, float **signalArray, int *mem);
int getSpeed(float* motorspeed, int *mem);
int getTemperature(float* motortemperature, int *mem);
/* simulate functions */
#else
float *getSpeed_demo(int MotorCn, float speed);
float *getTemperature_demo(int tempCn, float tempval);
float *getIO(int tempCn);
#endif

void filterfun(float **signalArray_org, int Fs, int Fc, int rows, int cols);

#endif