/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCT2200DUMP.h

Copyright (c) 2011 Octasic Inc. All rights reserved.

Description: 

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: OCT2200-KERNEL-01.02.07-B2-BETA (2014/07/29)

Revision: 19500 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCT2200DUMP_H__
#define __OCT2200DUMP_H__


/*****************************  INCLUDE FILES  *******************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <octpodapi.h>
#include <octpodapi_default.h>

#ifdef _MSC_BUILD 
#pragma warning (disable: 4996 ) // this function or variable may be unsafe.
#endif

/*****************************  CONSTANTS ************************************/
#define cOCT2224_NUM_CORES				24

#define cOCT2224_CORE_MEM_SIZE_BYTE		(144*1024)

#define cDUMPCHIP_NUM_CORE_REGS			10

#define cOCT2224_FORTEMAP_BASE_ADDR		0x80000000
#define cOCT2224_FORTEMAP_BASE_ADDR_IO	0x90000000

#define cOPUS2_HALT_DEBUG_FUNCTION_ADDR_BYTE (0x7 * 4)	// 0x40007

#define cOPUS2_ICE_STEP_COMMAND_NONE	0

#define cOPUS2_INST_HALT				0xFC02F000


/* Register definitions. */

#define cOCT2200_DUMP_OPUS2_CORE_ADDR_OFFSET_IO		0x200
#define cOCT2200_DUMP_OPUS2_CORE_ADDR_OFFSET_MEM	0x80000

#define cOCT2200_DUMP_OPUS2_ICE_REG_ADDR_OFFSET		0x00000000
#define cOCT2200_DUMP_OPUS2_STEP_REG_ADDR_OFFSET	0x00000004
#define cOCT2200_DUMP_OPUS2_BOOT_PC_REG_ADDR_OFFSET	0x0000001c

#if defined( _OCT_ENDIAN_TYPE_LE_ )

typedef struct _OCT2200_DUMP_OPUS2_REGMAP_ICE_REG {

			/* 20:0 - Physical pc value that triggered the last halt. */ 
			volatile tOCT_UINT32 u21IceHaltPhysicalPcU32:21;
			/* 22:21 - Exception reason: 0 = no error, 1 = trap, 2 = halt. */ 
			volatile tOCT_UINT32 u2IceEr:2;
			/* 24:23 - Device revision identifier. These are the low 2 bits of the revision id. The MSb is the read value of the ice_boot_clk field. RevA: 000, RevB: 001, RevC: 101 */ 
			volatile tOCT_UINT32 u2RevId:2;
			/* 25 - Boot clock. This bit must be pulsed after the bootpc has been written to initiate boot process. The read value of this bit corresponds to the MSb of the rev_id. */ 
			volatile tOCT_UINT32 u1IceBootClk:1;
			/* 26 - Software controlled trap bit. */ 
			volatile tOCT_UINT32 u1IceTrap:1;
			volatile tOCT_UINT32 u3Reserved27:3;
			/* 30 - Sofware reset. Once removed, the core starts executing the instruction starting with the one at the address specified by boot_pc_reg.boot_pc. */ 
			volatile tOCT_UINT32 u1IceNSrst:1;
			/* 31 - Hardware reset. Needs to be removed before doing memdma accesses to the core. */ 
			volatile tOCT_UINT32 u1IceNHrst:1;
} tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG;  /* 0x0 */

#else

typedef struct _OCT2200_DUMP_OPUS2_REGMAP_ICE_REG {


			/* 31 - Hardware reset. Needs to be removed before doing memdma accesses to the core. */ 
			volatile tOCT_UINT32 u1IceNHrst:1;
			/* 30 - Sofware reset. Once removed, the core starts executing the instruction starting with the one at the address specified by boot_pc_reg.boot_pc. */ 
			volatile tOCT_UINT32 u1IceNSrst:1;

			volatile tOCT_UINT32 u3Reserved27:3;

			/* 26 - Software controlled trap bit. */ 
			volatile tOCT_UINT32 u1IceTrap:1;

			/* 25 - Boot clock. This bit must be pulsed after the bootpc has been written to initiate boot process. The read value of this bit corresponds to the MSb of the rev_id. */ 
			volatile tOCT_UINT32 u1IceBootClk:1;

			/* 24:23 - Device revision identifier. These are the low 2 bits of the revision id. The MSb is the read value of the ice_boot_clk field. RevA: 000, RevB: 001, RevC: 101 */ 
			volatile tOCT_UINT32 u2RevId:2;

			/* 22:21 - Exception reason: 0 = no error, 1 = trap, 2 = halt. */ 
			volatile tOCT_UINT32 u2IceEr:2;

			/* 20:0 - Physical pc value that triggered the last halt. */ 
			volatile tOCT_UINT32 u21IceHaltPhysicalPcU32:21;

} tOCT2200_DUMP_OPUS2_REGMAP_ICE_REG;  /* 0x0 */

#endif

#if defined( _OCT_ENDIAN_TYPE_LE_ )

typedef struct _OCT2200_DUMP_OPUS2_REGMAP_STEP_REG {
			/* 0 - Halt's Interrupt Request Level. Only used with step command "ICE_SC_ASYNC_ICE_STOP".
				IML         step_halt_irl
						   0         1
				0:		 Int        Int
				1:M		 Int        Int
				2:w		 Int        Int
				3:m       NO        Int
				 */ 
			volatile tOCT_UINT32 u1HaltIrl:1;
			/* 2:1 - software controlled stepping command */ 
			volatile tOCT_UINT32 u2StepCmd:2;
			/* 3 - 
			When 0, halts caused by "ICE_SC_HALT_ON_JUMP_TAKEN" will NOT trigger in the exception handler, same behaviour has in Kernel Assisted Mode.
			When 1, halts caused by "ICE_SC_HALT_ON_JUMP_TAKEN" will trigger in the exception handler.
			    */ 
			volatile tOCT_UINT32 u1AllowHaltInExceptionHandler:1;
			volatile tOCT_UINT32 u28Reserved4:28;
} tOCT2200_DUMP_OPUS2_REGMAP_STEP_REG;  /* 0x4 */

#else

typedef struct _OCT2200_DUMP_OPUS2_REGMAP_STEP_REG {

			volatile tOCT_UINT32 u28Reserved4:28;

			/* 3 - 
			When 0, halts caused by "ICE_SC_HALT_ON_JUMP_TAKEN" will NOT trigger in the exception handler, same behaviour has in Kernel Assisted Mode.
			When 1, halts caused by "ICE_SC_HALT_ON_JUMP_TAKEN" will trigger in the exception handler.
			    */ 
			volatile tOCT_UINT32 u1AllowHaltInExceptionHandler:1;

			/* 2:1 - software controlled stepping command */ 
			volatile tOCT_UINT32 u2StepCmd:2;

			/* 0 - Halt's Interrupt Request Level. Only used with step command "ICE_SC_ASYNC_ICE_STOP".
				IML         step_halt_irl
						   0         1
				0:		 Int        Int
				1:M		 Int        Int
				2:w		 Int        Int
				3:m       NO        Int
				 */ 
			volatile tOCT_UINT32 u1HaltIrl:1;

} tOCT2200_DUMP_OPUS2_REGMAP_STEP_REG;  /* 0x4 */

#endif

#if defined( _OCT_ENDIAN_TYPE_LE_ )

typedef struct _OCT2200_DUMP_OPUS2_REGMAP_BOOT_PC_REG {
			/* 15:0 -  */ 
			volatile tOCT_UINT32 u16BootPc:16;
			volatile tOCT_UINT32 u4Reserved16:4;
			/* 22:20 -  */ 
			volatile tOCT_UINT32 u3MemRclkDsel:3;
			volatile tOCT_UINT32 u9Reserved23:9;
} tOCT2200_DUMP_OPUS2_REGMAP_BOOT_PC_REG;  /* 0x1c */

#else

typedef struct _OCT2200_DUMP_OPUS2_REGMAP_BOOT_PC_REG {

			volatile tOCT_UINT32 u9Reserved23:9;

			/* 22:20 -  */ 
			volatile tOCT_UINT32 u3MemRclkDsel:3;

			volatile tOCT_UINT32 u4Reserved16:4;

			/* 15:0 -  */ 
			volatile tOCT_UINT32 u16BootPc:16;

} tOCT2200_DUMP_OPUS2_REGMAP_BOOT_PC_REG;  /* 0x1c */

#endif

/*****************************  MACROS  **************************************/
#define BSWAP_IFLE(x) (((unsigned)x >> 24) | ((unsigned)x << 24) | (((unsigned)x & 0x00FF0000) >> 8) | (((unsigned)x & 0x0000FF00) << 8))


/*****************************  PROTOTYPES  **********************************/

/* PODIF.cpp */
int InitOctPodApi( unsigned f_ulIpAddr, unsigned f_ulTcpPort, tPOCTPODAPI_SESS * f_ppSession );
int TerminateOctPodApi( tPOCTPODAPI_SESS f_pSession );
int Oct2200IoRead(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned *			f_pulReadData );
int Oct2200IoWrite(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned 			f_ulWriteData );
int Oct2200MemRead(	tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned			f_ulSizeDword,
					unsigned *			f_pulReadData );
int Oct2200MemWrite(tPOCTPODAPI_SESS	f_pSession, 
					unsigned			f_ulDeviceIndex, 
					unsigned			f_ulAddressByte, 
					unsigned			f_ulSizeDword,
					unsigned *			f_pulWriteData );

/* DUMPCHIP.cpp */
int Oct2200DumpChip( char * f_szFileName, tPOCTPODAPI_SESS f_pPodSession, unsigned f_ulDeviceIndex );


#endif /* __OCT2200DUMP_H__ */
