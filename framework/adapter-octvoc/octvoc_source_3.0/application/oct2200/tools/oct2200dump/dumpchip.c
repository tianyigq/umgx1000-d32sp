/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: DUMPCHIP.c

Copyright (c) 2011 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: OCT2200-KERNEL-01.02.07-B2-BETA (2014/07/29)

Revision: 19500 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


/*****************************  INCLUDE FILES  *******************************/

#include <stddef.h>
#include "oct2200dump.h"
#include "../common/external_include/dumpcore.h"
#include <octosal.h>

int StopCores( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex );
void DisplayCoreState( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex );

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

	Function: DumpChip

	Note: Content of file f_szFileName must be written in Little Endian
          format.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int Oct2200DumpChip( char * f_szFileName, tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex )
{
	int						iRc;
	unsigned				ulAddress;
	unsigned				ulDataCurOffset;
	unsigned				ulNumPHdr;
	FILE *					hDump;

	/* Open the dump output file */

	hDump = fopen( f_szFileName, "wb+" );
	if ( hDump == (void *)0 )
	{
		printf( "ERROR: cannot open %s for writing.\n", f_szFileName );
		return -1;
	}

	/*
		DUMP FILE FORMAT (ELF-like):
			
			struct elf32_hdr	Hdr;
			struct elf32_phdr	aProgramHeaders[]; //[Hdr.e_phnum]

			struct
			{
				tCOREFILESTREAM		FileStreamHdr;	// common header for data
				unsigned			aulData[];		// [FileStreamHdr.ulLenDword]

			} aData[Hdr.e_phnum];
			
	*/

	/* Write ELF header */
	{
		struct elf32_hdr Hdr = {{0}};

		ulNumPHdr = cOCT2224_NUM_CORES *2; // one per core for intmem, one for core for IO regs.

		memcpy(Hdr.e_ident, ELFMAG, SELFMAG);
		Hdr.e_ident[EI_CLASS] = ELF_CLASS;
		Hdr.e_ident[EI_DATA] = ELF_DATA;
		Hdr.e_ident[EI_VERSION] = EV_CURRENT;
		Hdr.e_ident[EI_OSABI] = ELF_OSABI;

		Hdr.e_type = ET_CORE;
		Hdr.e_machine = EM_OCTASIC_OCT2224;
		Hdr.e_version = EV_CURRENT;
		Hdr.e_phoff = sizeof(struct elfhdr);
		Hdr.e_flags = ELF_CORE_EFLAGS;
		Hdr.e_ehsize = sizeof(struct elfhdr);
		Hdr.e_phentsize = sizeof(struct elf_phdr);
		Hdr.e_phnum = ulNumPHdr;
		
		if ( fwrite(&Hdr, 1, sizeof(Hdr), hDump) != sizeof(Hdr) )
		{
			goto _write_error;
		}
	}

	/* Write Program headers */
	{
		struct elf_phdr phdr;
		int				i;
		unsigned		ulCurrentOffset = sizeof(struct elf32_hdr)+ulNumPHdr*sizeof(struct elf_phdr);

		ulDataCurOffset= ulCurrentOffset; /* remember the start offset of the data for later */

		memset( &phdr, 0, sizeof(phdr) );

		// Write the IO REGS headers
		for ( i=0; i<cOCT2224_NUM_CORES; i++ )
		{
			phdr.p_version	= 0x0001beef;		// version 1.0
			phdr.p_type		= PT_LOAD;
			phdr.p_offset	= ulCurrentOffset;
			phdr.p_filesz	= sizeof(unsigned);	// filesize (byte)
			phdr.p_memsz	= sizeof(unsigned);
			phdr.p_align	= 4;
			phdr.p_coreIndex = i;

			if ( fwrite(&phdr, 1, sizeof(phdr), hDump) != sizeof(phdr) )
			{
				goto _write_error;
			}
			ulCurrentOffset += ( sizeof(tCOREFILESTREAM) + (sizeof(unsigned) * cDUMPCHIP_NUM_CORE_REGS));
		}

		// Write the Core internal memory headers
		for ( i=0; i<cOCT2224_NUM_CORES; i++ )
		{
			phdr.p_version	= 0x0002beef;		// version 2.0
			phdr.p_type		= PT_LOAD;
			phdr.p_offset	= ulCurrentOffset;
			phdr.p_paddr	= 0x40000;			// useful physical address start of intram
			phdr.p_filesz	= cOCT2224_CORE_MEM_SIZE_BYTE;	// filesize (byte)
			phdr.p_memsz	= cOCT2224_CORE_MEM_SIZE_BYTE;
			phdr.p_align	= 4;
			phdr.p_coreIndex = i;

			if ( fwrite(&phdr, 1, sizeof(phdr), hDump) != sizeof(phdr) )
			{
				goto _write_error;
			}

			ulCurrentOffset += (sizeof(tCOREFILESTREAM) + cOCT2224_CORE_MEM_SIZE_BYTE);
		}
	}

	/* Show core states prior to stopping cores. */
	DisplayCoreState( f_pPodSession, f_ulDeviceIndex );

	/* Stop all cores */
	iRc = StopCores( f_pPodSession, f_ulDeviceIndex );
	if( iRc != 0 )
	{
		printf( "ERROR: Unable to stop core successfully, code 0x%x.\n", iRc );
		goto _stop_error;
	}

	/* Read ICE registers and dump them to file. */
	{
		int				i;
		tCOREFILESTREAM	Fs={0};

		printf("Saving registers");
		for (i=0, ulAddress = 0x90000000; i<cOCT2224_NUM_CORES; i++, ulAddress += 0x200 )
		{
			/* read cDUMPCHIP_NUM_CORE_REGS consecutive I/O registers. */
			int			j;
			unsigned	aulData[cDUMPCHIP_NUM_CORE_REGS];

			printf(".");

			for (j=0; j<cDUMPCHIP_NUM_CORE_REGS; j++ )
			{
				if ( j%10 == 0) printf(".");
				/* Assumes values in aulData[] will be encoded in Little Endian format. */
				Oct2200IoRead( f_pPodSession, f_ulDeviceIndex, ulAddress+(j*4), &aulData[j] );
			}

			/* Write stream header */
			Fs.ulBaseAddress	= 0;
			Fs.ulCoreIndex		= i + 1;
			Fs.ulLenDword		= cDUMPCHIP_NUM_CORE_REGS;
			Fs.ulType			= CORE_FILE_STREAM_TYPE_COREIOREGS;
			if ( fwrite(&Fs, 1, sizeof(Fs), hDump) != sizeof(Fs) )
			{
				goto _write_error;
			}
			/* now write data */
			if ( fwrite(aulData, 1, sizeof(aulData), hDump) != sizeof(aulData) )
			{
				goto _write_error;
			}
			
			ulDataCurOffset += (sizeof(Fs)+sizeof(aulData));
		}
	}

	printf("done.\n");

	/* Dump Core memory */
	{
		int				i;
		tCOREFILESTREAM	Fs={0};

		printf( "Saving internal memory" );
		for (i=0, ulAddress = 0x80000000; i<cOCT2224_NUM_CORES; i++, ulAddress += 0x80000 )
		{
			printf(".");

			/* Write stream header */
			Fs.ulBaseAddress	= 0x40000;
			Fs.ulCoreIndex		= i + 1;
			Fs.ulLenDword		= cOCT2224_CORE_MEM_SIZE_BYTE/sizeof(unsigned);
			Fs.ulType			= CORE_FILE_STREAM_TYPE_INTMEM;
			if ( fwrite(&Fs, 1, sizeof(Fs), hDump) != sizeof(Fs) )
			{
				goto _write_error;
			}

			{
				unsigned char auchData[cOCT2224_CORE_MEM_SIZE_BYTE];

				/* Assumes dword values in auchData[] will be encoded in Little Endian format. */
				iRc = Oct2200MemRead( f_pPodSession, f_ulDeviceIndex, ulAddress, sizeof(auchData)/sizeof(unsigned), (unsigned *)&auchData[0] );
				if ( iRc != 0 )
				{
					goto _pod_error;
				}
				if ( fwrite(auchData, 1, sizeof(auchData), hDump) != sizeof(auchData) )
				{
					goto _write_error;
				}
				ulDataCurOffset += (sizeof(Fs)+cOCT2224_CORE_MEM_SIZE_BYTE);
			}
		}
	}

	printf("done.\n");
	
	/* Normal return */
	printf( "Success.\n" );
	fclose( hDump );
    return iRc;

_write_error:
	printf( "ERROR: write to dump file failed.\n" );
	fclose( hDump );
	return -1;

_pod_error:
	printf( "ERROR: POD request failed.\n" );
	fclose( hDump );
	return -1;

_stop_error:
	printf( "ERROR: Failed while stopping cores.\n" );
	fclose( hDump );
	return -1;

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: ReadIceRegister
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int ReadIceRegister(	tPOCTPODAPI_SESS f_pPodSession, 
						unsigned f_ulDeviceIndex, 
						unsigned f_ulCoreIoBaseAddrByte, 
						tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG *f_pIceRegisterValue )
{
	return Oct2200IoRead(	f_pPodSession, 
							f_ulDeviceIndex, 
							f_ulCoreIoBaseAddrByte + cOCT2200_DUMP_OPUS2_ICE_REG_ADDR_OFFSET, 
							(unsigned *)f_pIceRegisterValue );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: WriteIceRegister
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

int WriteIceRegister(	tPOCTPODAPI_SESS f_pPodSession, 
						unsigned f_ulDeviceIndex, 
						unsigned f_ulCoreIoBaseAddrByte, 
						tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG f_IceRegisterValue )
{
	return Oct2200IoWrite(	f_pPodSession, 
							f_ulDeviceIndex, 
							f_ulCoreIoBaseAddrByte + cOCT2200_DUMP_OPUS2_ICE_REG_ADDR_OFFSET, 
							*(unsigned *)&f_IceRegisterValue );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: WriteStepRegister
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int WriteStepRegister(	tPOCTPODAPI_SESS f_pPodSession, 
						unsigned f_ulDeviceIndex, 
						unsigned f_ulCoreIoBaseAddrByte, 
						tOCT2200_DUMP_OPUS2_REGMAP_STEP_REG f_StepRegisterValue )
{
	return Oct2200IoWrite(	f_pPodSession, 
							f_ulDeviceIndex, 
							f_ulCoreIoBaseAddrByte + cOCT2200_DUMP_OPUS2_STEP_REG_ADDR_OFFSET, 
							*(unsigned *)&f_StepRegisterValue );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: WriteBootPcRegister
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int WriteBootPcRegister(	tPOCTPODAPI_SESS f_pPodSession, 
							unsigned f_ulDeviceIndex, 
							unsigned f_ulCoreIoBaseAddrByte, 
							tOCT2200_DUMP_OPUS2_REGMAP_BOOT_PC_REG f_BootPcRegisterValue )
{
	return Oct2200IoWrite(	f_pPodSession, 
							f_ulDeviceIndex, 
							f_ulCoreIoBaseAddrByte + cOCT2200_DUMP_OPUS2_BOOT_PC_REG_ADDR_OFFSET, 
							*(unsigned *)&f_BootPcRegisterValue );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: IsCoreRunning
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int IsCoreRunning(	tPOCTPODAPI_SESS f_pPodSession, 
					unsigned f_ulDeviceIndex, 
					unsigned f_ulCoreIoBaseAddrByte )
{
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG IceRegister = {0};
	unsigned ulEr;
	unsigned ulTrapBit;
	unsigned ulIceNHrstBit;
	unsigned ulIceNSrstBit;

	ReadIceRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoBaseAddrByte, &IceRegister );

	ulEr = IceRegister.u2IceEr;
	ulTrapBit = IceRegister.u1IceTrap;
	ulIceNHrstBit = IceRegister.u1IceNHrst;
	ulIceNSrstBit = IceRegister.u1IceNSrst;

	return ( (ulEr == 0) && (ulTrapBit == 0) && (ulIceNHrstBit != 0) && (ulIceNSrstBit != 0) );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: IsCoreHalt
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int IsCoreHalt( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex, unsigned f_ulCoreIoSpaceBaseAddressByte )
{
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG IceRegister = {0};
	unsigned ulEr;
	unsigned ulTrapBit;
	unsigned ulIceNHrstBit;
	unsigned ulIceNSrstBit;

	ReadIceRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, &IceRegister );

	ulEr = IceRegister.u2IceEr;
	ulTrapBit = IceRegister.u1IceTrap;
	ulIceNHrstBit = IceRegister.u1IceNHrst;
	ulIceNSrstBit = IceRegister.u1IceNSrst;

	return ( (ulEr != 0) && (ulTrapBit == 0) && (ulIceNHrstBit != 0) && (ulIceNSrstBit != 0) );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: CoreSetSoftReset
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int CoreSetSoftReset( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex, unsigned f_ulCoreIoSpaceBaseAddressByte, unsigned f_ulStepCmd )
{
	int iRc;
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG IceRegister = {0};
	tOCT2200_DUMP_OPUS2_REGMAP_STEP_REG StepRegister = {0};

	/* Put core in soft reset (i.e. u1IceNHrst = 1 && u1IceNSrst = 0).
	 */
	IceRegister.u1IceNHrst = 1;
	IceRegister.u1IceNSrst = 0;
	iRc = WriteIceRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, IceRegister );

	if ( iRc != cOCTPODAPI_RC_OK )
	{
		return iRc;
	}

	/* Set step command.
	 */
	StepRegister.u2StepCmd = (f_ulStepCmd & 0x3);
	return WriteStepRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, StepRegister );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: CoreReleaseSoftReset
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int CoreReleaseSoftReset( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex, unsigned f_ulCoreIoSpaceBaseAddressByte )
{
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG IceRegister = {0};

	/* Remove core from soft reset (i.e. u1IceNHrst = 1 && u1IceNSrst = 1).
	 */
	IceRegister.u1IceNHrst = 1;
	IceRegister.u1IceNSrst = 1;
	return WriteIceRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, IceRegister );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: CoreSetBootPc
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int CoreSetBootPc( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex, unsigned f_ulCoreIoSpaceBaseAddressByte, unsigned f_ulPhysicalPcAddr )
{
	int iRc;
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG IceRegister = {0};
	tOCT2200_DUMP_OPUS2_REGMAP_BOOT_PC_REG BootPcRegister = {0};

	BootPcRegister.u16BootPc = f_ulPhysicalPcAddr & 0xffff;
	BootPcRegister.u3MemRclkDsel = 4;

	iRc = WriteBootPcRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, BootPcRegister );

	if ( iRc != cOCTPODAPI_RC_OK )
	{
		return iRc;
	}

	/* Tick boot clock to 1 (i.e. u1IceNHrst = 1 && u1IceBootClk = 1).*/
	IceRegister.u1IceNHrst = 1;
	IceRegister.u1IceBootClk = 1;

	iRc = WriteIceRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, IceRegister );

	if ( iRc != cOCTPODAPI_RC_OK )
	{
		return iRc;
	}

	/* Tick boot clock to 0 (i.e. u1IceNHrst = 1 && u1IceBootClk = 0).*/
	memset(&IceRegister, 0, sizeof(IceRegister));
	IceRegister.u1IceNHrst = 1;
	IceRegister.u1IceBootClk = 0;

	return WriteIceRegister( f_pPodSession, f_ulDeviceIndex, f_ulCoreIoSpaceBaseAddressByte, IceRegister );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: StopCores
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
int StopCores( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex )
{
	int iRc;
	unsigned ulCoreIoBaseAddress;
	unsigned ulCoreMemBaseAddress;
	unsigned fCoreRunning;
	unsigned ulCore;
	unsigned ulHaltInstruction = cOPUS2_INST_HALT;
	unsigned ulHardDebugPushRegPc;
	unsigned ulHaltPhysicalPcDword;
	unsigned ulHaltedInstruction;
	int	iTimer;
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG IceRegister = {0};
	tOCT2200_DUMP_OPUS2_REGMAP_STEP_REG StepRegister = {0};

	printf("Breaking all cores...");

	/* Try'n stop all cores using ICE_SC_ICE_INTERRUPT, which tries its best
	 * to stop the core, saving the registers in the process.
	 *
	 * Note that the core needs to be verified afterwards to ensure
	 * that the core has really stopped.  If it hasn't, then the core
	 * needs to be stopped using a harder method.
	 */
	StepRegister.u2StepCmd = 1; //ICE_SC_ICE_INTERRUPT;
	iRc = WriteStepRegister( f_pPodSession, f_ulDeviceIndex, 0x9000fe00 /* Broadcast address */, StepRegister );

	if ( iRc )
	{
		return iRc;
	}

	/* Give the core some time to stop.
	 */
	OctOsalSleepMs( 500 );
	printf( "done.\n" );

	/* Loop through all cores and validate their state.
	 */
	printf( "Checking core status.\n" );
	for ( ulCore = 0; ulCore < cOCT2224_NUM_CORES; ulCore++ )
	{

		ulCoreIoBaseAddress = cOCT2224_FORTEMAP_BASE_ADDR_IO + (ulCore * cOCT2200_DUMP_OPUS2_CORE_ADDR_OFFSET_IO);
		ulCoreMemBaseAddress = cOCT2224_FORTEMAP_BASE_ADDR + (ulCore * cOCT2200_DUMP_OPUS2_CORE_ADDR_OFFSET_MEM);

		printf( "Core % 2d: ", ulCore );
		/* Read core status.
		 */
		fCoreRunning = IsCoreRunning( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress );

		/* If core is still runnig, stop it the hard way ICE_SC_ASYNC_ICE_STOP.
		 */
		if ( fCoreRunning )
		{
			printf( "halt core; " );
			memset( &StepRegister, 0, sizeof(StepRegister) );
			StepRegister.u2StepCmd = 2; //ICE_SC_HALT_ON_JUMP_TAKEN
			iRc = WriteStepRegister( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, StepRegister );

			if ( iRc )
			{
				return iRc;
			}

			/* Give the core some time to stop.
			 */
			OctOsalSleepMs( 100 );

			/* Read core status.
			 */
			fCoreRunning = IsCoreRunning( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress );

			if ( fCoreRunning )
			{
				printf( "async-stop; " );

				memset( &StepRegister, 0, sizeof(StepRegister) );
				StepRegister.u2StepCmd = 3; //ICE_SC_ASYNC_ICE_STOP
				iRc = WriteStepRegister( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, StepRegister );

				if ( iRc )
				{
					return iRc;
				}

				/* Give the core some time to stop.
				 */
				OctOsalSleepMs( 100 );
			}
		}

		/* If core is in halted state, execute Push-Registers function.
		 */
		if ( IsCoreHalt( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress ) )
		{
			printf( "halt state, updating registers; " );

			/* Save location where PC is halted. */
			iRc = ReadIceRegister( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, &IceRegister );

			if ( iRc ) return iRc;

			ulHaltPhysicalPcDword = IceRegister.u21IceHaltPhysicalPcU32 & 0xffff;

			/* Save instruction at current PC */
			iRc = Oct2200MemRead(	f_pPodSession, f_ulDeviceIndex, ulCoreMemBaseAddress + (ulHaltPhysicalPcDword * 4), 1, &ulHaltedInstruction );

			if ( iRc ) return iRc;

			/* Read location of push register function
			 */
			iRc = Oct2200MemRead(	f_pPodSession, f_ulDeviceIndex, ulCoreMemBaseAddress + cOPUS2_HALT_DEBUG_FUNCTION_ADDR_BYTE, 1, &ulHardDebugPushRegPc );

			if ( iRc ) return iRc;

			/* Remove Virtual Offset, BootPc is only a 16 bits field value.
			 */
			ulHardDebugPushRegPc &= 0xFFFF;

			/* Put core in soft reset, set the PC to the beginning of the Push Register function,
			 * remove the reset to have the core execute the Pus Register function, and put
			 * the reset back once it's done executing.
			 */
			iRc = CoreSetSoftReset( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, cOPUS2_ICE_STEP_COMMAND_NONE );

			if ( iRc ) return iRc;

			iRc = CoreSetBootPc( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, ulHardDebugPushRegPc );

			if ( iRc ) return iRc;

			iRc = CoreReleaseSoftReset( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress );

			if ( iRc ) return iRc;

			iTimer = 1000;
			while( IsCoreHalt( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress ) == 0 )
			{
				// Wait until the core is halted.
				OctOsalSleepMs( 1 );
				iTimer--;
				if (iTimer <= 0)
				{
					printf("error retrieving registers; ");
					break;
				}
			}

			if (iTimer <= 0)
			{
				continue;
			}

			/* Write a HALT instruction at location where the core trapped originally,
			 * put the core in soft reset, set the PC to the original trap location, 
			 * remove the reset and wait until the core states that the core is halted
			 * again.
			 */
			iRc = Oct2200MemWrite( f_pPodSession, f_ulDeviceIndex, ulCoreMemBaseAddress + (ulHaltPhysicalPcDword * 4), 1, &ulHaltInstruction );

			if ( iRc ) return iRc;

			iRc = CoreSetSoftReset( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, cOPUS2_ICE_STEP_COMMAND_NONE );

			if ( iRc ) return iRc;

			iRc = CoreSetBootPc( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, ulHaltPhysicalPcDword );

			if ( iRc ) return iRc;

			iRc = CoreReleaseSoftReset( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress );

			if ( iRc ) return iRc;

			iTimer = 1000;
			while( IsCoreHalt( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress ) == 0 )
			{
				// Wait until the core is halted.
				OctOsalSleepMs( 1 );
				iTimer--;
				if (iTimer <= 0)
				{
					printf("error restoring original program counter.\n");
					return 0xffffffff;
				}
			}

			/* Put back original instruction on which core was halted.
			 */
			iRc = Oct2200MemWrite( f_pPodSession, f_ulDeviceIndex, ulCoreMemBaseAddress + (ulHaltPhysicalPcDword * 4), 1, &ulHaltedInstruction );
		}

		printf("ok.\n");
	}

	return iRc;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
 *
 *	Function: DisplayCoreState
 *
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void DisplayCoreState( tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex )
{
	unsigned ulEr;
	unsigned ulTrapBit;
	unsigned ulIceNHrstBit;
	unsigned ulIceNSrstBit;
	unsigned ulIceRegister;
	tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG *pIceRegister;

	unsigned ulCoreIoBaseAddress;
	unsigned ulCoreMemBaseAddress;
	unsigned ulCore;

	/* Loop through all cores and validate their state.
	 */
	pIceRegister = (tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG *)&ulIceRegister;
	printf( "Checking core status.\n" );
	for ( ulCore = 0; ulCore < cOCT2224_NUM_CORES; ulCore++ )
	{

		ulCoreIoBaseAddress = cOCT2224_FORTEMAP_BASE_ADDR_IO + (ulCore * cOCT2200_DUMP_OPUS2_CORE_ADDR_OFFSET_IO);
		ulCoreMemBaseAddress = cOCT2224_FORTEMAP_BASE_ADDR + (ulCore * cOCT2200_DUMP_OPUS2_CORE_ADDR_OFFSET_MEM);

		/* Read ICE register */
		{

		ReadIceRegister( f_pPodSession, f_ulDeviceIndex, ulCoreIoBaseAddress, (tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG *)&ulIceRegister );

		ulEr = pIceRegister->u2IceEr;
		ulTrapBit = pIceRegister->u1IceTrap;
		ulIceNHrstBit = pIceRegister->u1IceNHrst;
		ulIceNSrstBit = pIceRegister->u1IceNSrst;
		}

		printf( "Core % 2d: - ICE=0x%08x - NHrst=%d - NSrst=%d - Trap=%d - Er=%d ", ulCore, (unsigned)ulIceRegister, ulIceNHrstBit, ulIceNSrstBit, ulTrapBit, ulEr );

		/* Read core status.
		 */
		if ( (ulEr == 0) && (ulTrapBit == 0) && (ulIceNHrstBit != 0) && (ulIceNSrstBit != 0) )
		{
			printf( "running; " );
		}
		else if ( (ulEr != 0) && (ulTrapBit == 0) && (ulIceNHrstBit != 0) && (ulIceNSrstBit != 0) )
		{
			printf( "halt; " );
		}

		printf("ok.\n");
	}
}
