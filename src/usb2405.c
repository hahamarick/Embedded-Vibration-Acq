// usb2405.cpp : 定義主控台應用程式的進入點。
//
#include "usb2405.h"

#define MAX_CHAN_2405 4

int usb2405(int nCardID, U32 AI_SAMPLE_COUNT, float m_fSampleRate, float** signalArray)
{
	//	int nCardID = 0;	
	//	U32 AI_SAMPLE_COUNT = 8192;

	int m_wSelectedChans = MAX_CHAN_2405;
	I16 hCard = -1;
	I16 err = -1;
	U16 m_wChan[MAX_CHAN_2405];
	U16 m_wGain[MAX_CHAN_2405];
	//double m_fSampleRate;
	U32 count;
	U32 i;
	BOOLEAN bStopped;
	ULONG dwAccessCnt;
	U16 inType = 0;
	I32 inCount = 0;

	DWORD mem_size;
	HANDLE m_hMem;
	U32 *m_pAIBuf;
	F64 *m_dAIBuf;

	// U32 access memory
	mem_size = AI_SAMPLE_COUNT * sizeof(I32) * m_wSelectedChans;  // 4 channels
	m_hMem = GlobalAlloc(GMEM_ZEROINIT, mem_size);
	m_pAIBuf = (U32*)GlobalLock(m_hMem);
	// double access memory
	mem_size = AI_SAMPLE_COUNT * sizeof(F64) * m_wSelectedChans;  // 4 channels, dataype double 
	m_dAIBuf = (F64*)malloc(mem_size);


	// check initial
	if (AI_SAMPLE_COUNT % 128 != 0)
	{
		printf("AI_SAMPLE_COUNT ERROR!\r\n");
		// free memory
		GlobalUnlock(m_hMem);
		GlobalFree(m_hMem);
		free(m_dAIBuf);
		return -1;
	}

	// UD_Register_Cardf
	hCard = UD_Register_Card(USB_2405, nCardID);
	if (hCard < 0)
	{
		printf("UD_Register_Card Error = %d\r\n", hCard);
		// free memory
		GlobalUnlock(m_hMem);
		GlobalFree(m_hMem);
		free(m_dAIBuf);
		return -1;
	}

	// UD_AI_2405_Chan_Config
	err = UD_AI_2405_Chan_Config(hCard, \
		(P2405_AI_Differential | P2405_AI_Coupling_AC | P2405_AI_EnableIEPE), \
		(P2405_AI_Differential | P2405_AI_Coupling_AC | P2405_AI_EnableIEPE), \
		(P2405_AI_Differential | P2405_AI_Coupling_AC | P2405_AI_EnableIEPE), \
		(P2405_AI_Differential | P2405_AI_Coupling_AC | P2405_AI_EnableIEPE));
	if (err != NoError)
	{
		printf("UD_AI_2405_Chan_Config error = %d\r\n", err);
		goto REALSE;
	}

	// UD_AI_2405_Trig_Config
	err = UD_AI_2405_Trig_Config(hCard, P2405_AI_CONVSRC_INT, P2405_AI_TRGMOD_POST, P2405_AI_TRGSRC_SOFT, 0, 0, 0, 0);
	if (err != NoError)
	{
		printf("UD_AIO_2405_TrgSource_Config error = %d\r\n", err);
		goto REALSE;
	}

	// UD_AI_AsyncDblBufferMode
	err = UD_AI_AsyncDblBufferMode(hCard, FALSE); // single-buffer mode
	if (err != NoError)
	{
		printf("UD_AI_AsyncDblBufferMode error = %d\r\n", err);
		goto REALSE;
	}

	// UD_AI_ContReadMultiChannels
	for (i = 0; i < MAX_CHAN_2405; i++)
	{
		m_wChan[i] = (U16)i;
		m_wGain[i] = AD_B_10_V;
	}
	err = UD_AI_ContReadMultiChannels(hCard, m_wSelectedChans, m_wChan, m_wGain, (U16*)m_pAIBuf, (AI_SAMPLE_COUNT * m_wSelectedChans), (F64)m_fSampleRate, ASYNCH_OP);
	if (err != NoError)
	{
		printf("UD_AI_ContReadMultiChannels error = %d\r\n", err);
		goto REALSE;
	}


	// UD_AI_AsyncCheck
	while (1)
	{
		err = UD_AI_AsyncCheck(hCard, &bStopped, &dwAccessCnt);
		//if (err != NoError)
		//{
		//	printf("UD_AI_AsyncCheck error = %d\r\n", err);
		//}
		if ((err == NoError) && (bStopped == 0x01))
		{
			err = UD_AI_AsyncClear(hCard, &dwAccessCnt);
			//if (err != NoError)
			//{
			//	printf("UD_AI_AsyncClear error = %d\r\n", err);
			//}
			err = UD_AI_ContVScale32(hCard, AD_B_10_V, inType, m_pAIBuf, m_dAIBuf, AI_SAMPLE_COUNT * m_wSelectedChans);
			if (err != NoError)
			{
				printf("UD_AI_AsyncClear error = %d\r\n", err);
			}
			break;
		}
		else if ((err == ErrorAdFifoFull))
		{
			err = UD_AI_AsyncClear(hCard, &dwAccessCnt);
			printf("AI FIFO Full, the acquisition data will be interrupted!\r\n");
			goto REALSE;
		}
		else
		{
#ifdef ACQUISITION_DEBUG
			printf("running! bStopped = %d, dwAccessCnt = %u\r\n", bStopped, dwAccessCnt);
#endif
			Sleep(100);
		}
	}

#ifdef ACQUISITION_DEBUG
	for (i = 0; i < AI_SAMPLE_COUNT; i++)
	{
//		printf("[%d] = %f\r\n", i, m_dAIBuf[i]);
	}
#endif
	for (i = 0; i < AI_SAMPLE_COUNT * (U32)m_wSelectedChans; i++)
	{
		//printf("i = %d, j = %d\n", i / m_wSelectedChans, i % m_wSelectedChans);		
		//printf("value = %2.2f\n", m_dAIBuf[i]);
		signalArray[i / m_wSelectedChans][i % m_wSelectedChans] = (float)m_dAIBuf[i];
	}

	// UD_AI_AsyncClear
	err = UD_AI_AsyncClear(hCard, &count);
	if (err != NoError)
	{
		printf("UD_AI_AsyncClear error = %d\r\n", err);
		goto REALSE;
	}

REALSE:
	// UD_Release_Card
	UD_Release_Card(hCard);

	// free memory
	GlobalUnlock(m_hMem);
	GlobalFree(m_hMem);
	free(m_dAIBuf);

	return err;
}