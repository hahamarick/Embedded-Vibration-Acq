/* define the function for vibration caluation modules */
#ifndef VIBRATION_ACQUISTION_SYSTEM_H
#define VIBRATION_ACQUISTION_SYSTEM_H
#include<stdio.h>
#include<stdlib.h>
#include<math.h>
#include<time.h>
#include<string.h>

/*
int vibration_Acquistion_function(int Fmax, int Line, int AverageCn, int ChCount, int numID, int OctaveCn,
	int timeCn, float NBF, float freqMin, float freqMax, float *motorspeed,
	float** ppmatrix1, float** ppmatrix2, float** ppmatrix3, int* mem);
	*/

int vibration_Acquistion_function(int Fmax, int Line, int AverageCn, int ChCount, int numID, int OctaveCn,
	int timeCn, float NBF, float freqMin, float freqMax, float *motorspeed,
	float** ppmatrix1, float** ppmatrix2, float** ppmatrix3);

float** AverageCal(float **ppmatrix[], int row, int col, int AverageCn);

#endif