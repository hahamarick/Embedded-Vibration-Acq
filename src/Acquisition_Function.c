#include"Acquistion_Function.h"
#define PI 3.141592f

#ifdef ODK
#include "dllAPI.h"
#endif

// getMemory function
float **getMemory(int row, int col)
{
	float** res = (float**)malloc(sizeof(float*)*row);
	for (int i = 0; i < row; i++)
	{
		res[i] = (float*)malloc(sizeof(float)*col);
	}
	for (int i = 0; i < row; i++)
		for (int j = 0; j < col; j++)
			res[i][j] = 0;
	return res;
}


// freeMemory
void freeMemory(float** Array, int row)
{
	int i = 0;
	for (i = 0; i < row; i++)
	{
		free(Array[i]);
	}
	free(Array);
}


// getRawColumn
float *getRawColumn(int size)
{
	float* res = (float*)malloc(sizeof(float)*size);
	for (int i = 0; i < size; i++)
		res[i] = 0;
	return res;
}


// getRaw
float *getRaw(float** matrix, int row, int col)
{
	int i;
	float *vector = getRawColumn(col);
	for (i = 0; i < col; i++)
	{
		vector[i] = matrix[row][i];
		//printf("%2.2f\t", matrix[row][i]);
	}
	return vector;
	free(vector);
}


// getColumn
float *getColumn(float** matrix, int row, int col)
{
	int i;
	float *vector = getRawColumn(row);
	for (i = 0; i < row; i++)
	{
		vector[i] = matrix[i][col];
		//printf("%2.2f\t", vector[i]);	 
	}
	return vector;
	free(vector);
}


// debugprint
void debugprint(float* debugVector, int Count)
{
	int i;
	for (i = 0; i < Count; i++)
	{
		printf("%2.3f\t", debugVector[i]);
	}
	printf("\n\n");
}


// printMemory
void printMemory(float** debugArray, int row, int col)
{
	int i, j;
	for (i = 0; i < row; i++)
	{
		for (j = 0; j < col; j++)
		{
			printf("%2.2f\t", debugArray[i][j]);
		}
		printf("\n");
	}
	printf("\n\n");
}


// sigGentfun
void sigGentfun(int SampRate, int TimeSample, int Ch, float* motorspeed, float spectrum, int* sigTypeVector, float **signalArray)
{
	int i = 0, j = 0;
	int sigType = 0;
	float Ts = 1.0f / (float)SampRate;
	float w = 2.0f * PI;
	float amp = 0.0f, Rtmp = 0.0f;
	float freq = 0.0f;

	for (j = 0; j < Ch; j++)
	{
		freq = motorspeed[j];
		sigType = sigTypeVector[j];
		amp = (spectrum / 0.707f * w * freq) / 9800.0f;
#ifdef DEBUG		
		printf("%d\n", sigType);	//debug
#endif		
		switch (sigType)
		{
		case 0:
			for (i = 0; i < TimeSample; i++)
			{
				Rtmp = (float)(rand() % 10);
				signalArray[i][j] = (float)( (1.0f * amp / (1.000f / 1.000f)) * sin(w * (1.0f * freq) * Ts * i) +
					(1.0f * amp / (1.000f / 0.100f)) * sin(w * (2.0f * freq) * Ts * i) +
					(1.0f * amp / (1.000f / 0.050f)) * sin(w * (3.0f * freq) * Ts * i) +
					(1.0f * amp / (1.000f / 0.050f)) * sin(w * (4.0f * freq) * Ts * i) +
					(1.0f * amp / (1.000f / 10.00f)) * sin(w * (5.0f * Rtmp * freq) * Ts * i ));
				if (Rtmp < 1)
				{
					signalArray[i][j] = signalArray[i][j] * 2.0f;
				}
				//					printf("amp = %f\n", amp);
				//					printf("w = %f\n", w);
				//					printf("%d = %f\n", i, signalArray[i][j]);				
			}
			printf("The signal type is normal!\n");
			break;

		case 1:
			for (i = 0; i < TimeSample; i++)
			{
				Rtmp = (float)(rand() % 10);
				signalArray[i][j] =(float)( (2.00f * amp / (1.000f / 1.000f)) * sin(w * (1.0f * freq) * Ts * i) +
					(4.00f * amp / (1.000f / 0.100f)) * sin(w * (2.0f * freq) * Ts * i) +
					(6.00f * amp / (1.000f / 0.001f)) * sin(w * (3.0f * freq) * Ts * i) +
					(8.00f * amp / (1.000f / 0.001f)) * sin(w * (4.0f * freq) * Ts * i) +
					(1.00f * amp / (1.000f / 10.00f)) * sin(w * (5.0f * Rtmp * freq) * Ts * i));
				if (Rtmp < 1)
				{
					signalArray[i][j] = signalArray[i][j] * 2.0f;
				}
			}
			//x=1*sin(2*pi*freq*t)+(0.1+(rand(1)/3))*sin(2*pi*(2*freq)*t)+0*sin(2*pi*(3*freq)*t)+0*sin(2*pi*(4*freq)*t);			
			printf("The signal type is unbal!\n");
			break;

		case 2:
			for (i = 0; i < TimeSample; i++)
			{
				Rtmp = (float)(rand() % 10);
				signalArray[i][j] = (float) ( (2.00f * amp / (1.000f / 1.000f)) * sin(w * (1.0f * freq) * Ts * i) +
					(4.00f * amp / (1.000f / 0.700f)) * sin(w * (2.0f * freq) * Ts * i) +
					(6.00f * amp / (1.000f / 0.200f)) * sin(w * (3.0f * freq) * Ts * i) +
					(8.00f * amp / (1.000f / 0.001f)) * sin(w * (4.0f * freq) * Ts * i) +
					(1.00f * amp / (1.000f / 10.00f)) * sin(w * (5.0f * Rtmp * freq) * Ts * i) );
				if (Rtmp < 1)
				{
					signalArray[i][j] = signalArray[i][j] * 2.0f;
				}
			}
			//x=1*sin(2*pi*freq*t)+0.6*sin(2*pi*(2*freq)*t)+0.2*sin(2*pi*(3*freq)*t)+0.05*sin(2*pi*(4*freq)*t)+0.05*sin(2*pi*(5*freq)*t);				
			printf("The signal type is shaft!\n");
			break;

		case 3:
			for (i = 0; i < TimeSample; i++)
			{
				Rtmp = (float)(rand() % 10);
				signalArray[i][j] =(float)( (2.00f * amp / (1.000f / 0.800f)) * sin(w * (1.0f * freq) * Ts * i) +
					(4.00f * amp / (1.000f / 1.000f)) * sin(w * (2.0f * freq) * Ts * i) +
					(6.00f * amp / (1.000f / 0.800f)) * sin(w * (3.0f * freq) * Ts * i) +
					(8.00f * amp / (1.000f / 0.200f)) * sin(w * (4.0f * freq) * Ts * i) +
					(1.00f * amp / (1.000f / 10.00f)) * sin(w * (5.0f * Rtmp * freq) * Ts * i) );
				if (Rtmp < 1)
				{
					signalArray[i][j] = signalArray[i][j] * 2.0f;
				}
			}
			//x=(0.8+(randn(1)/3))*sin(2*pi*freq*t)+1*sin(2*pi*(2*freq)*t)+(0.8+(randn(1)/3))*sin(2*pi*(3*freq)*t)+(0.1+(rand(1)/5))*sin(2*pi*(4*freq)*t);			
			printf("The signal type is misal!\n");
			break;

		case 4:
			for (i = 0; i < TimeSample; i++)
			{
				Rtmp = (float)(rand() % 10);
				signalArray[i][j] = (float)( (1.00f * amp / (1.000f / 0.400f)) * sin(w * (0.5f * freq) * Ts * i) +
					(2.00f * amp / (1.000f / 1.000f)) * sin(w * (1.0f * freq) * Ts * i) +
					(3.00f * amp / (1.000f / 0.300f)) * sin(w * (1.5f * freq) * Ts * i) +
					(4.00f * amp / (1.000f / 0.400f)) * sin(w * (2.0f * freq) * Ts * i) +
					(5.00f * amp / (1.000f / 0.300f)) * sin(w * (2.5f * freq) * Ts * i) +
					(6.00f * amp / (1.000f / 0.400f)) * sin(w * (3.0f * freq) * Ts * i) +
					(7.00f * amp / (1.000f / 0.300f)) * sin(w * (3.5f * freq) * Ts * i) +
					(8.00f * amp / (1.000f / 0.300f)) * sin(w * (4.0f * freq) * Ts * i) +
					(10.0f * amp / (1.000f / 0.200f)) * sin(w * (5.0f * freq) * Ts * i) +
					(1.00f * amp / (1.000f / 10.00f)) * sin(w * (5.0f * Rtmp * freq) * Ts * i) );
				if (Rtmp < 1)
				{
					signalArray[i][j] = signalArray[i][j] * 2.0f;
				}
			}
			//x=(0.2+(rand(1)/5))*sin(2*pi*freq*0.5*t)+1*sin(2*pi*freq*t)+(0.3+(randn(1)/5))*sin(2*pi*freq*1.5*t)+(0.25+(randn(1)/5))*sin(2*pi*(2*freq)*t)+(0.25+(randn(1)/5))*sin(2*pi*freq*2.5*t)+(0.25+(randn(1)/5))*sin(2*pi*(3*freq)*t)+(0.3+(randn(1)/5))*sin(2*pi*(4*freq)*t)+(0.2+(randn(1)/5))*sin(2*pi*(5*freq)*t)+(0.2+(randn(1)/6))*sin(2*pi*(6*freq)*t)+(0.2+(randn(1)/5))*sin(2*pi*(7*freq)*t)+(0.2+(randn(1)/5))*sin(2*pi*(8*freq)*t)+(0.2+(randn(1)/5))*sin(2*pi*(9*freq)*t)+(0.2+(randn(1)/6))*sin(2*pi*(10*freq)*t)+(0.2+(randn(1)/6))*sin(2*pi*(11*freq)*t)+(0.2+(randn(1)/6))*sin(2*pi*(12*freq)*t)+(0.2+(randn(1)/7))*sin(2*pi*(13*freq)*t)+(0.2+(randn(1)/7))*sin(2*pi*(14*freq)*t)+(0.2+(randn(1)/7))*sin(2*pi*(15*freq)*t);	
			printf("The signal type is losse!\n");
			break;

		case 5:
			for (i = 0; i < TimeSample; i++)
			{
				Rtmp = (float)(rand() % 10);
				signalArray[i][j] = (float)( (2.00f * amp / (1.000f / 1.000f)) * sin(w * (1.0f * freq) * Ts * i) +
					(4.00f * amp / (1.000f / 0.100f)) * sin(w * (2.0f * freq) * Ts * i) +
					(6.00f * amp / (1.000f / 0.001f)) * sin(w * (3.0f * freq) * Ts * i) +
					(8.00f * amp / (1.000f / 0.001f)) * sin(w * (4.0f * freq) * Ts * i) +
					(1.00f * amp / (1.000f / 10.00f)) * sin(w * (5.0f * Rtmp * freq) * Ts * i) );
				if (Rtmp < 1)
				{
					signalArray[i][j] = signalArray[i][j] * 2.0f;
				}
			}
			//x=1*sin(2*pi*freq*t)+(0.1+(rand(1)/3))*sin(2*pi*(2*freq)*t)+0*sin(2*pi*(3*freq)*t)+(2.5+(randn(1)/7))*sin(2*pi*(3.19*freq)*t)+0*sin(2*pi*(4*freq)*t)+(2+(randn(1)/7))*sin(2*pi*(6.38*freq)*t)+(1.5+(randn(1)/7))*sin(2*pi*(9.57*freq)*t);
			printf("The signal type is bearr!\n");
			break;
		case -1:
			for (i = 0; i < TimeSample; i++)
			{
				signalArray[i][j] = (float)(1.00f  * sin(w * freq * Ts * i));
			}
			//				printf("The signal type is sine wave!\n");
			break;
		default:
			printf("Signal type is error !\n");
			break;
		}
	}
}


// save2DArray
int save2DArray(char filename[128], float** dataArray, int rows, int cols)
{
	char folder_path[80];
	char save_path[128];
	strcpy(folder_path, "D:\\data\\");
	strncat(folder_path, filename, 8);
	struct stat s;

	if (stat(folder_path, &s) != 0)
	{
		printf("the folder %s is not exist!\r\n", folder_path);
		if (_mkdir(folder_path) != 0)
		{
			printf("create folder failure!\r\n");
			return -1;
		}
	}

	int i, j;
	char buffer[40];
	FILE *fp;
	sprintf(save_path, "%s/%s", folder_path, filename);
	fp = fopen(save_path, "w");
	if (fp == NULL)
	{
		printf("Opne file failure!\r\n");
		return -1;
	}

	for (i = 0; i < rows; i++)
	{
		for (j = 0; j < cols; j++)
		{
			sprintf(buffer, "%3.4f", dataArray[i][j]);
			fputs(buffer, fp);
			fputs(",", fp);
		}
		sprintf(buffer, "\n");
		fputs(buffer, fp);
	}
	fclose(fp);
	return 0;
}
/*  
int save2DArray(char filename[128], float** dataArray, int rows, int cols)
{
	int i, j;
	char buffer[40];
	FILE *fp;
	fp = fopen(filename, "w");
	if (fp == NULL)
	{
		printf("Opne file failure!\r\n");
		return -1;
	}

	for (i = 0; i < rows; i++)
	{
		for (j = 0; j < cols; j++)
		{
			sprintf(buffer, "%3.4f", dataArray[i][j]);
			fputs(buffer, fp);
			fputs(",", fp);
		}
		sprintf(buffer, "\n");
		fputs(buffer, fp);
	}
	fclose(fp);
	return 0;
}
*/

// saveArray
int saveArray(char filename[128], float* dataArray, int rows)
{
	char folder_path[80];
	char save_path[128];
	strcpy(folder_path, "D:\\data\\");
	strncat(folder_path, filename, 8);
	struct stat s;

	if (stat(folder_path, &s) != 0)
	{
		printf("the folder %s is not exist!\r\n", folder_path);
		if (_mkdir(folder_path) != 0)
		{
			printf("create folder failure!\r\n");
			return -1;
		}
	}

	int i;
	char buffer[40];
	FILE *fp;
	sprintf(save_path, "%s/%s", folder_path, filename);
	fp = fopen(save_path, "w");
	if (fp == NULL)
	{
		printf("Opne file failure!\r\n");
		return -1;
	}

	for (i = 0; i < rows; i++)
	{
		sprintf(buffer, "%3.4f", dataArray[i]);
		fputs(buffer, fp);
		sprintf(buffer, "\n");
		fputs(buffer, fp);
	}
	fclose(fp);
	return 0;
}
/*
int saveArray(char filename[128], float* dataArray, int rows)
{
	int i;
	char buffer[40];
	FILE *fp;
	fp = fopen(filename, "w");
	if (fp == NULL)
	{
		printf("Opne file failure!\r\n");
		return -1;
	}

	for (i = 0; i < rows; i++)
	{
		sprintf(buffer, "%3.4f", dataArray[i]);
		fputs(buffer, fp);
		sprintf(buffer, "\n");
		fputs(buffer, fp);
	}
	fclose(fp);
	return 0;
}
*/


// FFT_Transform
float** FFT_Transform(float* signalVector, int Fs, int Tr, int freqCn, float **dataArray)
{
	int i;
	float Ts;
	Ts = 1 / (float)Fs;   //Ts = 1/(float)Tr;

	// fftw initialization
	fftwf_complex * out = NULL;
	fftwf_plan my_plan;
	out = (fftwf_complex*)fftwf_malloc(sizeof(fftwf_complex)*Tr);
	my_plan = fftwf_plan_dft_r2c_1d(Tr, signalVector, out, FFTW_ESTIMATE);

	// fftw transform
	fftwf_execute(my_plan);

	// result of spectrum output	
	for (i = 0; i < freqCn; i++)
	{
		dataArray[i][0] = Ts * Fs * i;
		dataArray[i][1] = (float) (2 * sqrt(out[i][0] / Tr * out[i][0] / Tr + out[i][1] / Tr * out[i][1] / Tr));
	}
	fftwf_destroy_plan(my_plan);
	fftwf_free(out);

	return dataArray;
}


// acc2vel
float acc2vel(float freqVal, float accampVal)
{
	float velampVal = 0;
	if (freqVal == 0)
	{
		return 0;
	}
	else
	{
		velampVal = accampVal * 9.8f * 1000 / (2.0f * PI * freqVal);
	}
	return velampVal;
}


// freqExtraction
float** freqExtraction(float* freqVector, float* spectrumVector, float freq1X, int OctaveCn, int vectorInx, float ratioVal, float** dataArray)
{
	int tmpInx = 0, freqCnMin = 0, freqCnMax = 0, freqRng = 3, freqCn = 0, i, j;
	float temp = 0;
	//	float **dataArray = getMatrix(OctaveCn, 2);

	for (i = 0; i < OctaveCn; i++)
	{
		temp = 0;
		tmpInx = 0;
		freqCnMin = (int)((((float)i / 2 + 0.5) * freq1X) * ratioVal - freqRng);
		freqCnMax = (int)((((float)i / 2 + 0.5) * freq1X) * ratioVal + freqRng);
		if (freqCnMin < 0)
		{
			freqCnMin = 0;
		}
		freqCn = freqCnMax - freqCnMin;
		for (j = 0; j < freqCn; j++)
		{
			tmpInx = freqCnMin + j;
			if (tmpInx > vectorInx)
			{
				dataArray[i][0] = 0;
				dataArray[i][1] = 0;
			}
			else
			{
				if (spectrumVector[tmpInx] > temp)
				{
					temp = spectrumVector[tmpInx];
					dataArray[i][0] = freqVector[tmpInx];
					dataArray[i][1] = spectrumVector[tmpInx];
				}
			}
		}
	}
	return dataArray;
}


// timeExtraction
float* timeExtraction(float* sigVector, int N)
{
	int timeCn = 3;
	int i;
	float sum = 0;
	float sigMean = 0;
	float sigMin = 0;
	float sigMax = -1000;
	float *dataVector = getRawColumn(timeCn);
	for (i = 0; i < N; i++)
	{
		if (sigVector[i] < sigMin)
		{
			sigMin = sigVector[i];
		}
		if (sigVector[i] > sigMax)
		{
			sigMax = sigVector[i];
		}
		sum = sum + sigVector[i];
	}
	sigMean = (float)sum / N;
	dataVector[0] = sigMean;
	dataVector[1] = sigMin;
	dataVector[2] = sigMax;
	return dataVector;
}


// vel2acc
float vel2acc(float freqVal, float velampVal)
{
	float accampVal = 0;
	accampVal = velampVal * 2.0f * PI * freqVal / (9.8f * 1000);
	if (freqVal == 0)
	{
		return 0;
	}
	return accampVal;
}


// rmsCal
float rmsCal(float* freqVector, float* specVecotor, float NBF, int freqCn, float freqMin, float freqMax)
{
	int i;
	//float freqMin = 10;	//頻率範圍下限
	//float freqMax = 1000;	//頻率範圍上限
	float OASum = 0;
	float rms = 0;
	for (i = 0; i<freqCn; i++)
	{
		if (freqVector[i] >= freqMin && freqVector[i] <= freqMax)
		{
			OASum = OASum + specVecotor[i] * specVecotor[i];
		}
	}
	rms = (float) (sqrt(OASum) / sqrt(NBF) );
	return rms;
}


// hann window
float* hann_window(float *sigvector, int TimeSample)
{
	int i = 0;
	float hann = 0.0f;
	for (i = 0; i < TimeSample; i++)
	{
		hann = (float) ( 0.5f - 0.5f * cos(2.0f * PI * (float)i / ((float)TimeSample - 1.0f)) );
		sigvector[i] = hann * sigvector[i];
	}
	return sigvector;
}

#ifdef ODK
// get vibration signal
int getVibration(int SampleRate, int TimeSample, int ChCount, float **signalArray, int *mem)
{
	/* 檢查TimeSample 是否超過上限 */
	if (TimeSample > 8000 || (TimeSample % SampleRate) != 0)
	{
		printf("TIMESAMPLE = %d,  SAMPLERATE = %d\n", TimeSample, SampleRate);
		printf("TIMESAMPLE OVER 8000 OR \n");
		printf("   <TimeSample % SampleRate> != 0\n");
		printf("PLC ACQUISITION VIBRATION SIGNAL FAILURE\r\n");
		return -1;
	}

	int start_value = 0, end_value = ChCount;
	int check_index = 0;
	int check_status = 0;

	/* 檢查PLC與ODK連線狀態 */
	if (mem[400] == 0 || mem[400] == 2)
	{
		check_status = 0;
#ifdef ACQUISITION_DEBUG
		printf("PLC CONNECTION SUCCESS!\n");
#endif
	}
	else
	{
		check_status = 1;
		printf("PLC CONNECTION FAILURE!\n");
		return check_status;
	}

	/* set dll memory */
	// 設定取樣時間、取樣次數以及取樣命令
	if (lockMemory() == 1)  //lock successfully
	{
Acquistion_Initial:
		for (int i = start_value; i < end_value; i++)
		{
			mem[i] = (TimeSample / SampleRate) * 1000;
			mem[100 + i] = TimeSample;
			mem[200 + i] = 0;
			mem[300 + i] = 0;
		}
#ifdef ACQUISITION_DEBUG
		printf("PLC INITIAL SUCCESS!\n");
#endif
		Sleep(1000);

		for (int i = start_value; i < end_value; i++)
		{
			if (check_index >= 10)
			{
				check_status = 3;
				printf("PLC INITIAL FAILURE!\n");
				return check_status;
			}
			if (mem[200 + i] == 0 && mem[300 + i] == 0)
			{
				mem[200 + i] = 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d ACQUISTION READY!\n", i);
#endif
			}
			else
			{
				check_index += 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d INITIAL FAILURE!\n", i);
				printf("NO = %2d REDO OF INITIAL!\n", check_index);	
#endif
				Sleep(10000);
				goto Acquistion_Initial;
			}
		}
		Sleep((TimeSample / SampleRate) * 1000 + 2000);

		// 確認取樣完成
		check_index = 0;
		for (int i = start_value; i < end_value; i++)
		{
Acquisition_Check:
			if (check_index >= 10)
			{
				check_status = 4;
				printf("PLC DATA ACQUISTION FAILURE!\n");
				return check_status;
			}
			if (mem[300 + i] != 1)
			{
				check_index += 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d ACQUISTION FAILURE!\n", i);
				printf("NO = %2d REDO OF ACQUISTION!\n", check_index);
#endif
				Sleep(1000);
				goto Acquisition_Check;
			}
			else
			{
				mem[200 + i] = 0;
				mem[300 + i] = 0;
			}
		}
		if (unlockMemory() == 0)  //unlock fail      
		{
			printf("UNLOCK FAILURE!\n");
		}
		else
		{
#ifdef ACQUISITION_DEBUG
			printf("GET DLL DATA SUCCESS!\n");
#endif
		}
	}
	else
	{
		printf("LOCK FAILURE!\n");
	}

	/* get dll memory */
	// 讀取資料
	int initial_value = 10000;
	int length = 10000;
	lockMemory();   //lock/unlock for reading
	for (int i = start_value; i < end_value; i++)
	{
		for (int j = 0; j < TimeSample; j++)
		{
			signalArray[j][i] = (float)(mem[(initial_value + length*(i)) + j] / 2764.8f);
			signalArray[j][i] = signalArray[j][i] * 10.0f;   // 轉換為加速度物理單位(1g = 100mV)
		}
	}
	unlockMemory();
	
	Sleep(500);
	return check_status;
}

// get motor speed
int  getSpeed(float* motorspeed, int *mem)
{
	int start_value = 20, end_value = 24;
	int check_index = 0;
	int check_status = 0;

	/* 檢查PLC與ODK連線狀態 */
	if (mem[400] == 0 || mem[400] == 2)
	{
		check_status = 0;
#ifdef ACQUISITION_DEBUG
		printf("PLC CONNECTION SUCCESS!\n");
#endif
	}
	else
	{
		check_status = 1;
		printf("PLC CONNECTION FAILURE!\n");
		return check_status;
	}

	/* set dll memory */
	// 設定取樣時間、取樣次數以及取樣命令
	if (lockMemory() == 1)  //lock successfully
	{
	Acquistion_Initial:
		for (int i = start_value; i < end_value; i++)
		{
			mem[i] = 1;
			mem[100 + i] = 1;
			mem[200 + i] = 0;
			mem[300 + i] = 0;
		}
#ifdef ACQUISITION_DEBUG
		printf("PLC INITIAL SUCCESS!\n");
#endif
		Sleep(1000);

		for (int i = start_value; i < end_value; i++)
		{
			if (check_index >= 10)
			{
				check_status = 3;
				printf("PLC INITIAL FAILURE!\n");
				return check_status;
			}
			if (mem[200 + i] == 0 && mem[300 + i] == 0)
			{
				mem[200 + i] = 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d ACQUISTION READY!\n", i);
#endif
			}
			else
			{
				check_index += 1;				
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d INITIAL FAILURE!\n", i);
				printf("NO = %2d REDO OF INITIAL!\n", check_index);
#endif
				Sleep(10000);
				goto Acquistion_Initial;
			}
		}
		Sleep(1000);

		// 確認取樣完成
		check_index = 0;
		for (int i = start_value; i < end_value; i++)
		{
Acquisition_Check:
			if (check_index >= 10)
			{
				check_status = 4;
				printf("PLC DATA ACQUISTION FAILURE!\n");
				return check_status;
			}
			if (mem[300 + i] != 1)
			{
				check_index += 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d ACQUISTION FAILURE!\n", i);
				printf("NO = %2d REDO OF ACQUISTION!\n", check_index);
#endif
				Sleep(1000);
				goto Acquisition_Check;
			}
			else
			{
				mem[200 + i] = 0;
				mem[300 + i] = 0;
			}
		}
		if (unlockMemory() == 0)  //unlock fail      
		{
			printf("UNLOCK FAILURE!\n");
		}
		else
		{
#ifdef ACQUISITION_DEBUG
			printf("GET DLL DATA SUCCESS\n");
#endif		
		}
	}
	else
	{
		printf("LOCK FAILURE!\n");
	}

	/* get dll memory */
	// 讀取資料
	int initial_value = 10000;
	int length = 10000;
	
	lockMemory();  //lock/unlock for reading
	for (int i = start_value; i < end_value; i++)
	{
		motorspeed[i - start_value] = (float)(mem[(initial_value + length*(i))]);
		motorspeed[i - start_value] = motorspeed[i - start_value] / 60.0f;   // rpm轉換成Hz (60rpm = 1Hz)
#ifdef ACQUISITION_DEBUG
//		printf("memory address = %d\n", initial_value + length*(i));
//		printf("motorspeed[%d] = %2.5f\n", i - start_value, motorspeed[i - start_value]);
#endif
	}
	unlockMemory();
	
	Sleep(500);
	return check_status;
}

// get temperature
int getTemperature(float* motortemperature, int *mem)
{
	int start_value = 12, end_value = 16;
	int check_index = 0;
	int check_status = 0;

	/* 檢查PLC與ODK連線狀態 */
	if (mem[400] == 0 || mem[400] == 2)
	{
		check_status = 0;
#ifdef ACQUISITION_DEBUG
		printf("PLC CONNECTION SUCCESS!\n");
#endif
	}
	else
	{
		check_status = 1;
		printf("PLC CONNECTION FAILURE!\n");
		return check_status;
	}

	/* set dll memory */
	// 設定取樣時間、取樣次數以及取樣命令
	if (lockMemory() == 1)  //lock successfully
	{
	Acquistion_Initial:
		for (int i = start_value; i < end_value; i++)
		{
			mem[i] = 1;
			mem[100 + i] = 1;
			mem[200 + i] = 0;
			mem[300 + i] = 0;
		}
#ifdef ACQUISITION_DEBUG
		printf("PLC INITIAL SUCCESS!\n");
#endif
		Sleep(1000);

		for (int i = start_value; i < end_value; i++)
		{
			if (check_index >= 10)
			{
				check_status = 3;
				printf("PLC INITIAL FAILURE!\n");
				return check_status;
			}
			if (mem[200 + i] == 0 && mem[300 + i] == 0)
			{
				mem[200 + i] = 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d ACQUISTION READY!\n", i);
#endif
			}
			else
			{				
				check_index += 1;				
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d INITIAL FAILURE!\n", i);
				printf("NO = %2d REDO OF INITIAL!\n", check_index);
#endif
				Sleep(10000);
				goto Acquistion_Initial;
			}
		}
		Sleep(1000);

		// 確認取樣完成
		check_index = 0;	
		for (int i = start_value; i < end_value; i++)
		{
Acquisition_Check:
			if (check_index >= 10)
			{
				check_status = 4;
				printf("PLC DATA ACQUISTION FAILURE!\n");
				return check_status;
			}
			if (mem[300 + i] != 1)
			{
				check_index += 1;
#ifdef ACQUISITION_DEBUG
				printf("CH = %2d ACQUISTION FAILURE!\n", i);
				printf("NO = %2d REDO OF ACQUISTION!\n", check_index);
#endif
				Sleep(1000);
				goto Acquisition_Check;
			}
			else
			{
				mem[200 + i] = 0;
				mem[300 + i] = 0;
			}
		}
		if (unlockMemory() == 0)  //unlock fail      
		{
			printf("UNLOCK FAILURE!\n");
		}
		else
		{
#ifdef ACQUISITION_DEBUG
			printf("GET DLL DATA SUCCESS!\n");
#endif
		}
	}
	else
	{
		printf("LOCK FAILURE!\n");
	//}

	/* get dll memory */
	// 讀取資料
	int initial_value = 10000;
	int length = 10000;
	
		lockMemory();  //lock/unlock for reading
	for (int i = start_value; i < end_value; i++)
	{
		motortemperature[i - start_value] = (float)(mem[(initial_value + length*(i))] / 2764.8f);
		motortemperature[i - start_value] = motortemperature[i - start_value] * 100.0f - 2.0f;   // 轉換成溫度物理單位(1度 = 10mV)
#ifdef ACQUISITION_DEBUG
//		printf("memory address = %d\n", initial_value + length*(i));
//		printf("motortemperature[%d] = %2.5f\n", i - start_value, motortemperature[i - start_value]);
#endif
	}
	unlockMemory();
	
	Sleep(500);
	return check_status;
}

#else  /* for simulation */
// get motor speed demo
float *getSpeed_demo(int MotorCn, float speed)
{
	float *speedvector = getRawColumn(MotorCn);
	for (int i = 0; i < MotorCn; i++)
		speedvector[i] = speed;

	return speedvector;
}

// get temperature demo
float *getTemperature_demo(int tempCn, float tempval)
{
	float *tempvector = getRawColumn(tempCn);
	for (int i = 0; i < tempCn; i++)
		tempvector[i] = tempval + rand() % 10;

	return tempvector;
}

#endif

// get IO
float *getIO(int tempCn)
{
	uint16_t *tab_reg;
	modbus_t *ctx;
	int i;
	int rc;
	float *IOsignal = getRawColumn(tempCn);

	/* create a modbus object and set modbus mater mode */
#ifndef RTU
	ctx = modbus_new_tcp("127.0.0.1", 502);
#else
	ctx = modbus_new_rtu("COM1", 9600, 'N', 8, 1);
#endif

	/* set slave device's address which we will access */
	modbus_set_slave(ctx, 1);

	if (modbus_connect(ctx) == -1) {
		fprintf(stderr, "Connection failed: %s\n",
			modbus_strerror(errno));
		modbus_free(ctx);
		return IOsignal;
	}

	/* Allocate and initialize the memory to store the registers */
	tab_reg = (uint16_t *)malloc(MAX_READ_REGISTERS * sizeof(uint16_t));
	memset(tab_reg, 0, MAX_READ_REGISTERS * sizeof(uint16_t));

	fprintf(stdout, "======= Read Registers =======\n");

	/* ADAM - 4109+                                                         */
	/* ADDR 4X   Channel     Item             Attribute     Memo   */
	/*	40001         0         Current Value        R
	40002         1         Current Value        R
	40003         2         Current Value        R
	40004         3         Current Value        R
	40005         4         Current Value        R
	40006         5         Current Value        R
	40007         6         Current Value        R
	40008         7         Current Value        R                       */

	/* modbus_read_registers(modbus_t *ctx, int addr, int nb, uint16_t *dest) */
	/* ctx : modbus object pointer                                                           */
	/* addr : start address to read                                                           */
	/* nb : how many registers to read                                                     */
	/* dest : buffer for receiving  the registers from slave                             */
	/* 40001~4008  --> registers 0~7, start from 0, count 8                        */
	rc = modbus_read_registers(ctx, 0, MAX_READ_REGISTERS, tab_reg);
	if (rc == -1) {
		fprintf(stderr, "%s\n", modbus_strerror(errno));
		return IOsignal;
	}

	IOsignal[0] = (float)(tab_reg[0] / 65535.0 * 5.0 - 2.5);
	IOsignal[1] = (float)(tab_reg[1] / 65535.0 * 5.0 - 2.5);
	IOsignal[2] = (float)(tab_reg[2] / 65535.0 * 5.0 - 2.5);
	IOsignal[3] = (float)(tab_reg[3] / 65535.0 * 5.0 - 2.5);
	IOsignal[4] = (float)(tab_reg[4] / 65535.0 * 16.0 + 4.0);
	IOsignal[5] = (float)(tab_reg[5] / 65535.0 * 16.0 + 4.0);
	IOsignal[6] = (float)(tab_reg[6] / 65535.0 * 16.0 + 4.0);
	IOsignal[7] = (float)(tab_reg[7] / 65535.0 * 16.0 + 4.0);

	/* dump buffer */
	for (i = 0; i < MAX_READ_REGISTERS; ++i)
	{
		fprintf(stdout, "\tCH%2d : \t%2.3f\n", i, IOsignal[i]);
	}

	/* Free the memory */
	free(tab_reg);

	/* Close the connection */
	modbus_close(ctx);
	modbus_free(ctx);

	fprintf(stdout, "==== Read Registers Finish ====\n\n");

	return IOsignal;
}

// signal high-pass filter
void filterfun(float **signalArray_org, int Fs, int Fc, int rows, int cols)
{
	int i;
	int j;
	float dt;
	float RC;
	float alpha;
	float *signalTmp;
	//float **signalArray_Filter;

	dt = 1 / (float)Fs;
	RC = 1 / (2 * PI*Fc);
	alpha = RC / (RC + dt);

	for (i = 0; i < cols; i++)
	{
		signalTmp = getColumn(signalArray_org, rows, i);
		signalArray_org[0][i] = signalTmp[0];
		for (j = 1; j < rows; j++)
		{
			signalArray_org[j][i] = alpha * signalArray_org[j - 1][i]
				+ alpha * (signalTmp[j] - signalTmp[j - 1]);
		}
		free(signalTmp);
	}
}