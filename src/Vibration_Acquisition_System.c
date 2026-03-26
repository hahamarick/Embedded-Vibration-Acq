#include"Acquistion_Function.h"
#include"log.h"
#include<direct.h>
#include"fftw3.h"
#include"usb2405.h"
#include"usbdask.h"


int vibration_Acquistion_function(int Fmax, int Line, int AverageCn, int ChCount, int numID, int OctaveCn,
	int timeCn, float NBF, float freqMin, float freqMax, float *motorspeed,
	float** ppmatrix1, float** ppmatrix2, float** ppmatrix3)
{
	int SampleRate = (int)(2.0f * Fmax);
	int TimeSample = (int)(2.0f * Line);

	int i, j;
	int retVal = 0;
	int freqCn = TimeSample / 2 + 1;

	// time & stroge setting
	__time64_t  long_time; // �ܼƫŧi 
	_time64(&long_time);
	errno_t err;
	struct tm newtime;
	err = _localtime64_s(&newtime, &long_time);
	// added by 2017-01-10 using synchronous multi-PLC time
	newtime.tm_min = (int)(newtime.tm_min / 5) * 5;
	newtime.tm_sec = 0;
	//---------------------------------------------------	
	//#ifdef SAVE
	char filename[80];
	//#endif

	// memory get
	// signal	
	/*--------------------------------------------------------------------------------------------------------------*/
	float **tempArray = getMemory(TimeSample, ChCount);
	float **signalArray = getMemory(TimeSample, ChCount);
	/*--------------------------------------------------------------------------------------------------------------*/
	// cal acceleration spectrum
	float *sigVector;
	float **fftArray = getMemory(freqCn, 2);
	float **ACCSpectrumArray = getMemory(freqCn, ChCount + 1);
	// cal velocity spectrum
	float *freqVector;
	float *spcetVector;
	float **VELSpectrumArray = getMemory(freqCn, ChCount + 1);
	// cal spectrum feature
	float **freqtempArray = getMemory(OctaveCn, 2);
	float **freqextractFArray = getMemory(OctaveCn, ChCount);
	float **freqextractAArray = getMemory(OctaveCn, ChCount);
	// cal time feature
	float *dataVector;
	float **timeArray = getMemory(timeCn, ChCount);
	
	int retval = -1;

	// Vibration signal acquistion
#ifndef ADLINK
	// signal generate	
	// float freq = freq1X;
	
	float spectrum = 0.5;
	int sigTypeVector[12] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
	sigGentfun(SampleRate, TimeSample, ChCount, motorspeed, spectrum, sigTypeVector, signalArray);
	retVal = 1;
#else
	//int retval = getVibration(SampleRate, TimeSample, ChCount, signalArray, mem);
	//int retval = usb2405(0, (U32)TimeSample, (float)SampleRate, signalArray);
	/*--------------------------------------------------------------------------------------------------------------*/
	for (int numIndex = 0; numIndex < numID; numIndex++)
	{
		int nCardID = numIndex;
		int tempIndex = ChCount / numID;
		retval = usb2405(nCardID, (U32)TimeSample, (float)SampleRate, tempArray);
		printf("nCardId = %d, retval = %d\r\n", nCardID, retval);		
		if (retval < 0)
			printf("VIBRATION ACQUISITION ERROR!\r\n");
		for (i = 0; i < TimeSample; i++)
		{
			for (j = 0; j < tempIndex; j++)
				signalArray[i][j + numIndex * tempIndex] = tempArray[i][j];
		}
		printf("nCardId = %d Finished!\n", nCardID);
	}
	freeMemory(tempArray, TimeSample);
	//retval = usb2405(0, (U32)TimeSample, (float)SampleRate, signalArray);
	/*--------------------------------------------------------------------------------------------------------------*/
	if (retval < 0)
	{
		printf("VIBRATION ACQUITION FAILURE!\n");
	}
	else
	{
		for (int i = 0; i < ChCount; i++)
			for (int j = 0; j < TimeSample; j++)
			{
				signalArray[j][i] = signalArray[j][i] * 10;
			}
	}
#endif
#ifdef VIB_LOG
	if (retval != 0)
		write_log("VIBRATION ACQUISTION FAILURE", TYPE_RECORD);
	else
		write_log("VIBRATION ACQUISTION SUCCESS", TYPE_RECORD);
#endif
#ifdef PRINT
	printMemory(signalArray, TimeSample, ChCount);
#endif

	// checking Motor Speed for vibration signal
	for (i = 0; i < ChCount; i++)
	{
		if (motorspeed[i] < 3 || motorspeed[i] > 70)
			for (j = 0; j < TimeSample; j++)
			{
				signalArray[j][i] = 0;
			}
	}

	// HIGH PASS FILTER	
#ifdef FILTER
	int cutoff = 20;
	filterfun(signalArray, SampleRate, cutoff, TimeSample, ChCount);
#endif

#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-signal.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, signalArray, TimeSample, ChCount);
#endif

	// HANN_WINDOW
#ifdef HANN_WINDOW
	float hann = 0.0f;
	float PI = 3.141592653589793f;
	for (j = 0; j < ChCount; j++)
	{
		for (i = 0; i < TimeSample; i++)
		{
			hann = 0.5f - 0.5f * cos(2.0f * PI * float(i) / (float(SampleRate) - 1.0f));
			signalArray[i][j] = hann * signalArray[i][j];
		}
	}
#ifdef VIB_LOG
	if (retval != 0)
		write_log("HANN_WINDOW FAILURE", TYPE_RECORD);
	else
		write_log("HANN_WINDOW SUCCESS", TYPE_RECORD);
#endif
#ifdef PRINT
	debug2Dprint(signalArray, TimeSample, ChCount);
#endif
#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-signal_hann.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, signalArray, TimeSample, ChCount);
#endif
#endif

	// FFT transform
	float BW = (float)(SampleRate) / (float)(TimeSample);
	for (i = 0; i < ChCount; i++)
	{
		sigVector = getColumn(signalArray, TimeSample, i);
		FFT_Transform(sigVector, SampleRate, TimeSample, freqCn, fftArray);
		if (i == 0)
		{
			for (j = 0; j < freqCn; j++)
			{
				ACCSpectrumArray[j][i] = fftArray[j][0] * BW;
				ACCSpectrumArray[j][i + 1] = fftArray[j][1];
			}
		}
		else
		{
			for (j = 0; j < freqCn; j++)
			{
				ACCSpectrumArray[j][i + 1] = fftArray[j][1];
			}
		}
		free(sigVector);
	}
#ifdef VIB_LOG
	if (retval != 0)
		write_log("FFT TRANSFORM FAILURE", TYPE_RECORD);
	else
		write_log("FFT TRANSFORM SUCCESS", TYPE_RECORD);
#endif
#ifdef PRINT
	printMemory(ACCSpectrumArray, freqCn, ChCount + 1);
#endif
#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-ACCSpectrumData.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, ACCSpectrumArray, freqCn, ChCount + 1);
#endif

	// Accerlation convert veloity spectrum	
	freqVector = getColumn(ACCSpectrumArray, freqCn, 0);
	for (i = 0, j = 0; i < ChCount; i++)
	{
		spcetVector = getColumn(ACCSpectrumArray, freqCn, i + 1);
		if (i == 0)
		{
			for (j = 0; j < freqCn; j++)
			{
				VELSpectrumArray[j][i] = freqVector[j];
			}
		}
		for (j = 0; j < freqCn; j++)
		{
			VELSpectrumArray[j][i + 1] = acc2vel(freqVector[j], spcetVector[j]);
		}
		// added by 2017-03-13 velociyt sptrume < 10Hz don't calculation----------
		for (j = 0; j < 10 * (int)(1.0 / BW) + 1; j++)
		{
			VELSpectrumArray[j][i + 1] = spcetVector[j];
		}
		// -----------------------------------------------------------------------
		free(spcetVector);
	}
	free(freqVector);
#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-VELSpectrumData.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, VELSpectrumArray, freqCn, ChCount + 1);
#endif

	// Calculation spectrum feature
	freqVector = getColumn(VELSpectrumArray, freqCn, 0);
	float ratioVal = (float)(TimeSample / (float)(SampleRate));
	for (i = 0; i < ChCount; i++)
	{
		float freq1X = motorspeed[i];
		spcetVector = getColumn(VELSpectrumArray, freqCn, i + 1);
		freqExtraction(freqVector, spcetVector, freq1X, OctaveCn, freqCn, ratioVal, freqtempArray);
		for (j = 0; j < OctaveCn; j++)
		{
			freqextractFArray[j][i] = freqtempArray[j][0];
			freqextractAArray[j][i] = freqtempArray[j][1];
		}
		free(spcetVector);
	}
	free(freqVector);
#ifdef VIB_LOG
	if (retval != 0)
		write_log("SPECTRUM FEATURE EXTRACTION FAILURE", TYPE_RECORD);
	else
		write_log("SPECTRUM FEATURE EXTRACTION SUCCESS", TYPE_RECORD);
#endif
#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-freqextractFData.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, freqextractFArray, OctaveCn, ChCount);
	sprintf(filename, "%04d%02d%02d%02d%02d-freqextractAData.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, freqextractAArray, OctaveCn, ChCount);
#endif

	// Calculation time_series feature
	freqVector = getColumn(ACCSpectrumArray, freqCn, 0);
	for (i = 0; i < ChCount; i++)
	{
		//mean min max
		sigVector = getColumn(signalArray, TimeSample, i);
		dataVector = timeExtraction(sigVector, TimeSample);
		for (j = 0; j < 3; j++)
		{
			timeArray[j][i] = dataVector[j];
		}
		free(sigVector);

		// acc freq1X rms 		
		spcetVector = getColumn(ACCSpectrumArray, freqCn, i + 1);
		timeArray[3][i] = vel2acc(freqextractFArray[1][i], freqextractAArray[1][i]);
		timeArray[4][i] = rmsCal(freqVector, spcetVector, NBF, freqCn, freqMin, freqMax);
		free(spcetVector);

		// vel freq1X rms
		spcetVector = getColumn(VELSpectrumArray, freqCn, i + 1);
		timeArray[5][i] = freqextractAArray[1][i];
		timeArray[6][i] = rmsCal(freqVector, spcetVector, NBF, freqCn, freqMin, freqMax);
		free(spcetVector);
		free(dataVector);
	}
	free(freqVector);
#ifdef VIB_LOG
	if (retval != 0)
		write_log("TIME_SERIES FEATURE EXTRACTION FAILURE", TYPE_RECORD);
	else
		write_log("TIME_SERIES FEATURE EXTRACTION SUCCESS", TYPE_RECORD);
#endif
#ifdef SAVE
	sprintf(filename, "%04d%02d%02d%02d%02d-timeData.csv",
		newtime.tm_year + 1900, newtime.tm_mon + 1, newtime.tm_mday, newtime.tm_hour, newtime.tm_min);
	save2DArray(filename, timeArray, 7, ChCount);
#endif

	// copy data
	for (int i = 0; i < OctaveCn; i++)
	{
		for (int j = 0; j < ChCount; j++)
		{
			ppmatrix1[i][j] = freqextractFArray[i][j];
			ppmatrix2[i][j] = freqextractAArray[i][j];
		}
	}
	for (int i = 0; i < timeCn; i++)
	{
		for (int j = 0; j < ChCount; j++)
		{
			ppmatrix3[i][j] = timeArray[i][j];
		}
	}

	// free memory
	freeMemory(signalArray, TimeSample);
	freeMemory(fftArray, freqCn);
	freeMemory(ACCSpectrumArray, freqCn);
	freeMemory(VELSpectrumArray, freqCn);
	freeMemory(freqtempArray, OctaveCn);
	freeMemory(freqextractFArray, OctaveCn);
	freeMemory(freqextractAArray, OctaveCn);
	freeMemory(timeArray, 7);

	return retval;
}


float **AverageCal(float **ppmatrix[], int row, int col, int AverageCn)
{
	float **matrix_avg = getMemory(row, col);
	for (int j = 0; j < row; j++)					// initialize matrix_avg 
		for (int k = 0; k < col; k++)
			matrix_avg[j][k] = 0;

	for (int i = 0; i < AverageCn; i++)						// cal average
		for (int j = 0; j < row; j++)
			for (int k = 0; k < col; k++)
				matrix_avg[j][k] = matrix_avg[j][k] + ppmatrix[i][j][k];

	for (int j = 0; j < row; j++)
		for (int k = 0; k < col; k++)
			matrix_avg[j][k] = matrix_avg[j][k] / AverageCn;

	return matrix_avg;
}