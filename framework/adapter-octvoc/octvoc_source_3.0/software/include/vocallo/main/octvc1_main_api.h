/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_MAIN_API.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the MAIN API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_MAIN_API_H__
#define __OCTVC1_MAIN_API_H__


/*****************************  INCLUDE FILES  *******************************/
#include "../../octdev_types.h"
#include "../../octdev_devices.h"
#include "../octvc1_msg.h"
#include "../octvc1_handle.h"
#include "../octvc1_fifo.h"
#include "../octvc1_buffer.h"
#include "../octvc1_eth.h"
#include "../octvc1_mac.h"
#include "../octvc1_cursor.h"
#include "../octvc1_list.h"
#include "../octvc1_log.h"

#include "octvc1_main_id.h"
#include "octvc1_main_rc.h"

/************************  COMMON DEFINITIONS  *******************************/

#define cOCTVC1_MAIN_MAX_CORE_NUMBER						24		 	/* Maximum number of core in the chip. */
#define cOCTVC1_MAIN_SPI_ACCESS_TRANSFER_MAX_LENGTH			16		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_SPI_CLOCK_POLARITY_ENUM : 	SPI clock polarity.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_SPI_CLOCK_POLARITY_ENUM				tOCT_UINT32

#define cOCTVC1_MAIN_SPI_CLOCK_POLARITY_ENUM_LOW			0		
#define cOCTVC1_MAIN_SPI_CLOCK_POLARITY_ENUM_HIGH			1		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_SPI_CLOCK_PHASE_ENUM : 	SPI clock phase.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_SPI_CLOCK_PHASE_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_SPI_CLOCK_PHASE_ENUM_CHIP_SELECT_EDGE	0		
#define cOCTVC1_MAIN_SPI_CLOCK_PHASE_ENUM_CLOCK_TRANSITION	1		

#define cOCTVC1_MAIN_DEVICE_MAX_INFO_BYTE_SIZE				768		 	/* Device info buffer size, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_MAX_INFO_BYTE_SIZE			1024	 	/* Application info buffer size, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_MAX_NAME_LENGTH			31		 	/* Application name max length, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_MAX_SHORT_NAME_LENGTH		15		 	/* Application short_name max length, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_MAX_DESCRIPTION_LENGTH		127		 	/* Application description max length, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_MAX_VERSION_LENGTH			31		 	/* Application version max length, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_SYSTEM_MAX_INFO_BYTE_SIZE	512		 	/* System info max length, in bytes. */
#define cOCTVC1_MAIN_APPLICATION_SYSTEM_MAX_PLATFORM_LENGTH	31		 	/* System platform max length, in bytes. */
#define cOCTVC1_MAIN_USER_MAX_INFO_BYTE_SIZE				512		 	/* User info buffer size, in bytes. */
#define cOCTVC1_MAIN_FILE_MAX_DATA_BYTE_SIZE				400		 	/* File commands (read/write) buffer size, in bytes. */
#define cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE				1024	
#define cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER			4		
#define cOCTVC1_MAIN_API_LICENSING_MAX_STRING_LENGTH		63		 	/* Maximum length, including trailing zero that a licensed feature or module */
 																		/* name can have, in bytes. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_LICENSING_CURSOR

 Members:
	szFeatureName
 		NULL terminated name of the feature.
	ulGetMode
		Default:	cOCTVC1_OBJECT_CURSOR_ENUM_FIRST
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT8					szFeatureName[(cOCTVC1_MAIN_API_LICENSING_MAX_STRING_LENGTH+1)];
	tOCTVC1_OBJECT_CURSOR_ENUM	ulGetMode;

} tOCTVC1_MAIN_LICENSING_CURSOR;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM : 	Licensing feature types.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM		tOCT_UINT32

#define cOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM_FLAG	0x1		
#define cOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM_COUNT	0x2		
#define cOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM_MIN	0x3		
#define cOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM_MAX	0x4		

/*-------------------------------------------------------------------------------------
 	MAIN API configuration values
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_FIFO_POOL_ID_MGW_SYSTEM				0		
#define cOCTVC1_MAIN_FIFO_POOL_ID_MGW_ROUTER				1		
#define cOCTVC1_MAIN_FIFO_POOL_ID_MGW_VSP_VOC				4		
#define cOCTVC1_MAIN_ETH_MAX_NUM_PORT						2		
#define cOCTVC1_MAIN_OCT1010_ETH_MAX_NUM_PORT				8		
#define cOCTVC1_MAIN_USER_INFO_SIZE							0x80	

/*-------------------------------------------------------------------------------------
 	MAIN API configuration default values.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_PKT_QUEUES_BYTE_SIZE	1048576	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_ACCEPT_ALL_MAC		cOCT_FALSE	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_ACCEPT_UNICAST		cOCT_TRUE	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_ACCEPT_MULTICAST		cOCT_TRUE	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_ACCEPT_BAD_CRC_PKT	cOCT_FALSE	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_LONG_PKT_FORMAT		cOCT_FALSE	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_RESTRICTED_API		cOCT_FALSE	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_BROADCAST_FORWARD_PORT	cOCTVC1_ETH_PORT_ID_ENUM_INVALID	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_MULTICAST_FORWARD_PORT	cOCTVC1_ETH_PORT_ID_ENUM_INVALID	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_UNICAST_FORWARD_PORT	cOCTVC1_ETH_PORT_ID_ENUM_INVALID	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_RX_MIRROR_FORWARD_PORT	cOCTVC1_ETH_PORT_ID_ENUM_INVALID	
#define cOCTVC1_MAIN_DEFAULT_ETH_PORT_ETHERNET_PQ_TCI		cOCTVC1_ETH_PORT_ID_ENUM_INVALID	

/*-------------------------------------------------------------------------------------
 	FIFO default values.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_DEFAULT_FIFO_SYSTEM_FIFO_BYTE_SIZE		524288	
#define cOCTVC1_MAIN_DEFAULT_FIFO_ROUTER_FIFO_BYTE_SIZE		196608	
#define cOCTVC1_MAIN_DEFAULT_FIFO_ROUTER_FIFO_LARGE_BYTE_SIZE	1048576	
#define cOCTVC1_MAIN_DEFAULT_FIFO_VSP_VOC_FIFO_BYTE_SIZE	4096	

/*-------------------------------------------------------------------------------------
 	GPIO default values.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_DEFAULT_GPIO_OUTPUT_VALUE				0x00000000	
#define cOCTVC1_MAIN_DEFAULT_GPIO_TRISTATE_HIGH				0x00000000	
#define cOCTVC1_MAIN_DEFAULT_GPIO_DIRECTION					0x00000000	

/*-------------------------------------------------------------------------------------
 	DMA default values.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_DEFAULT_DMA_TRACE_ENABLE				0		
#define cOCTVC1_MAIN_DEFAULT_DMA_TRACE_MAX_EVENT			16		
#define cOCTVC1_MAIN_DEFAULT_DMA_TRACE_LAST_EVENT			cOCT_TRUE	
#define cOCTVC1_MAIN_DEFAULT_DMA_TRACE_CORE_MASK			0x0000	

/*-------------------------------------------------------------------------------------
 	MAIN API Object Type.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_OBJ_TYPE_DEBUG_FORWARD					(0x0001|cOCTVC1_HANDLE_BASE_OBJ_TYPE_MAIN)	
/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_BOOT_PROGRESS_ENUM : 	Control process booting progress.
 	Control process booting progress.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_BOOT_PROGRESS_ENUM										tOCT_UINT32

#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_DONE								0x00	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_STARTING_CONTROL					0x01	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_REMAPPING_CONTROL					0x02	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_ALLOCATING_LOCAL_MEMORY				0x03	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_VALIDATING_LICENSE					0x04	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_PARSING_CONFIG_FILE					0x05	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_CONTROL_FIFO			0x06	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_GPIO					0x07	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_MAIN_API				0x08	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_CPP_API				0x09	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_NET_API				0x0A	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_VSPMP_VOC_MANAGEMENT	0x0B	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_VSPMP_VID_MANAGEMENT	0x0C	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_TDM_DRIVER_MEMORY		0x0D	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_AF_SERVER_MEMORY		0x0E	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_ALLOCATING_VSPMGR_MEMORY			0x0F	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_STARTING_ROUTER						0x10	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_STARTING_SCHEDULER					0x11	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_STARTING_VSPMGR						0x12	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_VSPMP_VOC_MEMORY		0x13	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_INITIALIZING_VSPMP_VID_MEMORY		0x14	
#define cOCTVC1_MAIN_BOOT_PROGRESS_ENUM_VALIDATING_SYSTEM_CLOCK				0x15	

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_SYSLOG_MSG_ENUM : 	System log message.
 	System log message.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_SYSLOG_MSG_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE		0xC0000000	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_BASE		(0x0000|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_ERROR		(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_FIRMWARE_UPDATE_SUCCESSFUL	(0x02|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_VALIDATION_ERROR_LOOPBACK	(0x03|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_BOOT_IMAGE_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE				(0x0100|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_FILE_NOT_FOUND		(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_INVALID_XML_VERSION	(0x02|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_MALFORMED_XML		(0x03|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_NO_ETHERNET_PORTS	(0x04|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_NO_UNRESTRICTED_ETHERNET_PORTS	(0x05|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_INVALID_ETHERNET_PORT_INTERFACE	(0x06|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CFG_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE				(0x0200|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_ETH_PORTS_DEFAULT	(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FATAL_VSP_COMMAND_TIMEOUT	(0x02|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FATAL_VSP_COMMAND_SEQUENCE	(0x03|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_VSP_CORE_ALLOC	(0x04|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_RESET				(0x05|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_INIT_DONE			(0x06|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	 	/* Will never be returned. Reserved for internal use. */
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_EXT_MEM_ALLOC		(0x07|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_PROCESS_CREATE	(0x08|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_THREAD_CREATE		(0x09|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_TOO_MANY_VSP_CHANNELS	(0x0A|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_ETH_QUEUE_ALLOC	(0x0B|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_VSPMGR_ALLOC		(0x0C|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_MAIN_ALLOC		(0x0D|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_NET_ALLOC			(0x0E|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_AF_ALLOC			(0x0F|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_TDM_ALLOC			(0x10|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FIFO_ALLOC		(0x11|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_CORE_MONITORING	(0x12|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_IO_MONITORING		(0x13|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_ETH_PORT_MONITORING	(0x14|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_ROUTER_MONITORING	(0x15|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_CORE_REMAP		(0x16|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_ROUTER_RESOURCES	(0x17|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_SCHED_CREATE		(0x18|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_TDM_RESET			(0x19|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_DIRECTORY_TREE	(0x1A|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FAILURE_RECOVERED	(0x1B|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FAILURE_CORE_DISABLED	(0x1C|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_ETH_PORT_INIT		(0x1D|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_CORE_HALTED_AND_DUMPED	(0x1E|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FAILOVER_STARTED	(0x1F|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FAILOVER_SUCCESS	(0x20|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_FAILOVER_ERROR	(0x21|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_CTRL_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_BASE				(0x0300|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_BOOT_IMAGE_UPDATE_DONE	(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_OCT1010ID_UPDATE_DONE	(0x02|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_MALFORMED_TARBALL	(0x03|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_FS_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_LOG_BASE				(0x0400|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_LOG_RESET				(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_LOG_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_BASE				(0x0500|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_ARP_MODULE			(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_ND_MODULE			(0x02|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_RTCP_TIMER			(0x03|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_NET_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_BASE				(0x0600|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_MAX_TSST			(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_NO_CLOCK			(0x02|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_UNSUPPORTED_CLOCK_SPEED_AUTO_DETECT	(0x03|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_INVALID_MODULE_TYPE	(0x04|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_TRI_STATE_NOT_SUPPORTED	(0x05|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_TDM_BASE)	

#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_LICENSING_BASE			(0x0700|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_SYSLOG_MSG_BASE)	
#define cOCTVC1_MAIN_SYSLOG_MSG_ENUM_LICENSING_FORMAT_ERROR	(0x01|cOCTVC1_MAIN_SYSLOG_MSG_ENUM_LICENSING_BASE)	

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_EVT_MASK : 	Event generation mask.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_EVT_MASK										tOCT_UINT32

#define cOCTVC1_MAIN_EVT_MASK_NONE									0		
#define cOCTVC1_MAIN_EVT_MASK_GPIO_CHANGE							((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_MAIN_EVT_MASK_PHY_STATUS							((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_MAIN_EVT_MASK_CORE_STATUS							((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_MAIN_EVT_MASK_PROCESS_CPU_USAGE						((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_MAIN_EVT_MASK_TRACING_BUFFER_FULL					((tOCT_UINT32)(1<<4) )	
#define cOCTVC1_MAIN_EVT_MASK_TRACING_STOP							((tOCT_UINT32)(1<<5) )	
#define cOCTVC1_MAIN_EVT_MASK_REDUNDANCY_SERVER_MGW_FAILOVER_DONE	((tOCT_UINT32)(1<<6) )	

#define cOCTVC1_MAIN_API_SYSTEM_SESSION_INDEX_CURRENT_TRANSPORT	0xF0000000	 	/* Select the session used by the current transport. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_SESSION_INFO
 		API SESSION information

 Members:
	ulActiveFlag
 		Session active flag
	ulSessionId
 		Session id
	ulTransportSessionIndex
 		Session Index use to transport this command
	ulTransportSessionId
 		Session ID use to transport this command
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32		ulActiveFlag;
	tOCT_UINT32		ulSessionId;
	tOCTVC1_INDEX	ulTransportSessionIndex;
	tOCT_UINT32		ulTransportSessionId;

} tOCTVC1_MAIN_SESSION_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_SESSION_STATS
 		API SESSION stats

 Members:
	ulLastCmdTimestamp
 		Timestamp of the last command received
	ulExpTransactionId
 		Next Expected transaction id
	ulAcceptedCmdCnt
 		Total of accepted commands
	ulRejectedCmdCnt
 		Total of rejected commands
	ulRetryCmdCnt
 		Total of retry commands
	ulResyncCnt
 		Total of transaction id resynchronization
	ulSessionCnt
 		Total of time this session index have been used with a different client session
	ulEvtSentCnt
 		Next Expected transaction id
	ulEvtSentErrCnt
 		Next Expected transaction id
	ulLastEvtTimestamp
 		Timestamp of the last event sent
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulLastCmdTimestamp;
	tOCT_UINT32	ulExpTransactionId;
	tOCT_UINT32	ulAcceptedCmdCnt;
	tOCT_UINT32	ulRejectedCmdCnt;
	tOCT_UINT32	ulRetryCmdCnt;
	tOCT_UINT32	ulResyncCnt;
	tOCT_UINT32	ulSessionCnt;
	tOCT_UINT32	ulEvtSentCnt;
	tOCT_UINT32	ulEvtSentErrCnt;
	tOCT_UINT32	ulLastEvtTimestamp;

} tOCTVC1_MAIN_SESSION_STATS;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_SESSION_EVT_INFO
 		API SESSION Event Info

 Members:
	ulEvtActiveFlag
 		Event activate flag
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32	ulEvtActiveFlag;

} tOCTVC1_MAIN_SESSION_EVT_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_THREAD_CPU_USAGE

 Members:
	hThread
	ulCpuUsagePercent
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	hThread;
	tOCT_UINT32	ulCpuUsagePercent;

} tOCTVC1_MAIN_THREAD_CPU_USAGE;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_PROCESS_TYPE_ENUM : 	Process utilization type.
 	Process utilization type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_PROCESS_TYPE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_INVALID				0		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_CONTROL				1		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_TDM_DRIVER			2		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_ROUTER				3		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_SCHEDULER			4		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_VSPMGR				5		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_AF_SRV				6		
#define cOCTVC1_MAIN_PROCESS_TYPE_ENUM_CAMERA_DRIVER		7		 	/* Fully DEPRECATED as of OCTVOC-2.00.00-PR. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_PROCESS_STATE_ENUM : 	Process utilization type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_PROCESS_STATE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_INVALID				0		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_RESET				1		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_CREATE				2		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_WAITING				3		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_READY				4		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_RUNNING				5		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_ERROR				6		
#define cOCTVC1_MAIN_PROCESS_STATE_ENUM_HALT				7		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_PROCESS_ERROR
 		Process Errors

 Members:
	ulInputOverflowCnt
 		Count of process input overflow
	ulInputUnderflowCnt
 		Count of process input underflow
	ulOutputOverflowCnt
 		Count of process output overflow
	ulOutputUnderflowCnt
 		Count of process output underflow
	ulIpcMsgMissCnt
 		Total number of IPC messages the process missed.
	ulLastErrorRc
 		An error code that should be set when the process has encountered an error
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulInputOverflowCnt;
	tOCT_UINT32	ulInputUnderflowCnt;
	tOCT_UINT32	ulOutputOverflowCnt;
	tOCT_UINT32	ulOutputUnderflowCnt;
	tOCT_UINT32	ulIpcMsgMissCnt;
	tOCT_UINT32	ulLastErrorRc;

} tOCTVC1_MAIN_PROCESS_ERROR;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_IPC_PORT_TYPE_ENUM : 	IPC port type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_IPC_PORT_TYPE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_IPC_PORT_TYPE_ENUM_INVALID				0		
#define cOCTVC1_MAIN_IPC_PORT_TYPE_ENUM_UNIDIR_RECV			1		
#define cOCTVC1_MAIN_IPC_PORT_TYPE_ENUM_UNIDIR_SEND			2		
#define cOCTVC1_MAIN_IPC_PORT_TYPE_ENUM_BIDIR				3		
#define cOCTVC1_MAIN_IPC_PORT_TYPE_ENUM_LOCAL				4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_IPC_PORT_STATE_ENUM : 	IPC port type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_IPC_PORT_STATE_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_IPC_PORT_STATE_ENUM_INVALID			0		
#define cOCTVC1_MAIN_IPC_PORT_STATE_ENUM_ERROR				1		
#define cOCTVC1_MAIN_IPC_PORT_STATE_ENUM_CONFIG				2		
#define cOCTVC1_MAIN_IPC_PORT_STATE_ENUM_WAIT_REMOTE		3		
#define cOCTVC1_MAIN_IPC_PORT_STATE_ENUM_READY				4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM : 	Core Status.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_RESET				0		
#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_RUNNING				1		
#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_HALT					2		
#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_TRAP					3		
#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_ACCESS_VIOLATION		4		
#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_NOT_PRESENT			5		
#define cOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM_FAILURE_DETECTED		6		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM : 	DEPRECATED as of OCTVOC-1.06.00-PR. Replaced by
 	tOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM. Refer to the Main API document octvocas5001
 	for further information.
 	Core Status.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM_RESET				0		
#define cOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM_RUNNING			1		
#define cOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM_HALT				2		
#define cOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM_TRAP				3		
#define cOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM_ACCESS_VIOLATION	4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_FAILURE_MASK : 	Main core failure mask.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_FAILURE_MASK							tOCT_UINT32

#define cOCTVC1_MAIN_FAILURE_MASK_NONE						((tOCT_UINT32)(0<<0) )	
#define cOCTVC1_MAIN_FAILURE_MASK_MEMORY					((tOCT_UINT32)(1<<0) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OPUS_CORE_STATUS

 Members:
	ulCoreStatus
	ulProgramCounter
	ulFailureMask
	ulAccessViolationAddress
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MAIN_OPUS_CORE_STATUS_ENUM	ulCoreStatus;
	tOCT_UINT32							ulProgramCounter;
	tOCT_UINT32							ulFailureMask;
	tOCT_UINT32							ulAccessViolationAddress;

} tOCTVC1_MAIN_OPUS_CORE_STATUS;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OCT1010_CORE_STATUS

 Members:
	ulCoreStatus
	ulProgramCounter
	ulAccessViolationAddress
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MAIN_OCT1010_CORE_STATUS_ENUM	ulCoreStatus;
	tOCT_UINT32								ulProgramCounter;
	tOCT_UINT32								ulAccessViolationAddress;

} tOCTVC1_MAIN_OCT1010_CORE_STATUS;

#define cOCTVC1_MAIN_PROCESS_IMAGE_NAME_MAX_LENGTH			63		 	/* Process image string length restriction. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OPUS_CORE_INFO

 Members:
	hProcess
		Default:	cOCTVC1_HANDLE_INVALID
 		Process handle identifier. Value INVALID means no process running on this core.
	ulPhysicalCoreId
		Default:	0
 		Physical core index (1..cOCTVC1_MAIN_MAX_CORE_NUMBER). Value 0 means no core is
 		running for this logical identifier.
	ulProcessImageType
		Default:	cOCTVC1_MAIN_PROCESS_TYPE_ENUM_INVALID
 		Process Type identifier. Value INVALID means no process running on this core.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32						hProcess;
	tOCT_UINT32						ulPhysicalCoreId;
	tOCTVC1_MAIN_PROCESS_TYPE_ENUM	ulProcessImageType;

} tOCTVC1_MAIN_OPUS_CORE_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OCT1010_CORE_INFO

 Members:
	hProcess
		Default:	cOCTVC1_HANDLE_INVALID
 		Process handle identifier. Value INVALID means no process running on this core.
	hThread
		Default:	cOCTVC1_HANDLE_INVALID
 		Thread handle identifier.. Value INVALID means no thread running on this core.
	ulProcessImageType
		Default:	cOCTVC1_MAIN_PROCESS_TYPE_ENUM_INVALID
 		Process Type identifier. Value INVALID means no process running on this core.
	szProcessImageName
 		Name of the process running on the core.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32						hProcess;
	tOCT_UINT32						hThread;
	tOCTVC1_MAIN_PROCESS_TYPE_ENUM	ulProcessImageType;
	tOCT_UINT8						szProcessImageName[(cOCTVC1_MAIN_PROCESS_IMAGE_NAME_MAX_LENGTH+1)];/* NOSWAPMAC */

} tOCTVC1_MAIN_OCT1010_CORE_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM : 	TDM stream frequency.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM_2MHZ				0		
#define cOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM_4MHZ				1		
#define cOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM_8MHZ				2		
#define cOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM_16MHZ				3		
#define cOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM_RESERVED			4		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM : 	Ethernet port interface type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM			tOCT_UINT32

#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_INVALID	0xFFFFFFFF	
#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_SERDES0	0		
#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_SERDES1	1		
#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_SERDES2	2		
#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_SERDES3	3		
#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_ETH0		4		
#define cOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM_ETH1		5		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_ETH_PORT_MODE_ENUM : 	Ethernet port mode.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_ETH_PORT_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_INVALID				0xFFFFFFFF	
#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_MII_10				0		
#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_MII_100				1		
#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_RMII_100			2		
#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_GMII_1000			3		
#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_RGMII_1000			4		
#define cOCTVC1_MAIN_ETH_PORT_MODE_ENUM_SGMII_1000			5		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_ETH_MODE_ENUM : 	Ethernet port mode of operation.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_ETH_MODE_ENUM							tOCT_UINT32

#define cOCTVC1_MAIN_ETH_MODE_ENUM_INVALID					0xFFFFFFFF	
#define cOCTVC1_MAIN_ETH_MODE_ENUM_MII						0		
#define cOCTVC1_MAIN_ETH_MODE_ENUM_RMII						1		
#define cOCTVC1_MAIN_ETH_MODE_ENUM_GMII						2		
#define cOCTVC1_MAIN_ETH_MODE_ENUM_RGMII					3		
#define cOCTVC1_MAIN_ETH_MODE_ENUM_SGMII					4		

#define cOCTVC1_MAIN_ETH_PORT_PHY_ADDRESS_INVALID			63		 	/* Invalid Phy Address */
 																		/* This definition indicates that either no PHY is present or */
 																		/* that communication with the phy is not allowed. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_ETH_PORT_CONFIG_DYNAMIC

 Members:
	ulEthPortEnableFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
	MacAddress
	ulAcceptAllMacFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulAcceptUnicastFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulAcceptMulticastFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulAcceptBadCrcPktFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulAcceptLongPktFormatFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulBroadcastForwardPort
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulMulticastForwardPort
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulUnicastForwardPort
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulRxMirrorForwardPort
		Default:	cOCTVC1_DO_NOT_MODIFY
	ulRestrictedApiFlag
		Default:	cOCTVC1_DO_NOT_MODIFY
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_BOOL32					ulEthPortEnableFlag;
	tOCTVC1_MAC_ADDRESS			MacAddress;
	tOCT_BOOL32					ulAcceptAllMacFlag;
	tOCT_BOOL32					ulAcceptUnicastFlag;
	tOCT_BOOL32					ulAcceptMulticastFlag;
	tOCT_BOOL32					ulAcceptBadCrcPktFlag;
	tOCT_BOOL32					ulAcceptLongPktFormatFlag;
	tOCTVC1_ETH_PORT_ID_ENUM	ulBroadcastForwardPort;
	tOCTVC1_ETH_PORT_ID_ENUM	ulMulticastForwardPort;
	tOCTVC1_ETH_PORT_ID_ENUM	ulUnicastForwardPort;
	tOCTVC1_ETH_PORT_ID_ENUM	ulRxMirrorForwardPort;
	tOCT_BOOL32					ulRestrictedApiFlag;

} tOCTVC1_MAIN_ETH_PORT_CONFIG_DYNAMIC;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_ETH_PORT_CONFIG_STATIC

 Members:
	ulInterfaceType
	ulMode
	ulSpeed
	ulFullDuplexFlag
	ulPhyAddress
	ulPktQueuesByteSize
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MAIN_ETH_PORT_INTERFACE_TYPE_ENUM	ulInterfaceType;
	tOCTVC1_MAIN_ETH_MODE_ENUM					ulMode;
	tOCT_UINT32									ulSpeed;
	tOCT_BOOL32									ulFullDuplexFlag;
	tOCT_UINT32									ulPhyAddress;
	tOCT_UINT32									ulPktQueuesByteSize;

} tOCTVC1_MAIN_ETH_PORT_CONFIG_STATIC;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_ETH_PORT_STATS

 Members:
	ulRxPktErrorCnt
 		Number of times Ethernet port detected packets with the RX_ER signal set during
 		reception. Note that an odd number of nibbles will also lead to this error.
 		NOTE: available on OCT1010 only.
	ulRxOddNibbleCnt
 		Number of times Ethernet port detected packets with an odd number of nibbles. A
 		packet may have an odd number of preamble nibbles.
 		NOTE: available on OCT1010 only
	ulRxCrcErrorCnt
 		Number of times the Ethernet port detected packets with an invalid Cyclic
 		Redundancy Check (CRC).
	ulRxSfdAbsentCnt
 		Number of times Ethernet port detected packets without a Start Frame Delimiter
 		(SFD) byte.
 		NOTE: available on OCT1010 only
	ulRxShortFrameCnt
 		Number of times Ethernet port detected packets that were too short. A packet
 		must be at least 64 bytes long (from MACs to CRC).
	ulRxLongFrameCnt
 		Number of times Ethernet port detected packets that were too long. A packet
 		must be no more than 1536 bytes long (from MACs to CRC) if
 		ulAcceptLongPktFormatFlag = '0', and no more than 2044 bytes if
 		ulAcceptLongPktFormatFlag = '1'.
	ulRxFalseCarrierCnt
 		Number of times Ethernet port detected false carrier event
 		NOTE: available on OCT1010 only
	ulTxFalseCarrierCnt
 		Number of frames aborted due to no carrier or loss of carrier
 		NOTE: not available on OCT1010.
	ulRxMemOverflowCnt
 		Number of times Ethernet port detected an overflow in the Rx packet flow. If an
 		overflow occurs, the packet is dropped and not written to the Rx external
 		memory packet queue.
	ulRxBufferOverflowCnt
 		Number of times Ethernet port detected that Rx buffer has overflowed. This
 		should never happen. If this occurs,it means the module has halted all packet
 		processing in both the Rx and Tx directions.
 		NOTE: available on OCT1010 only
	ulRxPauseFrameCnt
 		Number of times Ethernet port detected a PAUSE frame.
	ulTxPauseFrameCnt
 		Number of times Ethernet port sent a PAUSE frame.
	ulTxMemChecksum
 		Number of times Ethernet port detected a packet read from the Tx external
 		memory packet queue with an invalid checksum. If this occurs,it means the
 		module has halted all packet processing in both the Rx and Tx directions.
 		NOTE: available on OCT1010 only
	ulTxBufferUnderflowCnt
 		Number of times the Ethernet port detected the Tx buffer has underflowed.
 		NOTE: If this occurs on OCT1010,it means the module has halted all packet
 		processing in both the Rx and Tx directions.
	ulDefaultMacAddressUsedFlag
 		DEPRECATED as of OCTVOC-2.01.00-PR.
 		Indicate that the FPGA use the default locally administrated MAC address. '0'
 		indicate a MAC address as been assigned to the module and '1' indicate the
 		module use the FPGA default mac (02:0c:90:ff:ff:xx).
	ulTxLateCollisionCnt
 		Number of frames aborted due to late collision error.
 		NOTE: not available on OCT1010.
	ulTxExcessCollisionCnt
 		Number of frames aborted due to excessive collision errors.
 		NOTE: not available on OCT1010.
	ulTxExcessDeferralCnt
 		Number of frames aborted due to excessive deferral error.
 		NOTE: not available on OCT1010.
	ulTxJabberTimeoutCnt
 		Number of times the Ethernet port detected a Tx jabber timeout. If this happen
 		then the module has internally halted all packet processing in both the Rx and
 		Tx directions.
 		NOTE: not available on OCT1010.
	ulRxAlignmentErrorCnt
 		Number of frames received with alignment (dribble) error. Valid only in 10/100
 		mode.
 		NOTE: not available on OCT1010.
	ulRxJabberErrorCnt
 		Number of giant frames received with length (including CRC) greater than 1,518
 		bytes (1,522 bytes for VLAN tagged) and with CRC error.
 		NOTE: not available on OCT1010.
	ulRxLengthErrorCnt
 		Number of frames received with length error (Length type field does not equal
 		frame size), for all frames with valid length field.
 		NOTE: not available on OCT1010.
	ulRxOutOfRangeTypeCnt
 		Number of frames received with length field not equal to the valid frame size
 		(greater than 1,500 but less than 1,536).
 		NOTE: not available on OCT1010.
	ulRxWatchdogErrorCnt
 		Number of frames dropped due to a watchdog timeout. Frames larger than 2,048
 		bytes will be aborted due to the watchdog time-out.
 		NOTE: not available on OCT1010.
	ulRxIPv4HeaderErrorCnt
 		Number of IPv4 datagrams received with header errors.
 		NOTE: not available on OCT1010.
	ulRxIPv6HeaderErrorCnt
 		Number of IPv6 datagrams received with header errors.
 		NOTE: not available on OCT1010.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulRxPktErrorCnt;
	tOCT_UINT32	ulRxOddNibbleCnt;
	tOCT_UINT32	ulRxCrcErrorCnt;
	tOCT_UINT32	ulRxSfdAbsentCnt;
	tOCT_UINT32	ulRxShortFrameCnt;
	tOCT_UINT32	ulRxLongFrameCnt;
	tOCT_UINT32	ulRxFalseCarrierCnt;
	tOCT_UINT32	ulTxFalseCarrierCnt;
	tOCT_UINT32	ulRxMemOverflowCnt;
	tOCT_UINT32	ulRxBufferOverflowCnt;
	tOCT_UINT32	ulRxPauseFrameCnt;
	tOCT_UINT32	ulTxPauseFrameCnt;
	tOCT_UINT32	ulTxMemChecksum;
	tOCT_UINT32	ulTxBufferUnderflowCnt;
	tOCT_BOOL32	ulDefaultMacAddressUsedFlag;
	tOCT_UINT32	ulTxLateCollisionCnt;
	tOCT_UINT32	ulTxExcessCollisionCnt;
	tOCT_UINT32	ulTxExcessDeferralCnt;
	tOCT_UINT32	ulTxJabberTimeoutCnt;
	tOCT_UINT32	ulRxAlignmentErrorCnt;
	tOCT_UINT32	ulRxJabberErrorCnt;
	tOCT_UINT32	ulRxLengthErrorCnt;
	tOCT_UINT32	ulRxOutOfRangeTypeCnt;
	tOCT_UINT32	ulRxWatchdogErrorCnt;
	tOCT_UINT32	ulRxIPv4HeaderErrorCnt;
	tOCT_UINT32	ulRxIPv6HeaderErrorCnt;

} tOCTVC1_MAIN_ETH_PORT_STATS;

#define cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH					127		 	/* Filesystem string length restriction. */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_FILE_SYSTEM_FILE_CURSOR

 Members:
	szFileName
 		NULL terminated name of the file.
	ulGetMode
		Default:	cOCTVC1_OBJECT_CURSOR_ENUM_FIRST
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT8					szFileName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];
	tOCTVC1_OBJECT_CURSOR_ENUM	ulGetMode;

} tOCTVC1_MAIN_FILE_SYSTEM_FILE_CURSOR;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_FILE_OPEN_MODE_MASK : 	API command/response arguments file modes.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_FILE_OPEN_MODE_MASK					tOCT_UINT32

#define cOCTVC1_MAIN_FILE_OPEN_MODE_MASK_READ				0x1		
#define cOCTVC1_MAIN_FILE_OPEN_MODE_MASK_WRITE				0x2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_LOG_ENTRY

 Members:
	ulLogSeqNumber
	ulLogTimestamp
	ulLogReserved0
	ulLogReserved1
	achLogMsg
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulLogSeqNumber;
	tOCT_UINT32	ulLogTimestamp;
	tOCT_UINT32	ulLogReserved0;
	tOCT_UINT32	ulLogReserved1;
	tOCT_UINT8	achLogMsg[48];

} tOCTVC1_MAIN_LOG_ENTRY;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OPUS_CORE_MASK : 	Octasic Opus Core Mask.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_OPUS_CORE_MASK							tOCT_UINT32

#define cOCTVC1_MAIN_OPUS_CORE_MASK_1						((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_2						((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_3						((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_4						((tOCT_UINT32)(1<<4) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_5						((tOCT_UINT32)(1<<5) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_6						((tOCT_UINT32)(1<<6) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_7						((tOCT_UINT32)(1<<7) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_8						((tOCT_UINT32)(1<<8) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_9						((tOCT_UINT32)(1<<9) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_10						((tOCT_UINT32)(1<<10) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_11						((tOCT_UINT32)(1<<11) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_12						((tOCT_UINT32)(1<<12) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_13						((tOCT_UINT32)(1<<13) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_14						((tOCT_UINT32)(1<<14) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_15						((tOCT_UINT32)(1<<15) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_16						((tOCT_UINT32)(1<<16) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_17						((tOCT_UINT32)(1<<17) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_18						((tOCT_UINT32)(1<<18) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_19						((tOCT_UINT32)(1<<19) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_20						((tOCT_UINT32)(1<<20) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_21						((tOCT_UINT32)(1<<21) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_22						((tOCT_UINT32)(1<<22) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_23						((tOCT_UINT32)(1<<23) )	
#define cOCTVC1_MAIN_OPUS_CORE_MASK_24						((tOCT_UINT32)(1<<24) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_OCT1010_CORE_MASK : 	OCT1010 Core Mask.
 	DEPRECATED as of OCTVOC-1.06.00-PR. Replaced by tOCTVC1_MAIN_OPUS_CORE_MASK.
 	Refer to the Main API document octvocas5001 for further information.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_OCT1010_CORE_MASK						tOCT_UINT32

#define cOCTVC1_MAIN_OCT1010_CORE_MASK_1					((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_2					((tOCT_UINT32)(1<<2) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_3					((tOCT_UINT32)(1<<3) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_4					((tOCT_UINT32)(1<<4) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_5					((tOCT_UINT32)(1<<5) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_6					((tOCT_UINT32)(1<<6) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_7					((tOCT_UINT32)(1<<7) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_8					((tOCT_UINT32)(1<<8) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_9					((tOCT_UINT32)(1<<9) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_10					((tOCT_UINT32)(1<<10) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_11					((tOCT_UINT32)(1<<11) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_12					((tOCT_UINT32)(1<<12) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_13					((tOCT_UINT32)(1<<13) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_14					((tOCT_UINT32)(1<<14) )	
#define cOCTVC1_MAIN_OCT1010_CORE_MASK_15					((tOCT_UINT32)(1<<15) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_TRACING_MODE_ENUM : 	Tracing mode.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TRACING_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_TRACING_MODE_ENUM_NORMAL				((tOCT_UINT32)(1<<0) )	
#define cOCTVC1_MAIN_TRACING_MODE_ENUM_WRAP					((tOCT_UINT32)(1<<1) )	
#define cOCTVC1_MAIN_TRACING_MODE_ENUM_AUTO_WRAP			((tOCT_UINT32)(1<<2) )	

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_TRACING_TYPE_ENUM : 	Tracing data type.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TRACING_TYPE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_TRACING_TYPE_ENUM_CONTROL_ONLY			0x1		
#define cOCTVC1_MAIN_TRACING_TYPE_ENUM_HEADER				0x2		
#define cOCTVC1_MAIN_TRACING_TYPE_ENUM_ALL					0x3		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_REDUNDANCY_SERVER_STATE_ENUM : 	Current state of redundancy server.
 	See tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_RSP.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_REDUNDANCY_SERVER_STATE_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_REDUNDANCY_SERVER_STATE_ENUM_STOPPED				0		
#define cOCTVC1_MAIN_REDUNDANCY_SERVER_STATE_ENUM_STARTED				1		
#define cOCTVC1_MAIN_REDUNDANCY_SERVER_STATE_ENUM_FAILOVER_EXECUTED		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM : 	Status of the failover. Invalid means no failover requested.
 	See tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_RSP.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM			tOCT_UINT32

#define cOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM_NONE		0		
#define cOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM_SUCCESS		1		
#define cOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM_ERROR		2		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_LOG_TRACE_STATE_ENUM : 	Log Trace state.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_LOG_TRACE_STATE_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_LOG_TRACE_STATE_ENUM_STOP				0		
#define cOCTVC1_MAIN_LOG_TRACE_STATE_ENUM_START				1		

#define cOCTVC1_MAIN_LOG_MAX_NUM_FILES						32		 	/* Maximum total number of log files that can be logged to */
#define cOCTVC1_MAIN_LOG_FILE_PREFIX_MAX_LENGTH				(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH-2)	 	/* Maximum length of the prefix of the log filename */

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_LOG_TRACE_STATS

 Members:
	ulCurrentFileSize
 		Size (in bytes) of the current log file.
	ulCurrentFileIndex
 		The index number of the current log file.
	ulFileOverwriteCnt
 		The number of times the log files were replaced/overwritten.
	ulNumFiles
 		Number of valid log files. Number of indexes in the array.
	abyFileIndexes
 		An array containing log file index numbers.
 		This sequence indicates the order that the log files
 		should be read in.
	szFileNamePrefix
 		Array of bytes containing the prefix of log file name.
 		The buffer name can be up to LOG_FILE_PREFIX_MAX_LENGTH characters long,
 		excluding the terminating NULL character.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulCurrentFileSize;
	tOCT_UINT32	ulCurrentFileIndex;
	tOCT_UINT32	ulFileOverwriteCnt;
	tOCT_UINT32	ulNumFiles;
	tOCT_UINT8	abyFileIndexes[cOCTVC1_MAIN_LOG_MAX_NUM_FILES];
	tOCT_UINT8	szFileNamePrefix[cOCTVC1_MAIN_LOG_FILE_PREFIX_MAX_LENGTH];

} tOCTVC1_MAIN_LOG_TRACE_STATS;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_LOG_TRACE_INFO

 Members:
	ulMaxFileSize
 		The maximum size (in bytes) of each file.
	ulMaxNumFiles
 		Maximum number of files there can be at once.
	szFileNamePrefix
 		Array of bytes containing the prefix of log file name.
 		The buffer name can be up to LOG_FILE_PREFIX_MAX_LENGTH characters long,
 		excluding the terminating NULL character.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32	ulMaxFileSize;
	tOCT_UINT32	ulMaxNumFiles;
	tOCT_UINT8	szFileNamePrefix[cOCTVC1_MAIN_LOG_FILE_PREFIX_MAX_LENGTH];

} tOCTVC1_MAIN_LOG_TRACE_INFO;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM : 	Process task state.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM				tOCT_UINT32

#define cOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM_INVALID		0		
#define cOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM_ERROR			1		
#define cOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM_IDLE			2		
#define cOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM_PENDING		3		
#define cOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM_RUNNING		4		
#define cOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM_WAIT_TIMER		5		

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_PROCESS_TASK_STATS

 Members:
	ulUserData
 		User data
	ulMaxExecTimeUs
 		Task's longest execution time (in microseconds)
	ulAvgExecTimeUs
 		Task's average execution time (in microseconds)
	ulLastExecTimeUs
 		Task's last execution time (in microseconds)
	ulMaxExecCacheMissCnt
 		Task's maximum cache miss in one execution
	ulLastExecCacheMissCnt
 		Task's last execution cache miss count
	ulExecCnt
 		Number of times the task has been executed
	ulDoneCnt
 		Number of times the task has been completed
	ulErrorCnt
 		Number of times the task returned an error
	State
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCT_UINT32								ulUserData;
	tOCT_UINT32								ulMaxExecTimeUs;
	tOCT_UINT32								ulAvgExecTimeUs;
	tOCT_UINT32								ulLastExecTimeUs;
	tOCT_UINT32								ulMaxExecCacheMissCnt;
	tOCT_UINT32								ulLastExecCacheMissCnt;
	tOCT_UINT32								ulExecCnt;
	tOCT_UINT32								ulDoneCnt;
	tOCT_UINT32								ulErrorCnt;
	tOCTVC1_MAIN_PROCESS_TASK_STATE_ENUM	State;

} tOCTVC1_MAIN_PROCESS_TASK_STATS;



/*-------------------------------------------------------------------------------------
 	MGW MAIN API constant definitions
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_MAX_VSPMGR_THREADS						cOCTVC1_MAIN_MAX_THREADS	 	/* Backward compatibility: Maximum number of VSP Mgr threads that can be started */
 																		/* by one command. */

/*-------------------------------------------------------------------------------------
 	TDM bus mode.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TDM_BUS_MODE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_TDM_BUS_MODE_ENUM_SLAVE				0		
#define cOCTVC1_MAIN_TDM_BUS_MODE_ENUM_MASTER				1		

/*-------------------------------------------------------------------------------------
 	TDM frame.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TDM_FRAME_ACTIVE_ENUM					tOCT_UINT32

#define cOCTVC1_MAIN_TDM_FRAME_ACTIVE_ENUM_LOW				0		
#define cOCTVC1_MAIN_TDM_FRAME_ACTIVE_ENUM_HIGH				1		

/*-------------------------------------------------------------------------------------
 	TDM sample.
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TDM_SAMPLE_ENUM						tOCT_UINT32

#define cOCTVC1_MAIN_TDM_SAMPLE_ENUM_AT_FALLING_EDGE		0		
#define cOCTVC1_MAIN_TDM_SAMPLE_ENUM_AT_RISING_EDGE			1		

/*-------------------------------------------------------------------------------------
 	TDM disabled frame:
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TDM_DISABLED_FRAME_SOURCE_ENUM				tOCT_UINT32

#define cOCTVC1_MAIN_TDM_DISABLED_FRAME_SOURCE_ENUM_INTERNAL	0		 	/* Generate frame internally. */
#define cOCTVC1_MAIN_TDM_DISABLED_FRAME_SOURCE_ENUM_EXTERNAL	1		 	/* Receive externally frame signal. */

/*-------------------------------------------------------------------------------------
 	TDM data resolution:
-------------------------------------------------------------------------------------*/
#define tOCTVC1_MAIN_TDM_DATA_RESOLUTION_ENUM							tOCT_UINT32

#define cOCTVC1_MAIN_TDM_DATA_RESOLUTION_ENUM_8_BITS_PER_SAMPLE			0		 	/* Each sample from the TDM is 8 bits. */
#define cOCTVC1_MAIN_TDM_DATA_RESOLUTION_ENUM_16_BITS_PER_SAMPLE		1		 	/* Each sample from the TDM is 16 bits. */
#define cOCTVC1_MAIN_TDM_DATA_RESOLUTION_ENUM_16_BITS_PER_SAMPLE_16KSS	2		 	/* Each sample from the TDM is 16 bits and there is 2 samples of the same channel */
 																					/* per 8khz frame. */


/*-------------------------------------------------------------------------------------
 	MGW MAIN API configuration default values.
-------------------------------------------------------------------------------------*/

/*-------------------------------------------------------------------------------------
 	TDM default values.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_DEFAULT_TDM_BUS_MODE					cOCTVC1_MAIN_TDM_BUS_MODE_ENUM_SLAVE	
#define cOCTVC1_MAIN_DEFAULT_TDM_FRAME_POLARITY				cOCTVC1_MAIN_TDM_FRAME_ACTIVE_ENUM_LOW	
#define cOCTVC1_MAIN_DEFAULT_TDM_FRAME_SAMPLING_MODE		cOCTVC1_MAIN_TDM_SAMPLE_ENUM_AT_RISING_EDGE	
#define cOCTVC1_MAIN_DEFAULT_TDM_DATA_SAMPLING_MODE			cOCTVC1_MAIN_TDM_SAMPLE_ENUM_AT_FALLING_EDGE	
#define cOCTVC1_MAIN_DEFAULT_TDM_NUM_STREAM					4		
#define cOCTVC1_MAIN_DEFAULT_TDM_BUS_SPEED					cOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM_8MHZ	
#define cOCTVC1_MAIN_DEFAULT_TDM_DISABLED_FRAME_SOURCE		cOCTVC1_MAIN_TDM_DISABLED_FRAME_SOURCE_ENUM_INTERNAL	
#define cOCTVC1_MAIN_DEFAULT_TDM_FROM_TSST_BUFFER_SIZE_MS	70		
#define cOCTVC1_MAIN_DEFAULT_TDM_TO_TSST_BUFFER_SIZE_MS		130		
#define cOCTVC1_MAIN_DEFAULT_TDM_TO_BIT_OFFSET				0		
#define cOCTVC1_MAIN_DEFAULT_TDM_FROM_BIT_OFFSET			0		
#define cOCTVC1_MAIN_DEFAULT_TDM_DRIVER_ENABLE				cOCT_TRUE	
#define cOCTVC1_MAIN_DEFAULT_TDM_OUTPUT_ENABLE				cOCT_TRUE	
#define cOCTVC1_MAIN_DEFAULT_TDM_DATA_RESOLUTION			cOCTVC1_MAIN_TDM_DATA_RESOLUTION_ENUM_8_BITS_PER_SAMPLE	

/*-------------------------------------------------------------------------------------
 	Generic default values.
-------------------------------------------------------------------------------------*/
#define cOCTVC1_MAIN_DEFAULT_SCHED_VSP_ENABLE				cOCT_TRUE	
#define cOCTVC1_MAIN_DEFAULT_ADAPTIVE_FILTER_ENABLE			cOCT_FALSE	

#define cOCTVC1_MAIN_INVALID_TSST							0xFFFFFFFF	 	/* MAIN API Invalid TSST definition. */



/*****************************  METHODS  *************************************/
/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEBUG_FORWARD_CLOSE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hForward
 		Debug Forward Object Handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hForward;

} tOCTVC1_MAIN_MSG_DEBUG_FORWARD_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEBUG_FORWARD_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hForward
 		Debug Forward Object Handle
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hForward;

} tOCTVC1_MAIN_MSG_DEBUG_FORWARD_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEBUG_FORWARD_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_MAIN_MSG_DEBUG_FORWARD_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEBUG_FORWARD_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_CURSOR_HANDLE_GET	ObjectGet;

} tOCTVC1_MAIN_MSG_DEBUG_FORWARD_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_RESET_CMD
 		NOTE: This command is only valid as of OCTVOC-1.06.00-PR. Be aware that older
 		versions will return an error (invalid command ID) when this command is
 		received.
 		Older versions (pre OCTVOC-1.06.00-PR) must be reset using the
 		cOCTVC1_MAIN_MSG_OCT1010_RESET_CID command.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_DEVICE_RESET_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_RESET_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_DEVICE_RESET_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_DEVICE_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulDeviceType
 		Octasic Device type
	abyDeviceInfo
	abyUserInfo
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTDEV_DEVICES_TYPE_ENUM	ulDeviceType;
	tOCT_UINT8					abyDeviceInfo[cOCTVC1_MAIN_DEVICE_MAX_INFO_BYTE_SIZE];
	tOCT_UINT8					abyUserInfo[cOCTVC1_MAIN_USER_MAX_INFO_BYTE_SIZE];

} tOCTVC1_MAIN_MSG_DEVICE_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aCoreStatus
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_MAIN_OPUS_CORE_STATUS	aCoreStatus[cOCTVC1_MAIN_MAX_CORE_NUMBER];

} tOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aCoreInfo
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_MAIN_OPUS_CORE_INFO	aCoreInfo[cOCTVC1_MAIN_MAX_CORE_NUMBER];

} tOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_CMD
 		This command starts the redundancy server within the Vocallo MGW. It transforms
 		an active MGW to a backup MGW (by default, a MGW boots in active mode).
 		Multiple redundant MGWs can be added to and removed from this server.
 		Note that once a redundancy server is started, all resources necessary for
 		VSPMP VOC, VPSMP VID, NET and CPP are disabled and reused for redundancy.
 		Hence, all commands from these APIs are ignored if transmitted directly to the
 		server.

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxNumServerMgw
		Range:		[1..]
		Default:	2
 		Number of redundant MGWs supported by this server.
 		Cannot be higher then the ulMaxNumSystemMgw returned by
 		cOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_CID.
	ulForceApiResourceCleanUpFlag
		Default:	cOCT_FALSE
 		If set to cOCT_TRUE, will force the execution of a
 		cOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CID on the active MGW, with the
 		ulMainBufferFlag, ulVspMpPlaylistFlag, ulVspMpUserToneFlag,
 		ulMainDebugForwardFlag and ulCppForwardObjFlag flags set to cOCT_FALSE.
 		If set to cOCT_FALSE, the cOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_CID will
 		fail if there are any opened object on the acitve MGW, except for
 		ulMainNumBufferOpened, ulVspMpNumPlaylistOpened, ulVspMpNumUserToneOpened or
 		ulCppNumForwardObjOpened from the cOCTVC1_MAIN_MSG_MODULE_GET_API_RESOURCE_CID.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulMaxNumServerMgw;
	tOCT_BOOL32			ulForceApiResourceCleanUpFlag;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_STOP_CMD
 		This command stops the redundancy server within the backup Vocallo MGW.
 		Note: this command will remove all redundant MGWs in the redundancy server.
 		Once the redundancy server stopped, all resources necessary for VSPMP VOC,
 		VPSMP VID, NET and CPP are re-enabled.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_STOP_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_STOP_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_STOP_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_CMD
 		This command retrieves the current redundancy server configuration parameters.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxNumSystemMgw
 		Maximum number of redundant MGW supported by this system.
 		This indicates the maximum value of the ulServerMaxMgwCnt in the
 		cOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_CID.
	ulMaxNumServerMgw
 		Maximum number of redundant MGW supported by this server.
 		Value of the ulServerMaxMgwCnt used the
 		cOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_START_CID, 0 if the redundancy server is not
 		started.
	ulMgwCnt
 		Current number of redundant MGW added in this server, 0 if the redundancy
 		server is not started.
	State
 		Current state of redundancy server.
	hFailoverMgw
 		Redundant MGW identifier used for failover.
 		Set to cOCTVC1_HANDLE_INVALID if no failover performed.
 		In other words, set to cOCTVC1_HANDLE_INVALID when FailoverStatus is INVALID
	FailoverStatus
 		Status of the failover. Invalid means no failover requested.
	ulFailoverReturnCode
 		First cOCTVC1_RC that occured while executing the failover.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER										Header;
	tOCT_UINT32												ulMaxNumSystemMgw;
	tOCT_UINT32												ulMaxNumServerMgw;
	tOCT_UINT32												ulMgwCnt;
	tOCTVC1_MAIN_REDUNDANCY_SERVER_STATE_ENUM				State;
	tOCTVC1_HANDLE_OBJECT									hFailoverMgw;
	tOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM	FailoverStatus;
	tOCT_UINT32												ulFailoverReturnCode;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_ADD_MGW_CMD
 		This command adds a redundant MGW to the server.
 		The response returns hMgw, the identifier for the redundant MGW. This
 		identifier corresponds to the Destination FIFO Identifier described in the the
 		Vocallo API Messaging Interface [2].
 		In the Vocallo Packets Transport API Library [9] implementation, the
 		Destination FIFO Identifier corresponds to the
 		tOCTVC1_PKT_API_SESS_OPEN_PARMS.ulControlProcessFifoId.
 		Every API command transmitted to the redundant MGW must have its Destination
 		FIFO Identifier set to the value of hMgw returned in the response.

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
		Default:	cOCTVC1_HANDLE_INVALID
 		Redundant MGW identifier and control FIFO identifier (ulControlProcessFifoId in
 		the tOCTVC1_PKT_API_SESS_OPEN_PARMS) used to reach the redundancy API session.
 		To allocate an auto-assigned Redundant MGW identifier, set this field to
 		cOCTVC1_HANDLE_INVALID.
 		To force an Redundant MGW identifier, set this field to an unused value between
 		1 and ulServerMaxMgwCnt inclusively.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_ADD_MGW_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_ADD_MGW_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
 		Redundant MGW identifier and control FIFO identifier (ulControlProcessFifoId)
 		used to reach the redundant MGW.
 		An API command must be sent to this FIFO ID in order to affect the redundant
 		MGW maintained by this session.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_ADD_MGW_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_REMOVE_MGW_CMD
 		This command removes a redundant MGW. The redundant MGW’s resources are freed.

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
		Default:	cOCTVC1_HANDLE_INVALID
 		Redundant MGW identifier and control FIFO identifier used to reach the
 		redundant MGW.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_REMOVE_MGW_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_REMOVE_MGW_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
 		Redundant MGW identifier and control FIFO identifier used to reach the
 		redundant MGW.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_REMOVE_MGW_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_LIST_MGW_CMD
 		This command returns the list of added redundant MGWs.

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_LIST_MGW_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_LIST_MGW_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
	ObjectList
 		Object List structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_OBJECT_GET		ObjectList;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_LIST_MGW_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_MGW_CMD
 		This command retrieves the redundant MGW configuration parameters.

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
 		Redundant MGW identifier and control FIFO identifier used to reach the
 		redundant MGW.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_MGW_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_MGW_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
 		Redundant MGW identifier and control FIFO identifier used to reach the
 		redundant MGW.
	FailoverStatus
 		Status of the failover for Redundant MGW. Invalid means no failover requested.
	ulFailoverReturnCode
 		First cOCTVC1_RC that occured while executing the failover.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER										Header;
	tOCTVC1_HANDLE_OBJECT									hMgw;
	tOCTVC1_MAIN_REDUNDANCY_SERVER_FAILOVER_MGW_STATUS_ENUM	FailoverStatus;
	tOCT_UINT32												ulFailoverReturnCode;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_INFO_MGW_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_OPEN_CMD

 Members:
	Header
 		OCTVC1 Message Header
	szFileName
 		Null-Terminated file name string.
	ulAccessMode
		Default:	cOCTVC1_MAIN_FILE_OPEN_MODE_MASK_READ
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCT_UINT8							szFileName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];
	tOCTVC1_MAIN_FILE_OPEN_MODE_MASK	ulAccessMode;

} tOCTVC1_MAIN_MSG_FILE_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hFile
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hFile;

} tOCTVC1_MAIN_MSG_FILE_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_CLOSE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hFile
		Default:	cOCTVC1_HANDLE_INVALID
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hFile;

} tOCTVC1_MAIN_MSG_FILE_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_FILE_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_SYSTEM_DELETE_FILE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	szFileName
 		Null-Terminated file name string.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT8			szFileName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];

} tOCTVC1_MAIN_MSG_FILE_SYSTEM_DELETE_FILE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_SYSTEM_DELETE_FILE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	szFileName
 		Null-Terminated file name string.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT8			szFileName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];

} tOCTVC1_MAIN_MSG_FILE_SYSTEM_DELETE_FILE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_WRITE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hFile
		Default:	cOCTVC1_HANDLE_INVALID
	ulNumByteToWrite
		Default:	1
	abyData
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hFile;
	tOCT_UINT32				ulNumByteToWrite;
	tOCT_UINT8				abyData[cOCTVC1_MAIN_FILE_MAX_DATA_BYTE_SIZE];

} tOCTVC1_MAIN_MSG_FILE_WRITE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_WRITE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulNumByteWritten
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulNumByteWritten;

} tOCTVC1_MAIN_MSG_FILE_WRITE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_READ_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hFile
		Default:	cOCTVC1_HANDLE_INVALID
	ulMaxNumByteToRead
		Default:	cOCTVC1_MAIN_FILE_MAX_DATA_BYTE_SIZE
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hFile;
	tOCT_UINT32				ulMaxNumByteToRead;

} tOCTVC1_MAIN_MSG_FILE_READ_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_READ_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulNumByteRead
	abyData
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulNumByteRead;
	tOCT_UINT8			abyData[cOCTVC1_MAIN_FILE_MAX_DATA_BYTE_SIZE];

} tOCTVC1_MAIN_MSG_FILE_READ_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hFile
		Default:	cOCTVC1_HANDLE_INVALID
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hFile;

} tOCTVC1_MAIN_MSG_FILE_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hFile
	szFileName
 		Null-Terminated file name string.
	ulAccessMode
	ulMinAlignBytes
 		Indicates the minimum write size used for proper alignment (in bytes)
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_HANDLE_OBJECT				hFile;
	tOCT_UINT8							szFileName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];
	tOCTVC1_MAIN_FILE_OPEN_MODE_MASK	ulAccessMode;
	tOCT_UINT32							ulMinAlignBytes;

} tOCTVC1_MAIN_MSG_FILE_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_LIST_CMD
 		List the cmd that are monitored

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;

} tOCTVC1_MAIN_MSG_FILE_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_LIST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
	ObjectList
 		Object List structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_OBJECT_GET		ObjectList;

} tOCTVC1_MAIN_MSG_FILE_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxFileEntry
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulMaxFileEntry;

} tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_MAIN_FILE_SYSTEM_FILE_CURSOR	ObjectGet;

} tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
	ulAccessMode
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_MAIN_FILE_SYSTEM_FILE_CURSOR	ObjectGet;
	tOCTVC1_MAIN_FILE_OPEN_MODE_MASK		ulAccessMode;

} tOCTVC1_MAIN_MSG_FILE_SYSTEM_INFO_FILE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_READ_ENTRY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulGetNewestFlag
		Default:	cOCT_TRUE
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulGetNewestFlag;

} tOCTVC1_MAIN_MSG_LOG_READ_ENTRY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_READ_ENTRY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulNumLogEntry
	aLogEntry
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCT_UINT32				ulNumLogEntry;
	tOCTVC1_MAIN_LOG_ENTRY	aLogEntry[5];

} tOCTVC1_MAIN_MSG_LOG_READ_ENTRY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_ERASE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_ERASE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_ERASE_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_ERASE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LICENSING_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_MAIN_LICENSING_CURSOR	ObjectGet;

} tOCTVC1_MAIN_MSG_LICENSING_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LICENSING_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectGet
 		Generic object get structure.
	ulFeatureType
	ulManagedFlag
 		Whether the feature is managed by the licensing module or not. If set to
 		cOCT_TRUE,
 		the licensing module is responsible for enforcing the specified feature usage.
 		If set to cOCT_FALSE, the process(es) using the feature is responsible for
 		implementing
 		its own enforcement.
	ulLicenseValue
 		Interpretation depends on feature type specified in ulFeatureType parameter:
 		FLAG: 0 or 1, whether the feature is allowed or not.
 		COUNT: Maximum number of times the feature can be used.
 		MIN: Absolute minimum value allowed for this feature.
 		MAX: Absolute maximum value allowed for this feature.
	ulCurrentCount
 		If feature is of type "COUNT" and is "MANAGED" by the licensing server
 		(parameter fManaged
 		set to cOCT_TRUE), this value will indicate the current usage of the feature.
 		Otherwise
 		this field will be set to 0.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER								Header;
	tOCTVC1_MAIN_LICENSING_CURSOR					ObjectGet;
	tOCTVC1_MAIN_API_LICENSING_FEATURE_TYPE_ENUM	ulFeatureType;
	tOCT_BOOL32										ulManagedFlag;
	tOCT_UINT32										ulLicenseValue;
	tOCT_UINT32										ulCurrentCount;

} tOCTVC1_MAIN_MSG_LICENSING_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_RESET_CMD
 		DEPRECATED as of OCTVOC-1.06.00-PR. Replaced by
 		cOCTVC1_MAIN_MSG_DEVICE_RESET_CID. Refer to the Main API document octvocas5001
 		for further information.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_OCT1010_RESET_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_RESET_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_OCT1010_RESET_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_OCT1010_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulOCT1010VersionId
	szOCT1010Version
	ulSerialNumber
	ulProjectNumber
	aOCT1010MacAddress
	ulOCT1010IDVersionId
	szOCT1010IDVersion
	ulTdmNumStream
	ulTdmStreamFrequency
	aMacAddress
	aulUserInfo
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCT_UINT32							ulOCT1010VersionId;
	tOCT_UINT8							szOCT1010Version[24];
	tOCT_UINT32							ulSerialNumber;
	tOCT_UINT32							ulProjectNumber;
	tOCTVC1_MAC_ADDRESS					aOCT1010MacAddress[cOCTVC1_MAIN_OCT1010_ETH_MAX_NUM_PORT];
	tOCT_UINT32							ulOCT1010IDVersionId;
	tOCT_UINT8							szOCT1010IDVersion[24];
	tOCT_UINT32							ulTdmNumStream;
	tOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM	ulTdmStreamFrequency;
	tOCTVC1_MAC_ADDRESS					aMacAddress[cOCTVC1_MAIN_ETH_MAX_NUM_PORT];
	tOCT_UINT32							aulUserInfo[cOCTVC1_MAIN_USER_INFO_SIZE];/* NOSWAPMAC */

} tOCTVC1_MAIN_MSG_OCT1010_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_ETH_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulResetStatsFlag
		Default:	cOCT_FALSE
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulResetStatsFlag;

} tOCTVC1_MAIN_MSG_ETH_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_ETH_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aStats
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_MAIN_ETH_PORT_STATS	aStats[cOCTVC1_MAIN_ETH_MAX_NUM_PORT];

} tOCTVC1_MAIN_MSG_ETH_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aDynamic
	aStatic
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_MAIN_ETH_PORT_CONFIG_DYNAMIC	aDynamic[cOCTVC1_MAIN_ETH_MAX_NUM_PORT];
	tOCTVC1_MAIN_ETH_PORT_CONFIG_STATIC		aStatic[cOCTVC1_MAIN_ETH_MAX_NUM_PORT];

} tOCTVC1_MAIN_MSG_ETH_INFO_PORT_CONFIG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_ETH_MODIFY_PORT_CONFIG_CMD

 Members:
	Header
 		OCTVC1 Message Header
	aDynamic
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCTVC1_MAIN_ETH_PORT_CONFIG_DYNAMIC	aDynamic[cOCTVC1_MAIN_ETH_MAX_NUM_PORT];

} tOCTVC1_MAIN_MSG_ETH_MODIFY_PORT_CONFIG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_ETH_MODIFY_PORT_CONFIG_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_ETH_MODIFY_PORT_CONFIG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REGISTER_READ_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_REGISTER_READ_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REGISTER_READ_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulTdmTimestampReg
 		TDM Timestamp register.
	ulNanoSecondCounterReg
 		NanoSecond timer register.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulTdmTimestampReg;
	tOCT_UINT32			ulNanoSecondCounterReg;

} tOCTVC1_MAIN_MSG_REGISTER_READ_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_INFO_OCT1010ID_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_OCT1010_INFO_OCT1010ID_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_INFO_OCT1010ID_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulOct1010IdType
 		OCT1010ID type value.
	szOct1010IdType
 		OCT1010ID type, in string format ("octfxxx").
	ulTdmOutputEnableSupportFlag
 		Whether enabling and disabling the TDM output of the OCT1010ID is supported.
	ulTdmOutputEnableDeviceFlag
 		Whether the TDM output of the OCT1010ID is currently active.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulOct1010IdType;
	tOCT_UINT8			szOct1010IdType[16];
	tOCT_BOOL32			ulTdmOutputEnableSupportFlag;
	tOCT_BOOL32			ulTdmOutputEnableDeviceFlag;

} tOCTVC1_MAIN_MSG_OCT1010_INFO_OCT1010ID_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_CMD
 		DEPRECATED as of OCTVOC-1.06.00-PR. Replaced by
 		cOCTVC1_MAIN_MSG_DEVICE_STATUS_OPUS_CORE_CID. Refer to the Main API document
 		octvocas5001 for further information.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aCoreStatus
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_MAIN_OCT1010_CORE_STATUS	aCoreStatus[cOCTDEV_DEVICES_OCT1010_MAX_CORE_NUMBER];

} tOCTVC1_MAIN_MSG_OCT1010_STATUS_CORE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_CMD
 		DEPRECATED as of OCTVOC-1.06.00-PR. Replaced by
 		cOCTVC1_MAIN_MSG_DEVICE_INFO_OPUS_CORE_CID. Refer to the Main API document
 		octvocas5001 for further information.

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aCoreInfo
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_MAIN_OCT1010_CORE_INFO	aCoreInfo[cOCTDEV_DEVICES_OCT1010_MAX_CORE_NUMBER];

} tOCTVC1_MAIN_MSG_OCT1010_INFO_CORE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_MODIFY_BANK_CONFIG_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
	ulDirection
	ulTriStateHigh
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;
	tOCT_UINT32			ulDirection;
	tOCT_UINT32			ulTriStateHigh;

} tOCTVC1_MAIN_MSG_GPIO_MODIFY_BANK_CONFIG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_MODIFY_BANK_CONFIG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;

} tOCTVC1_MAIN_MSG_GPIO_MODIFY_BANK_CONFIG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_READ_BANK_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;

} tOCTVC1_MAIN_MSG_GPIO_READ_BANK_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_READ_BANK_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
	ulValue
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;
	tOCT_UINT32			ulValue;

} tOCTVC1_MAIN_MSG_GPIO_READ_BANK_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_WRITE_BANK_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
	ulValue
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;
	tOCT_UINT32			ulValue;

} tOCTVC1_MAIN_MSG_GPIO_WRITE_BANK_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_WRITE_BANK_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;

} tOCTVC1_MAIN_MSG_GPIO_WRITE_BANK_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_SPI_ACCESS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulChipSelectPin
		Default:	0x00000000
	ulClockPin
		Default:	0x00000000
	ulDataOutPin
		Default:	0x00000000
	ulDataInPin
		Default:	0x00000000
	ulDivider
		Default:	0x3E
	ulSlaveSelectId
		Default:	0
	ulClockFrequency
		Default:	1000000
	ulClockPolarity
		Default:	cOCTVC1_MAIN_SPI_CLOCK_POLARITY_ENUM_HIGH
	ulClockPhase
		Default:	cOCTVC1_MAIN_SPI_CLOCK_PHASE_ENUM_CLOCK_TRANSITION
	ulReadByteCnt
		Default:	0
	ulWriteByteCnt
		Default:	0
	aulWriteData
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER						Header;
	tOCT_UINT32								ulChipSelectPin;
	tOCT_UINT32								ulClockPin;
	tOCT_UINT32								ulDataOutPin;
	tOCT_UINT32								ulDataInPin;
	tOCT_UINT32								ulDivider;
	tOCT_UINT32								ulSlaveSelectId;
	tOCT_UINT32								ulClockFrequency;
	tOCTVC1_MAIN_SPI_CLOCK_POLARITY_ENUM	ulClockPolarity;
	tOCTVC1_MAIN_SPI_CLOCK_PHASE_ENUM		ulClockPhase;
	tOCT_UINT32								ulReadByteCnt;
	tOCT_UINT32								ulWriteByteCnt;
	tOCT_UINT32								aulWriteData[cOCTVC1_MAIN_SPI_ACCESS_TRANSFER_MAX_LENGTH];

} tOCTVC1_MAIN_MSG_SPI_ACCESS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_SPI_ACCESS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aulReadData
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			aulReadData[cOCTVC1_MAIN_SPI_ACCESS_TRANSFER_MAX_LENGTH];

} tOCTVC1_MAIN_MSG_SPI_ACCESS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_LIST_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;

} tOCTVC1_MAIN_MSG_PROCESS_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_LIST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
	ObjectNameList
 		Object32 named list.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;
	tOCTVC1_LIST_NAME_OBJECT32_GET		ObjectNameList;

} tOCTVC1_MAIN_MSG_PROCESS_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
		Default:	cOCTVC1_HANDLE_INVALID
 		Process handle identifier. Typically retrieved using the
 		cOCTVC1_MAIN_MSG_DEVICE_INFO_CID command.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			hProcess;

} tOCTVC1_MAIN_MSG_PROCESS_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
	szName
 		Process Name.
	szProcessImageName
 		Process file name.
	ulType
 		Process Type.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCT_UINT32						hProcess;
	tOCT_UINT8						szName[(cOCTVC1_HANDLE_OBJECT32_NAME_MAX_LENGTH+1)];/* NOSWAPMAC */
	tOCT_UINT8						szProcessImageName[(cOCTVC1_MAIN_PROCESS_IMAGE_NAME_MAX_LENGTH+1)];/* NOSWAPMAC */
	tOCTVC1_MAIN_PROCESS_TYPE_ENUM	ulType;

} tOCTVC1_MAIN_MSG_PROCESS_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MDIO_READ_PHY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulPhyAddress
	ulRegisterAddress
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulPhyAddress;
	tOCT_UINT32			ulRegisterAddress;

} tOCTVC1_MAIN_MSG_MDIO_READ_PHY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MDIO_READ_PHY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulPhyAddress
	ulReadData
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulPhyAddress;
	tOCT_UINT32			ulReadData;

} tOCTVC1_MAIN_MSG_MDIO_READ_PHY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MDIO_WRITE_PHY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulPhyAddress
	ulRegisterAddress
	ulWriteData
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulPhyAddress;
	tOCT_UINT32			ulRegisterAddress;
	tOCT_UINT32			ulWriteData;

} tOCTVC1_MAIN_MSG_MDIO_WRITE_PHY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MDIO_WRITE_PHY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulPhyAddress
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulPhyAddress;

} tOCTVC1_MAIN_MSG_MDIO_WRITE_PHY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulEventMask
	ulUserEventId
	hEventDestObj
 		Destination Object handle
	ulEventDestObjPort
 		Destination packet port to bind.
	ulEventDestObjFifoId
 		Destination object FIFO ID.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_MAIN_EVT_MASK	ulEventMask;
	tOCT_UINT32				ulUserEventId;
	tOCTVC1_HANDLE			hEventDestObj;
	tOCT_UINT32				ulEventDestObjPort;
	tOCT_UINT32				ulEventDestObjFifoId;

} tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_MODIFY_EVT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_MONITOR_BANK_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
	ulMonitor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;
	tOCT_UINT32			ulMonitor;

} tOCTVC1_MAIN_MSG_GPIO_MONITOR_BANK_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_GPIO_MONITOR_BANK_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulBank
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulBank;

} tOCTVC1_MAIN_MSG_GPIO_MONITOR_BANK_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	aulPhyAddress
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			aulPhyAddress[2];

} tOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	aulPhyAddress
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			aulPhyAddress[2];

} tOCTVC1_MAIN_MSG_MDIO_MONITOR_PHY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_MONITOR_CPU_USAGE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
		Default:	1
	ulAlarmThresholdHighPercent
	ulAlarmThresholdLowPercent
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			hProcess;
	tOCT_UINT32			ulAlarmThresholdHighPercent;
	tOCT_UINT32			ulAlarmThresholdLowPercent;

} tOCTVC1_MAIN_MSG_PROCESS_MONITOR_CPU_USAGE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_MONITOR_CPU_USAGE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
	ulProcessImageType
 		Process Type identifier. Value INVALID means no process running on this core.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCT_UINT32						hProcess;
	tOCTVC1_MAIN_PROCESS_TYPE_ENUM	ulProcessImageType;

} tOCTVC1_MAIN_MSG_PROCESS_MONITOR_CPU_USAGE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
		Default:	1
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			hProcess;

} tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
	ulProcessImageType
 		Process Type identifier. Value INVALID means no process running on this core.
	ulAlarmThresholdHighPercent
 		Current threshold value configured to monitor High increasing CPU usage.
	ulAlarmThresholdLowPercent
 		Current threshold value configured to monitor Low decreasing CPU usage.
	ulProcessCpuUsagePercent
 		Current Process CPU usage value, expressed as a percentage.
	ulProcessCpuUsageMinPercent
 		Minimal Process CPU usage value, since last
 		cOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CID command.
	ulProcessCpuUsageMaxPercent
 		Minimal Process CPU usage value, since last
 		cOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_CID command.
	ulNumThread
 		Number of active threads, which also represents the number of cores allocated
 		to this process.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCT_UINT32						hProcess;
	tOCTVC1_MAIN_PROCESS_TYPE_ENUM	ulProcessImageType;
	tOCT_UINT32						ulAlarmThresholdHighPercent;
	tOCT_UINT32						ulAlarmThresholdLowPercent;
	tOCT_UINT32						ulProcessCpuUsagePercent;
	tOCT_UINT32						ulProcessCpuUsageMinPercent;
	tOCT_UINT32						ulProcessCpuUsageMaxPercent;
	tOCT_UINT32						ulNumThread;

} tOCTVC1_MAIN_MSG_PROCESS_INFO_CPU_USAGE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulFormat
		Default:	cOCTVC1_BUFFER_FORMAT_ENUM_UNKNOWN
 		Format of the content to be stored in the buffer.
	ulByteLength
		Range:		[..]
		Default:	8192
 		Size, in bytes, requested for the new buffer. Depending on the buffer format, a
 		different minimum length may be used.
	szBufferName
 		Array of bytes containing the name of the new buffer.
 		The buffer name can be up to cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH characters long,
 		excluding the terminating NULL character.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_BUFFER_FORMAT_ENUM	ulFormat;
	tOCT_UINT32					ulByteLength;
	tOCT_UINT8					szBufferName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];

} tOCTVC1_MAIN_MSG_BUFFER_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
	ulAllocatedByteLength
		Range:		[..]
 		Size, in bytes, allocated for the new buffer.
 		The size may have been rounded up in order to make sure it is a multiple of 16
 		bytes.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;
	tOCT_UINT32				ulAllocatedByteLength;

} tOCTVC1_MAIN_MSG_BUFFER_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_CMD

 Members:
	Header
 		OCTVC1 Message Header
	szBufferName
 		Array of bytes containing the name of the buffer.
 		The buffer name can be up to cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH characters long,
 		excluding the terminating NULL character.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT8			szBufferName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];

} tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
	ulFormat
 		Format of the content to be stored in the buffer.
	szBufferName
 		Array of bytes containing the name of the buffer.
 		The buffer name can be up to cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH characters long,
 		excluding the terminating NULL character.
	ulUsedByteLength
 		Size, in bytes, of the information containeds in the buffer.
	ulAllocatedByteLength
 		Size, in bytes, allocated for the buffer.
	ulDependencyCount
 		Number of resources currently using this buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_HANDLE_OBJECT		hBuffer;
	tOCTVC1_BUFFER_FORMAT_ENUM	ulFormat;
	tOCT_UINT8					szBufferName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];
	tOCT_UINT32					ulUsedByteLength;
	tOCT_UINT32					ulAllocatedByteLength;
	tOCT_UINT32					ulDependencyCount;

} tOCTVC1_MAIN_MSG_BUFFER_INFO_BY_NAME_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique Object Identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;

} tOCTVC1_MAIN_MSG_BUFFER_CLOSE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_CLOSE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;

} tOCTVC1_MAIN_MSG_BUFFER_CLOSE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_INFO_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique Object Identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;

} tOCTVC1_MAIN_MSG_BUFFER_INFO_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_INFO_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
	ulFormat
 		Format of the content to be stored in the buffer.
	szBufferName
 		Array of bytes containing the name of the buffer.
 		The buffer name can be up to cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH characters long,
 		excluding the terminating NULL character.
	ulUsedByteLength
 		Size, in bytes, of the information containeds in the buffer.
	ulAllocatedByteLength
 		Size, in bytes, allocated for the buffer.
	ulDependencyCount
 		Number of resources currently using this buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_HANDLE_OBJECT		hBuffer;
	tOCTVC1_BUFFER_FORMAT_ENUM	ulFormat;
	tOCT_UINT8					szBufferName[(cOCTVC1_MAIN_FILE_NAME_MAX_LENGTH+1)];
	tOCT_UINT32					ulUsedByteLength;
	tOCT_UINT32					ulAllocatedByteLength;
	tOCT_UINT32					ulDependencyCount;

} tOCTVC1_MAIN_MSG_BUFFER_INFO_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_LIST_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;

} tOCTVC1_MAIN_MSG_BUFFER_LIST_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_LIST_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ObjectCursor
 		Object cursor
	ObjectList
 		Object List structure.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_CURSOR_HANDLE_OBJECT_GET	ObjectCursor;
	tOCTVC1_LIST_HANDLE_OBJECT_GET		ObjectList;

} tOCTVC1_MAIN_MSG_BUFFER_LIST_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_MODIFY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique Object Identifier.
	ulFormat
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Format of the content to be stored in the buffer.
	ulUsedByteSize
		Default:	cOCTVC1_DO_NOT_MODIFY
 		Size, in bytes, of the information contained in the buffer.
 		Setting this parameter to zero resets the content of the buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_HANDLE_OBJECT		hBuffer;
	tOCTVC1_BUFFER_FORMAT_ENUM	ulFormat;
	tOCT_UINT32					ulUsedByteSize;

} tOCTVC1_MAIN_MSG_BUFFER_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;

} tOCTVC1_MAIN_MSG_BUFFER_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique Object Identifier.
	ulWriteByteLength
		Range:		[..]
		Default:	0
 		Number of bytes in abyWriteData to write to the buffer.
 		The length must be a multiple of 16 bytes.
	ulWriteByteOffset
		Range:		[..]
		Default:	0
 		Offset within the buffer where abyWriteData must be written.
 		The offset must be a multiple of 16 bytes.
	abyWriteData
 		Array of bytes containing the data to write to the buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;
	tOCT_UINT32				ulWriteByteLength;
	tOCT_UINT32				ulWriteByteOffset;
	tOCT_UINT8				abyWriteData[cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE];

} tOCTVC1_MAIN_MSG_BUFFER_WRITE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_WRITE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
	ulNumByteWritten
 		Number of bytes successfully written to the buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;
	tOCT_UINT32				ulNumByteWritten;

} tOCTVC1_MAIN_MSG_BUFFER_WRITE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_READ_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
		Default:	cOCTVC1_HANDLE_INVALID
 		Unique Object Identifier.
	ulMaxReadByteLength
		Range:		[..]
		Default:	cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE
 		Maximum number of bytes to read from the buffer.
 		The length must be a multiple of 16 bytes.
	ulReadByteOffset
		Range:		[..]
		Default:	0
 		Offset within the buffer where the first byte to read is located.
 		The offset must be a multiple of 16 bytes.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;
	tOCT_UINT32				ulMaxReadByteLength;
	tOCT_UINT32				ulReadByteOffset;

} tOCTVC1_MAIN_MSG_BUFFER_READ_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_BUFFER_READ_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hBuffer
 		Unique Object Identifier.
	ulDoneFlag
 		This flag indicates if the end of the buffer has been reached.
 		cOCT_TRUE: No more data can be read from the buffer, the end of the buffer has
 		been reached.
 		cOCT_FALSE: More data can be read from the buffer.
	ulNumByteRead
 		Number of bytes successfully read from the buffer.
	abyData
 		Array of bytes containing the data read from the buffer.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hBuffer;
	tOCT_BOOL32				ulDoneFlag;
	tOCT_UINT32				ulNumByteRead;
	tOCT_UINT8				abyData[cOCTVC1_MAIN_BUFFER_MAX_DATA_BYTE_SIZE];

} tOCTVC1_MAIN_MSG_BUFFER_READ_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulTracingMode
		Default:	cOCTVC1_MAIN_TRACING_MODE_ENUM_NORMAL
 		Tracing mode to use.
	ulTracingType
		Default:	cOCTVC1_MAIN_TRACING_TYPE_ENUM_ALL
 		Type of payload to trace.
	ulNumBuffer
		Default:	1
 		Number of buffer identifier provide for the tracing mechanism.
	aBufferId
 		Array of unique Object Identifier.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCTVC1_MAIN_TRACING_MODE_ENUM	ulTracingMode;
	tOCTVC1_MAIN_TRACING_TYPE_ENUM	ulTracingType;
	tOCT_UINT32						ulNumBuffer;
	tOCTVC1_HANDLE_OBJECT			aBufferId[cOCTVC1_MAIN_TRACING_START_MAX_NUM_BUFFER];

} tOCTVC1_MAIN_MSG_MODULE_START_TRACING_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_START_TRACING_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_START_TRACING_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_STOP_TRACING_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEBUG_FORWARD_OPEN_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hDestObj
 		Destination Object handle
	ulDestObjPort
 		Destination packet port to bind.
	ulDestObjFifoId
		Default:	cOCTVC1_FIFO_ID_INVALID
 		Destination object FIFO ID.
	DestMacAddress
 		Mac Address of the Vocallo port of the destination object
	SrcMacAddress
 		Mac Address of the Vocallo port of the source object, only effective if
 		the destination Mac Address is not equal to 0
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hDestObj;
	tOCT_UINT32			ulDestObjPort;
	tOCT_UINT32			ulDestObjFifoId;
	tOCTVC1_MAC_ADDRESS	DestMacAddress;
	tOCTVC1_MAC_ADDRESS	SrcMacAddress;

} tOCTVC1_MAIN_MSG_DEBUG_FORWARD_OPEN_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_DEBUG_FORWARD_OPEN_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hForward
 		Debug Forward Object Handle
	ulFifoId
 		Fifo ID used to reach the Debug Forward object.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCTVC1_HANDLE		hForward;
	tOCT_UINT32			ulFifoId;

} tOCTVC1_MAIN_MSG_DEBUG_FORWARD_OPEN_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulEventMask
	ulUserEventId
	hEventDestObj
 		Destination Object handle
	ulEventDestObjPort
 		Destination packet port to bind.
	ulEventDestObjFifoId
 		Destination object FIFO ID.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_MAIN_EVT_MASK	ulEventMask;
	tOCT_UINT32				ulUserEventId;
	tOCTVC1_HANDLE			hEventDestObj;
	tOCT_UINT32				ulEventDestObjPort;
	tOCT_UINT32				ulEventDestObjFifoId;

} tOCTVC1_MAIN_MSG_MODULE_INFO_EVT_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_EXECUTE_MGW_FAILOVER_CMD
 		This command initiates a failover on one of the redundant MGWs.
 		During a failover, MGW resource contexts and control FIFOs are destroyed.
 		The backup MGW sends an event once the failover is completed to inform the host
 		of the result of the failover. Once failover done, the backup MGW becomes an
 		active MGW.

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
		Default:	cOCTVC1_HANDLE_INVALID
 		Redundant MGW identifier and control FIFO identifier used to reach the
 		redundant MGW.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_EXECUTE_MGW_FAILOVER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_EXECUTE_MGW_FAILOVER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hMgw
		Default:	cOCTVC1_HANDLE_INVALID
 		Redundant MGW identifier and control FIFO identifier used to reach the
 		redundant MGW.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCTVC1_HANDLE_OBJECT	hMgw;

} tOCTVC1_MAIN_MSG_REDUNDANCY_SERVER_EXECUTE_MGW_FAILOVER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
		Default:	cOCTVC1_HANDLE_INVALID
 		Process handle identifier.
	ulResetProcessStatsFlag
 		Statistics counters will be reset to zero after the current values are returned.
	ulResetIpcStatsFlag
 		Statistics counters for all IPC ports will be reset to zero after the current
 		values are returned.
	ulResetTaskStatsFlag
 		Statistics counters for all tasks will be reset to zero after the current
 		values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			hProcess;
	tOCT_BOOL32			ulResetProcessStatsFlag;
	tOCT_BOOL32			ulResetIpcStatsFlag;
	tOCT_BOOL32			ulResetTaskStatsFlag;

} tOCTVC1_MAIN_MSG_PROCESS_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_PROCESS_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	hProcess
	State
 		Current process state.
	Error
 		Process Error
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER				Header;
	tOCT_UINT32						hProcess;
	tOCTVC1_MAIN_PROCESS_STATE_ENUM	State;
	tOCTVC1_MAIN_PROCESS_ERROR		Error;

} tOCTVC1_MAIN_MSG_PROCESS_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_RSP

 Members:
	Header
 		OCTVC1 Message Header
	szFirmwareVersion
	ulMainApiVersionId
	szMainApiVersion
	ulCppApiVersionId
	szCppApiVersion
	ulVspMpVocApiVersionId
	szVspMpVocApiVersion
	ulVspMpVidApiVersionId
	szVspMpVidApiVersion
	ulNetApiVersionId
	szNetApiVersion
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT8			szFirmwareVersion[40];
	tOCT_UINT32			ulMainApiVersionId;
	tOCT_UINT8			szMainApiVersion[40];
	tOCT_UINT32			ulCppApiVersionId;
	tOCT_UINT8			szCppApiVersion[40];
	tOCT_UINT32			ulVspMpVocApiVersionId;
	tOCT_UINT8			szVspMpVocApiVersion[40];
	tOCT_UINT32			ulVspMpVidApiVersionId;
	tOCT_UINT8			szVspMpVidApiVersion[40];
	tOCT_UINT32			ulNetApiVersionId;
	tOCT_UINT8			szNetApiVersion[40];

} tOCTVC1_MAIN_MSG_MODULE_GET_VERSION_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulMaxApiSession
	ulFifoPool0ByteSize
	ulFifoPool1ByteSize
	ulFifoPool2ByteSize
	ulMaxNumVspCore
	ulTdmBusMode
	ulTdmFramePolarity
	ulTdmFrameSamplingMode
	ulTdmDataSamplingMode
	ulTdmDataResolution
	ulTdmNumStream
	ulTdmStreamFrequency
	ulTdmNumTsst
	ulTdmFromTsstBufferSizeMs
	ulTdmToTsstBufferSizeMs
	ulTdmLoopbackFlag
	ulTdmDisabledFrameSrc
	ulTdmOutputEnableConfigFlag
	ulTdmTrauModeEnableFlag
	ulMaxNumBuffer
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER							Header;
	tOCT_UINT32									ulMaxApiSession;
	tOCT_UINT32									ulFifoPool0ByteSize;
	tOCT_UINT32									ulFifoPool1ByteSize;
	tOCT_UINT32									ulFifoPool2ByteSize;
	tOCT_UINT32									ulMaxNumVspCore;
	tOCTVC1_MAIN_TDM_BUS_MODE_ENUM				ulTdmBusMode;
	tOCTVC1_MAIN_TDM_FRAME_ACTIVE_ENUM			ulTdmFramePolarity;
	tOCTVC1_MAIN_TDM_SAMPLE_ENUM				ulTdmFrameSamplingMode;
	tOCTVC1_MAIN_TDM_SAMPLE_ENUM				ulTdmDataSamplingMode;
	tOCTVC1_MAIN_TDM_DATA_RESOLUTION_ENUM		ulTdmDataResolution;
	tOCT_UINT32									ulTdmNumStream;
	tOCTVC1_MAIN_TDM_STREAM_FREQ_ENUM			ulTdmStreamFrequency;
	tOCT_UINT32									ulTdmNumTsst;
	tOCT_UINT32									ulTdmFromTsstBufferSizeMs;
	tOCT_UINT32									ulTdmToTsstBufferSizeMs;
	tOCT_BOOL32									ulTdmLoopbackFlag;
	tOCTVC1_MAIN_TDM_DISABLED_FRAME_SOURCE_ENUM	ulTdmDisabledFrameSrc;
	tOCT_BOOL32									ulTdmOutputEnableConfigFlag;
	tOCT_BOOL32									ulTdmTrauModeEnableFlag;
	tOCT_UINT32									ulMaxNumBuffer;

} tOCTVC1_MAIN_MSG_MODULE_GET_SW_CONFIG_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulCppRxIpPortFlag
		Default:	cOCT_TRUE
	ulCppRxUdpPortFlag
		Default:	cOCT_TRUE
	ulCppRxTcpPortFlag
		Default:	cOCT_TRUE
	ulCppTxUdpCnctFlag
		Default:	cOCT_TRUE
	ulCppForwardObjFlag
		Default:	cOCT_TRUE
	ulMainBufferFlag
		Default:	cOCT_TRUE
	ulMainDebugForwardFlag
		Default:	cOCT_TRUE
	ulVspMpTermFlag
		Default:	cOCT_TRUE
	ulVspMpCasTermFlag
		Default:	cOCT_TRUE
	ulVspMpConfBridgeFlag
		Default:	cOCT_TRUE
	ulVspMpPlaylistFlag
		Default:	cOCT_TRUE
	ulVspMpUserToneFlag
		Default:	cOCT_TRUE
	ulVspMpProfileRestoreDefaultFlag
		Default:	cOCT_TRUE
	ulNetRtpSessionFlag
		Default:	cOCT_TRUE
	ulNetEthLinkFlag
		Default:	cOCT_TRUE
	ulNetEthLinkCacheEntryFlag
		Default:	cOCT_TRUE
	ulNetLocalHostFlag
		Default:	cOCT_TRUE
	ulVspMpGraphicFlag
		Default:	cOCT_TRUE
	ulVspMpVideoMixerFlag
		Default:	cOCT_TRUE
	ulVspMpTrauFramerFlag
		Default:	cOCT_TRUE
	ulVspMpHdlcTermFlag
		Default:	cOCT_TRUE
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulCppRxIpPortFlag;
	tOCT_BOOL32			ulCppRxUdpPortFlag;
	tOCT_BOOL32			ulCppRxTcpPortFlag;
	tOCT_BOOL32			ulCppTxUdpCnctFlag;
	tOCT_BOOL32			ulCppForwardObjFlag;
	tOCT_BOOL32			ulMainBufferFlag;
	tOCT_BOOL32			ulMainDebugForwardFlag;
	tOCT_BOOL32			ulVspMpTermFlag;
	tOCT_BOOL32			ulVspMpCasTermFlag;
	tOCT_BOOL32			ulVspMpConfBridgeFlag;
	tOCT_BOOL32			ulVspMpPlaylistFlag;
	tOCT_BOOL32			ulVspMpUserToneFlag;
	tOCT_BOOL32			ulVspMpProfileRestoreDefaultFlag;
	tOCT_BOOL32			ulNetRtpSessionFlag;
	tOCT_BOOL32			ulNetEthLinkFlag;
	tOCT_BOOL32			ulNetEthLinkCacheEntryFlag;
	tOCT_BOOL32			ulNetLocalHostFlag;
	tOCT_BOOL32			ulVspMpGraphicFlag;
	tOCT_BOOL32			ulVspMpVideoMixerFlag;
	tOCT_BOOL32			ulVspMpTrauFramerFlag;
	tOCT_BOOL32			ulVspMpHdlcTermFlag;

} tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulCppNumRxIpPortClosed
	ulCppNumRxUdpPortClosed
	ulCppNumRxTcpPortClosed
	ulCppNumTxUdpCnctClosed
	ulCppNumForwardObjClosed
	ulMainNumBufferClosed
	ulVspMpNumDspTermClosed
	ulVspMpNumCasTermClosed
	ulVspMpNumConfBridgeClosed
	ulVspMpNumPlaylistClosed
	ulVspMpNumUserToneClosed
	ulVspMpNumProfileDefaultsRestored
	ulNetNumRtpSessionClosed
	ulNetNumEthLinkDeleted
	ulNetNumEthLinkCacheEntryRemoved
	ulNetNumLocalHostDeleted
	ulVspMpNumVidRxTermClosed
	ulVspMpNumVidTxTermClosed
	ulVspMpNumVidGraphicClosed
	ulVspMpNumVidMixerClosed
	ulVspMpNumTrauFramerClosed
	ulVspMpNumHdlcRxTermClosed
	ulVspMpNumHdlcTxTermClosed
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulCppNumRxIpPortClosed;
	tOCT_UINT32			ulCppNumRxUdpPortClosed;
	tOCT_UINT32			ulCppNumRxTcpPortClosed;
	tOCT_UINT32			ulCppNumTxUdpCnctClosed;
	tOCT_UINT32			ulCppNumForwardObjClosed;
	tOCT_UINT32			ulMainNumBufferClosed;
	tOCT_UINT32			ulVspMpNumDspTermClosed;
	tOCT_UINT32			ulVspMpNumCasTermClosed;
	tOCT_UINT32			ulVspMpNumConfBridgeClosed;
	tOCT_UINT32			ulVspMpNumPlaylistClosed;
	tOCT_UINT32			ulVspMpNumUserToneClosed;
	tOCT_UINT32			ulVspMpNumProfileDefaultsRestored;
	tOCT_UINT32			ulNetNumRtpSessionClosed;
	tOCT_UINT32			ulNetNumEthLinkDeleted;
	tOCT_UINT32			ulNetNumEthLinkCacheEntryRemoved;
	tOCT_UINT32			ulNetNumLocalHostDeleted;
	tOCT_UINT32			ulVspMpNumVidRxTermClosed;
	tOCT_UINT32			ulVspMpNumVidTxTermClosed;
	tOCT_UINT32			ulVspMpNumVidGraphicClosed;
	tOCT_UINT32			ulVspMpNumVidMixerClosed;
	tOCT_UINT32			ulVspMpNumTrauFramerClosed;
	tOCT_UINT32			ulVspMpNumHdlcRxTermClosed;
	tOCT_UINT32			ulVspMpNumHdlcTxTermClosed;

} tOCTVC1_MAIN_MSG_MODULE_CLEANUP_API_RESOURCE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_GET_API_RESOURCE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_GET_API_RESOURCE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_GET_API_RESOURCE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulCppNumRxIpPortOpened
 		Number of Rx IP Ports currently opened.
	ulCppNumRxUdpPortOpened
 		Number of Rx UDP Ports currently opened (no RTP present).
	ulCppNumRxRtpPortOpened
 		Number of Rx UDP Ports currently opened (RTP present).
	ulCppNumRxTcpPortOpened
 		Number of Rx TCP Port currently opened.
	ulCppNumTxUdpCnctOpened
 		Number of Tx UDP Connections currently opened.
	ulCppNumForwardObjOpened
 		Number of Forward Objects currently opened.
	ulMainNumBufferOpened
 		Number of Buffers currently opened.
	ulVspMpNumVoiceTermOpened
 		Number of Voice Terminations currently opened.
	ulVspMpNumConfBridgeOpened
 		Number of Conference Bridges currently opened.
	ulVspMpNumActiveConfParticipant
 		Total number of participants currently connected to a Conference Bridge.
	ulVspMpNumCasTermOpened
 		Number of CAS Terminations currently opened.
	ulVspMpNumTrauFramer1Opened
 		Total number of TRAU framers currently opened.
	ulVspMpNumHdlcRxTermOpened
 		Total number of HDLC Rx terminations currently opened.
	ulVspMpNumHdlcTxTermOpened
 		Total number of HDLC Tx terminations currently opened.
	ulVspMpNumPlaylistOpened
 		Number of playlists currently opened.
	ulVspMpNumUserToneOpened
 		Number of user tones currently opened.
	ulNetNumRtpSessionOpened
 		Number of RTP Sessions currently opened.
	ulNetNumActiveRtpSessionMember
 		Number of currently active RTP Session Members.
	ulNetNumEthLinkOpened
 		Number of Ethernet Links currently opened.
	ulNetNumActiveEthLinkCacheEntry
 		Number of currently active Ethernet Link cache entries.
	ulNetNumLocalHostOpened
 		Number of Local Hosts currently opened.
	ulVspMpNumVidRxTermOpened
 		Number of Video Rx Terminations currently opened.
	ulVspMpNumVidTxTermOpened
 		Number of Video Tx Terminations currently opened.
	ulVspMpNumVidGraphicOpened
 		Number of Video Graphic Objects currently opened.
	ulVspMpNumVidMixerOpened
 		Number of Video Mixer Objects currently opened.
	ulVspMpNumVidQcifRxTermOpened
 		Number of Qcif Rx Terminations currently opened.
	ulVspMpNumVidQcifTxTermOpened
 		Number of Qcif Tx Terminations currently opened.
	ulVspMpNumVidQcifResizeUsed
 		Number of Qcif effects currently opened.
	ulVspMpNumVidQcifMixerOpened
 		Number of Qcif Video Mixer Objects currently opened.
	ulVspMpNumVidQcifVideoBufferUsed
 		Number of video Qcif video buffers currently in used.
	ulVspMpNumVidCifRxTermOpened
 		Number of video Cif Rx Terminations currently opened.
	ulVspMpNumVidCifTxTermOpened
 		Number of video Cif Tx Terminations currently opened.
	ulVspMpNumVidCifResizeUsed
 		Number of Cif effects currently opened.
	ulVspMpNumVidCifMixerOpened
 		Number of Cif Video Mixer Objects currently opened.
	ulVspMpNumVidCifVideoBufferUsed
 		Number of video Cif video buffers currently in used.
	ulVspMpNumVidSdRxTermOpened
 		Number of SD Rx Terminations currently opened.
	ulVspMpNumVidSdTxTermOpened
 		Number of SD Rx Terminations currently opened.
	ulVspMpNumVidSdResizeUsed
 		Number of SD effects currently opened.
	ulVspMpNumVidSdMixerOpened
 		Number of SD Video Mixer Objects currently opened.
	ulVspMpNumVidSdVideoBufferUsed
 		Number of video SD video buffers currently in used.
	ulVspMpNumVid720pRxTermOpened
 		Number of 720p Rx Terminations currently opened.
	ulVspMpNumVid720pTxTermOpened
 		Number of 720p Tx Terminations currently opened.
	ulVspMpNumVid720pResizeUsed
 		Number of 720P effects currently opened.
	ulVspMpNumVid720pMixerOpened
 		Number of 720p Video Mixer Objects currently opened.
	ulVspMpNumVid720pVideoBufferUsed
 		Number of video 720P video buffers currently in used.
	ulVspMpNumVid1080pRxTermOpened
 		Number of 1080p Rx Terminations currently opened.
	ulVspMpNumVid1080pTxTermOpened
 		Number of 1080p Tx Terminations currently opened.
	ulVspMpNumVid1080pResizeUsed
 		Number of 1080P effects currently opened.
	ulVspMpNumVid1080pMixerOpened
 		Number of 1080p Video Mixer Objects currently opened.
	ulVspMpNumVid1080pVideoBufferUsed
 		Number of video 1080P video buffers currently in used.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulCppNumRxIpPortOpened;
	tOCT_UINT32			ulCppNumRxUdpPortOpened;
	tOCT_UINT32			ulCppNumRxRtpPortOpened;
	tOCT_UINT32			ulCppNumRxTcpPortOpened;
	tOCT_UINT32			ulCppNumTxUdpCnctOpened;
	tOCT_UINT32			ulCppNumForwardObjOpened;
	tOCT_UINT32			ulMainNumBufferOpened;
	tOCT_UINT32			ulVspMpNumVoiceTermOpened;
	tOCT_UINT32			ulVspMpNumConfBridgeOpened;
	tOCT_UINT32			ulVspMpNumActiveConfParticipant;
	tOCT_UINT32			ulVspMpNumCasTermOpened;
	tOCT_UINT32			ulVspMpNumTrauFramer1Opened;
	tOCT_UINT32			ulVspMpNumHdlcRxTermOpened;
	tOCT_UINT32			ulVspMpNumHdlcTxTermOpened;
	tOCT_UINT32			ulVspMpNumPlaylistOpened;
	tOCT_UINT32			ulVspMpNumUserToneOpened;
	tOCT_UINT32			ulNetNumRtpSessionOpened;
	tOCT_UINT32			ulNetNumActiveRtpSessionMember;
	tOCT_UINT32			ulNetNumEthLinkOpened;
	tOCT_UINT32			ulNetNumActiveEthLinkCacheEntry;
	tOCT_UINT32			ulNetNumLocalHostOpened;
	tOCT_UINT32			ulVspMpNumVidRxTermOpened;
	tOCT_UINT32			ulVspMpNumVidTxTermOpened;
	tOCT_UINT32			ulVspMpNumVidGraphicOpened;
	tOCT_UINT32			ulVspMpNumVidMixerOpened;
	tOCT_UINT32			ulVspMpNumVidQcifRxTermOpened;
	tOCT_UINT32			ulVspMpNumVidQcifTxTermOpened;
	tOCT_UINT32			ulVspMpNumVidQcifResizeUsed;
	tOCT_UINT32			ulVspMpNumVidQcifMixerOpened;
	tOCT_UINT32			ulVspMpNumVidQcifVideoBufferUsed;
	tOCT_UINT32			ulVspMpNumVidCifRxTermOpened;
	tOCT_UINT32			ulVspMpNumVidCifTxTermOpened;
	tOCT_UINT32			ulVspMpNumVidCifResizeUsed;
	tOCT_UINT32			ulVspMpNumVidCifMixerOpened;
	tOCT_UINT32			ulVspMpNumVidCifVideoBufferUsed;
	tOCT_UINT32			ulVspMpNumVidSdRxTermOpened;
	tOCT_UINT32			ulVspMpNumVidSdTxTermOpened;
	tOCT_UINT32			ulVspMpNumVidSdResizeUsed;
	tOCT_UINT32			ulVspMpNumVidSdMixerOpened;
	tOCT_UINT32			ulVspMpNumVidSdVideoBufferUsed;
	tOCT_UINT32			ulVspMpNumVid720pRxTermOpened;
	tOCT_UINT32			ulVspMpNumVid720pTxTermOpened;
	tOCT_UINT32			ulVspMpNumVid720pResizeUsed;
	tOCT_UINT32			ulVspMpNumVid720pMixerOpened;
	tOCT_UINT32			ulVspMpNumVid720pVideoBufferUsed;
	tOCT_UINT32			ulVspMpNumVid1080pRxTermOpened;
	tOCT_UINT32			ulVspMpNumVid1080pTxTermOpened;
	tOCT_UINT32			ulVspMpNumVid1080pResizeUsed;
	tOCT_UINT32			ulVspMpNumVid1080pMixerOpened;
	tOCT_UINT32			ulVspMpNumVid1080pVideoBufferUsed;

} tOCTVC1_MAIN_MSG_MODULE_GET_API_RESOURCE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_CMD

 Members:
	Header
 		OCTVC1 Message Header
	hVspMgrProcess
		Default:	1
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			hVspMgrProcess;

} tOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulNumActiveCore
 		The number of active cores currently running the VSP Manager process
	ulRegisteredMsPerSecond
 		Millisecond per second registered to the Scheduler for objects associated to
 		this VSP Manager process
	ulDataPktCnt
 		The number of data packets received by the scheduler
	ulCtrlCmdCnt
 		The number of control commands received by the scheduler
	ulDataPktLostCnt
 		The number of data packets not processed by the scheduler due to a FIFO overflow
	ulCtrlCmdLostCnt
 		The number of control commands not processed by the scheduler due to a FIFO
 		overflow
	ulTimeoutCoreMask
 		Bit field indicating which activated core IDs are in timeout
	ulSchedulerCoreUsagePercent
 		Current scheduler process core usage, expressed as a percentage
	ulMipsProtectionCnt
 		The number of MIPS protection requested per scheduler
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCT_UINT32					ulNumActiveCore;
	tOCT_UINT32					ulRegisteredMsPerSecond;
	tOCT_UINT32					ulDataPktCnt;
	tOCT_UINT32					ulCtrlCmdCnt;
	tOCT_UINT32					ulDataPktLostCnt;
	tOCT_UINT32					ulCtrlCmdLostCnt;
	tOCTVC1_MAIN_OPUS_CORE_MASK	ulTimeoutCoreMask;
	tOCT_UINT32					ulSchedulerCoreUsagePercent;
	tOCT_UINT32					ulMipsProtectionCnt;

} tOCTVC1_MAIN_MSG_MODULE_STATS_SCHEDULER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STATS_AF_CMD
 		Termination AF Server stats

 Members:
	Header
 		OCTVC1 Message Header
	ulResetStatsFlag
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulResetStatsFlag;

} tOCTVC1_MAIN_MSG_MODULE_STATS_AF_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STATS_AF_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulRequestCnt
 		The number of request received from the NLP processed by the AF server.
	ulAbortCnt
 		The number of aborted AF's extraction processes.
	ulAverageProcessingDelay
 		Average value of the processing delay of the AF algorithm by 125 usec steps.
	ulPeakProcessingDelay
 		Peak value of the processing delay of the AF algorithm by 125 usec steps.
	ulNumOfRequestBySec
 		Number of AF algorithm processing by seconds.
	ulAverageNumOfRequestBySec
 		Average number of AF algorithm processing by seconds.
	ulPeakNumOfRequestBySec
 		Peak number of AF algorithm processing by seconds.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulRequestCnt;
	tOCT_UINT32			ulAbortCnt;
	tOCT_UINT32			ulAverageProcessingDelay;
	tOCT_UINT32			ulPeakProcessingDelay;
	tOCT_UINT32			ulNumOfRequestBySec;
	tOCT_UINT32			ulAverageNumOfRequestBySec;
	tOCT_UINT32			ulPeakNumOfRequestBySec;

} tOCTVC1_MAIN_MSG_MODULE_STATS_AF_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STATS_TDM_DRIVER_CMD
 		TDM Driver stats

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_MODULE_STATS_TDM_DRIVER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_MODULE_STATS_TDM_DRIVER_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulTooLateCnt
 		Number of times the TDM driver was late to do all necessary work during one
 		frame.
	ulLastTooLateTdmTimestamp
 		TDM timestamp of the last ulTooLateCnt increment
	ulTdmCpyOutOfBandwidthCnt
 		Number of times TDM pointer desynchronisation has occurred on the TDM bus.
	ulTdmTxTimeslotPtrOutOfSyncCnt
 		Number of times TDM out of bandwidth error is detected. TDM out of bandwidth is
 		detected when MCLK frequency is too slow to transfer all available data between
 		H100 SYNC FIFOS and the TDM driver.
	ulTdmClockBadCnt
 		Number of times a bad TDM clock is detected. A bad TDM clock is detected if the
 		number of MCLK cycles per TDM frame falls outside the expected range.
	ulTdmFrameBadCnt
 		Number of times a bad TDM frame is detected. A bad TDM frame is detected if the
 		wrong number of frames are detected in a clock cycle.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulTooLateCnt;
	tOCT_UINT32			ulLastTooLateTdmTimestamp;
	tOCT_UINT32			ulTdmCpyOutOfBandwidthCnt;
	tOCT_UINT32			ulTdmTxTimeslotPtrOutOfSyncCnt;
	tOCT_UINT32			ulTdmClockBadCnt;
	tOCT_UINT32			ulTdmFrameBadCnt;

} tOCTVC1_MAIN_MSG_MODULE_STATS_TDM_DRIVER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_TDM_MODIFY_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulTdmOutputEnableFlag
		Default:	cOCT_TRUE
 		TDM output status to set
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulTdmOutputEnableFlag;

} tOCTVC1_MAIN_MSG_TDM_MODIFY_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_TDM_MODIFY_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulPreviousTdmOutputEnableFlag
 		Previous TDM output status
	ulNewTdmOutputEnableFlag
 		New TDM output status
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulPreviousTdmOutputEnableFlag;
	tOCT_BOOL32			ulNewTdmOutputEnableFlag;

} tOCTVC1_MAIN_MSG_TDM_MODIFY_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulTxTsstId
		Default:	cOCTVC1_MAIN_INVALID_TSST
 		Output stream/timeslot value.
	ulValue
 		Timeslot initialization value.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulTxTsstId;
	tOCT_UINT32			ulValue;

} tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_TDM_INITIALIZE_BUFFER_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulResetStatsFlag
		Default:	cOCT_FALSE
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulResetStatsFlag;

} tOCTVC1_MAIN_MSG_OCT1010_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT1010_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulOCT1010MonitorNumber
 		OCT1010 monitoring value.
	ulTdmCpyOutOfBandwidthCnt
 		DEPRECATED as of OCTVOC-2.00.00-PR. Replaced by
 		tOCTVC1_MAIN_MSG_MODULE_STATS_TDM_DRIVER_RSP.ulTdmCpyOutOfBandwidthCnt.
 		Number of time TDM out of bandwidth ROL is detected. TDM out of bandwidth ROL
 		is detected when mclk frequency is too slow to transfer all available data from
 		H100 SYNC fifos to TDMCPY module.
	ulTdmTxTimeslotPtrOutOfSyncCnt
 		DEPRECATED as of OCTVOC-2.00.00-PR. Replaced by
 		tOCTVC1_MAIN_MSG_MODULE_STATS_TDM_DRIVER_RSP.ulTdmTxTimeslotPtrOutOfSyncCnt.
 		Number of time TDM pointer desynchronisation has occurred on the TDM bus.
	ulTdmTimestampIncrementErrorCnt
 		DEPRECATED as of OCTVOC-2.00.00-PR.
 		Number of time a problem has occurred with the OCT1010 Timestamp Increment
 		command.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulOCT1010MonitorNumber;
	tOCT_UINT32			ulTdmCpyOutOfBandwidthCnt;
	tOCT_UINT32			ulTdmTxTimeslotPtrOutOfSyncCnt;
	tOCT_UINT32			ulTdmTimestampIncrementErrorCnt;

} tOCTVC1_MAIN_MSG_OCT1010_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT2200_STATS_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulResetStatsFlag
		Default:	cOCT_FALSE
 		Statistics counters will be reset to zero after the current values are returned.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_BOOL32			ulResetStatsFlag;

} tOCTVC1_MAIN_MSG_OCT2200_STATS_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_OCT2200_STATS_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulOCT2200MonitorNumber
 		OCT2200 monitoring value.
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;
	tOCT_UINT32			ulOCT2200MonitorNumber;

} tOCTVC1_MAIN_MSG_OCT2200_STATS_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_INFO_TRACE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_INFO_TRACE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_INFO_TRACE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulTraceMask
 		The tracing masks that are currently active
	TraceInfo
 		Trace info structure
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER			Header;
	tOCTVC1_LOG_TRACE_MASK		ulTraceMask;
	tOCTVC1_MAIN_LOG_TRACE_INFO	TraceInfo;

} tOCTVC1_MAIN_MSG_LOG_INFO_TRACE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_START_TRACE_CMD

 Members:
	Header
 		OCTVC1 Message Header
	ulFullAutoStopFlag
 		If cOCT_TRUE tracing will stop automatically when all the files are full
 		If cOCT_FALSE tracing will write continuously (overwriting files in ringbuffer)
	ulTraceMask
		Default:	cOCTVC1_LOG_TRACE_MASK_NONE
	ulFileSize
		Default:	16384
 		The maximum size (in bytes) of each trace file
	ulFileNumber
		Default:	4
 		The maximum number of files for tracing
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER		Header;
	tOCT_UINT32				ulFullAutoStopFlag;
	tOCTVC1_LOG_TRACE_MASK	ulTraceMask;
	tOCT_UINT32				ulFileSize;
	tOCT_UINT32				ulFileNumber;

} tOCTVC1_MAIN_MSG_LOG_START_TRACE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_START_TRACE_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_START_TRACE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_STOP_TRACE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_STOP_TRACE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_STOP_TRACE_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_STOP_TRACE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_ERASE_TRACE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_ERASE_TRACE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_ERASE_TRACE_RSP

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_ERASE_TRACE_RSP;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_STATS_TRACE_CMD

 Members:
	Header
 		OCTVC1 Message Header
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER	Header;

} tOCTVC1_MAIN_MSG_LOG_STATS_TRACE_CMD;

/*-------------------------------------------------------------------------------------
	tOCTVC1_MAIN_MSG_LOG_STATS_TRACE_RSP

 Members:
	Header
 		OCTVC1 Message Header
	ulState
 		The current state of the tracer
	ulFullAutoStopFlag
 		If true tracing will stop automatically when the files will be full
	ulTraceMask
 		The tracing masks that are currently active
	TraceStats
 		Trace stats structure
-------------------------------------------------------------------------------------*/
typedef struct
{
	tOCTVC1_MSG_HEADER					Header;
	tOCTVC1_MAIN_LOG_TRACE_STATE_ENUM	ulState;
	tOCT_UINT32							ulFullAutoStopFlag;
	tOCTVC1_LOG_TRACE_MASK				ulTraceMask;
	tOCTVC1_MAIN_LOG_TRACE_STATS		TraceStats;

} tOCTVC1_MAIN_MSG_LOG_STATS_TRACE_RSP;


/***************  INCLUDE FILES WITH DEPENDENCIES ON THIS FILE  **************/
#include "octvc1_main_evt.h"

#endif /* __OCTVC1_MAIN_API_H__ */

