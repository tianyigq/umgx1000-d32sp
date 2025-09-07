/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octmedia_id2string_priv.h

$Octasic_Copyright: $

Description:

This file contains the id2string implementation for package OCTMEDIA

$Octasic_Confidentiality: $

$Octasic_Release: $

$Revision:  $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


#ifndef __OCTMEDIA_ID2STRING_PRIV__
#define __OCTMEDIA_ID2STRING_PRIV__

#include "../octdev_types.h"
#include "octmedia_id2string.h"
/* -------------------------------------------------------------------------------------
	OCTMEDIA_ID2STRING_PRIV
   -------------------------------------------------------------------------------------*/
#define mOCTMEDIA_ID2STRING_PRIV( _f_ulId ) \
	octmedia_id2string_priv( _f_ulId )

#ifndef OCTMEDIA_ID2STRING_PRIV_DECLARE
extern const char * octmedia_id2string_priv( tOCT_UINT32 f_ulId );
#endif 


#ifdef OCTMEDIA_ID2STRING_PRIV_DECLARE
#include <stdio.h>


/* -------------------------------------------------------------------------------------
	octmedia_id2string_priv
   -------------------------------------------------------------------------------------*/
const char * octmedia_id2string_priv( tOCT_UINT32 f_ulId )
{
	static char g_szUnknownoctmedia_id2string_priv[32];
	switch( f_ulId )
	{

	}
	return octmedia_id2string( f_ulId );
}
#endif 

#endif /* __OCTMEDIA_ID2STRING_PRIV__ */
