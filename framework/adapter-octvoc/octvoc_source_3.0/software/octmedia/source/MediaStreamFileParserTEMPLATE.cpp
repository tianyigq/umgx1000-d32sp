/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamFileParser<CODEC>.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 14959 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamEngine.h"
#include "../_include/_MediaStreamFileParser<CODEC>.h"
#include "../porting/MediaOs.h"

using namespace Octasic::Media;


/********************************  DEFINES  **********************************/

/*###########################################################################*\
                               <CODEC> FILE PARSING
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoFileParser<CODEC>
*                   
*   Description:    Creator of the CMsoFileParser<CODEC> object
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoFileParser<CODEC>::CMsoFileParser<CODEC>(CFileIoBuffer * f_pFileIo): 
    CMsoFileParser(f_pFileIo)
{ 
    /*Initialise variable*/

    return;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:        GetChunkSizeAndType
*                   
*   Description:    
*
*   Return:         Return the size of the next chunk to be process    
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParser<CODEC>::GetChunkSizeAndType(tMEDIA_TYPE * f_peMediaType) 
{
	return 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetFileChunk
*                   
*   Description:    
*
*   Return:         If the memory descriptor tOCT_SEGMENT_DESCRIPTOR returns 
*                   the complete chunk it returns TRUE else it returns FALSE
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParser<CODEC>::GetFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor)
{
	return 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FreeFileChunk    
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoFileParser<CODEC>::FreeFileChunk( tOCT_UINT32 f_ulNbBytes )
{

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ParseHeader
*                   
*   Description:    Parse the <CODEC> header
*
*   Return:         return the resulting error code of the header parsing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParser<CODEC>::ParseHeader(void)
{
		
	return cOCTVC1_RC_OK;
}

/*###########################################################################*\
                               <CODEC> FILE GENERATION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteHeader    
*                   
*   Description:    Not Supported
*
*   Return:         ERROR
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParser<CODEC>::WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote, 
                                             tOCT_BOOL32            f_fUpdateSize )
{
    mMEDIA_DEBUG_ASSERT( 0 ); //Not supported
    return ~cOCTVC1_RC_OK;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteFileChunk    
*                   
*   Description:    Not Supported
*
*   Return:			ERROR
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoFileParser<CODEC>::WriteFileChunk ( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                 tMEDIA_TYPE               f_eTrackType,
                                                 tOCT_BOOL32               f_fChunkStart,
                                                 tOCT_BOOL32               f_fChunkEnd   )
{
    mMEDIA_DEBUG_ASSERT( 0 ); //Not supported
    return ~cOCTVC1_RC_OK;
}

/*###########################################################################*\
                               PRIVATE FUNCTION
\*###########################################################################*/
