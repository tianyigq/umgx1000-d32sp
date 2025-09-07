/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*

File: octvc1_swap_hdrs.h	

Copyright (c) 2014 Octasic Inc. All rights reserved.	

Description:	

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.	

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)	

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/	
#ifndef __OCTVC1_SWAP_HDRS_H__
#define __OCTVC1_SWAP_HDRS_H__

#ifdef __cplusplus
extern "C" {
#endif

/*****************************  INCLUDE FILES  *******************************/
#include "../octdev_macro.h"
#ifndef SWAP_UNUSED
#define SWAP_UNUSED(x) x;
#endif

/* START OF SWAP FILE HDR */

#include "../octdev_types_swap.h"
#include "../octdev_devices_swap.h"
#include "../octpkt/octpkt_hdr_swap.h"
#include "../octpkt/octpkt_hdrxl_swap.h"
#include "octvocnet_pkt_swap.h"
#include "octvc1_cursor_swap.h"
#include "octvc1_buffer_swap.h"
#include "octvc1_eth_swap.h"
#include "octvc1_handle_swap.h"
#include "octvc1_ip_swap.h"
#include "octvc1_vlan_swap.h"
#include "octvc1_list_swap.h"
#include "octvc1_msg_swap.h"
#include "octvc1_log_swap.h"
#include "octvc1_file_swap.h"
#include "ctrl/octvc1_ctrl_api_swap.h"
#include "main/octvc1_main_api_swap.h"
#include "main/octvc1_main_evt_swap.h"
#include "octvc1_tone_swap.h"
#include "octvc1_vspmp_swap.h"
#include "vspmp_voc/octvc1_vspmp_voc_api_swap.h"
#include "vspmp_voc/octvc1_vspmp_voc_evt_swap.h"
#include "vspmp_vid/octvc1_vspmp_vid_api_swap.h"
#include "vspmp_vid/octvc1_vspmp_vid_evt_swap.h"
#include "cpp/octvc1_cpp_api_swap.h"
#include "cpp/octvc1_cpp_evt_swap.h"
#include "net/octvc1_net_api_swap.h"
#include "net/octvc1_net_evt_swap.h"
/* END OF SWAP FILE HDR */
#ifdef __cplusplus
}

#endif

#endif /* __OCTVC1_SWAP_HDRS_H__ */
