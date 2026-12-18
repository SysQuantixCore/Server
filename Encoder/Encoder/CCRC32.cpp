#include "stdafx.h"
#include "CCRC32.h"

CCRC32::CCRC32(void)
{
	this->Initialize();
}

CCRC32::~CCRC32(void)
{
}

void CCRC32::Initialize(void)
{
	// 0x04C11DB7 is the official polynomial used by PKZip, WinZip and Ethernet.
	unsigned long ulPolynomial = 0x04C11DB7;

	for (int iCodes = 0; iCodes <= 0xFF; iCodes++)
	{
		this->ulTable[iCodes] = this->Reflect(iCodes, 8) << 24;

		for (int iPos = 0; iPos < 8; iPos++)
		{
			this->ulTable[iCodes] = (this->ulTable[iCodes] << 1)
				^ ((this->ulTable[iCodes] & (1 << 31)) ? ulPolynomial : 0);
		}

		this->ulTable[iCodes] = this->Reflect(this->ulTable[iCodes], 32);
	}
}

/*
	Reflection is a requirement for the official CRC-32 standard.
	You can create CRCs without it, but they won't conform to the standard.
*/
unsigned long CCRC32::Reflect(unsigned long ulReflect, const char cChar)
{
	unsigned long ulValue = 0;

	for (int iPos = 1; iPos < (cChar + 1); iPos++)
	{
		if (ulReflect & 1)
		{
			ulValue |= (1 << (cChar - iPos));
		}
		ulReflect >>= 1;
	}

	return ulValue;
}

void CCRC32::PartialCRC(unsigned long* ulCRC, const unsigned char* sData, unsigned long ulDataLength)
{
	while (ulDataLength--)
	{
		*(unsigned long*)ulCRC =
			((*(unsigned long*)ulCRC) >> 8) ^ this->ulTable[((*(unsigned long*)ulCRC) & 0xFF) ^ *sData++];
	}
}

void CCRC32::FullCRC(const unsigned char* sData, unsigned long ulDataLength, unsigned long* ulOutCRC)
{
	*(unsigned long*)ulOutCRC = 0xffffffff;
	this->PartialCRC(ulOutCRC, sData, ulDataLength);
	*(unsigned long*)ulOutCRC ^= 0xffffffff;
}

unsigned long CCRC32::FullCRC(const unsigned char* sData, unsigned long ulDataLength)
{
	unsigned long ulCRC = 0xffffffff;
	this->PartialCRC(&ulCRC, sData, ulDataLength);
	return(ulCRC ^ 0xffffffff);
}

/*
	Note: The buffer size DOES NOT affect the resulting CRC,
	it has been provided for performance purposes only.
*/
bool CCRC32::FileCRC(const char* sFileName, unsigned long* ulOutCRC, unsigned long ulBufferSize)
{
	*(unsigned long*)ulOutCRC = 0xffffffff;

	FILE* fSource = NULL;
	unsigned char* sBuf = NULL;
	int iBytesRead = 0;

	if (fopen_s(&fSource, sFileName, "rb") != NULL)
	{
		return false;
	}

	if (!(sBuf = (unsigned char*)malloc(ulBufferSize)))
	{
		fclose(fSource);
		return false;
	}

	while ((iBytesRead = fread(sBuf, sizeof(char), ulBufferSize, fSource)))
	{
		this->PartialCRC(ulOutCRC, sBuf, iBytesRead);
	}

	free(sBuf);
	fclose(fSource);

	*(unsigned long*)ulOutCRC ^= 0xffffffff;

	return true;
}

bool CCRC32::FileCRC(const char* sFileName, unsigned long* ulOutCRC)
{
	return this->FileCRC(sFileName, ulOutCRC, 1048576); // Default buffer size: 1MB
}
