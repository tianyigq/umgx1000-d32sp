/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamFileParserRiff.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27488 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_MSO_FILE_RIFF_PARSER_H__
#define __OCTMEDIA_FSE_LIB_MSO_FILE_RIFF_PARSER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamFileParser.h"


/*----------------------------------------------------------------------------
	Riff/AVI tags
----------------------------------------------------------------------------*/
#define mOCT_AVI_TAG_NONE				mOCT_RIFF_TAG('0', '0', '0', '0')
#define mOCT_AVI_TAG_RIFF				mOCT_RIFF_TAG('R', 'I', 'F', 'F')
#define mOCT_AVI_TAG_LIST				mOCT_RIFF_TAG('L', 'I', 'S', 'T')

#define mOCT_AVI_TAG_AVIH				mOCT_RIFF_TAG('a', 'v', 'i', 'h')
#define mOCT_AVI_TAG_AVI				mOCT_RIFF_TAG('A', 'V', 'I', ' ')
#define mOCT_AVI_TAG_DMLH				mOCT_RIFF_TAG('d', 'm', 'l', 'h')	//!Not supported
#define mOCT_AVI_TAG_AVMH				mOCT_RIFF_TAG('a', 'm', 'v', 'h')	

#define mOCT_AVI_TAG_HDRL				mOCT_RIFF_TAG('h', 'd', 'r', 'l')
#define mOCT_AVI_TAG_STRH				mOCT_RIFF_TAG('s', 't', 'r', 'h')
#define mOCT_AVI_TAG_STRL				mOCT_RIFF_TAG('s', 't', 'r', 'l')
#define mOCT_AVI_TAG_STRF				mOCT_RIFF_TAG('s', 't', 'r', 'f')
#define mOCT_AVI_TAG_JUNK				mOCT_RIFF_TAG('J', 'U', 'N', 'K')
#define mOCT_AVI_TAG_INFO				mOCT_RIFF_TAG('I', 'N', 'F', 'O')
#define mOCT_AVI_TAG_VPRP				mOCT_RIFF_TAG('v', 'p', 'r', 'p')
	
#define mOCT_AVI_TAG_ISFT				mOCT_RIFF_TAG('I', 'S', 'F', 'T')
#define mOCT_AVI_TAG_MOVI				mOCT_RIFF_TAG('m', 'o', 'v', 'i')
#define mOCT_AVI_TAG_IDX1				mOCT_RIFF_TAG('i', 'd', 'x', '1')
#define mOCT_AVI_TAG_BAD				mOCT_RIFF_TAG(0x0D,0xF0,0xAD,0xBA)


#define mOCT_AVI_TAG_WAVE				mOCT_RIFF_TAG('W', 'A', 'V', 'E')
#define mOCT_AVI_TAG_FMT				mOCT_RIFF_TAG('f', 'm', 't', ' ')
#define mOCT_AVI_TAG_DATA				mOCT_RIFF_TAG('d', 'a', 't', 'a')
#define mOCT_AVI_TAG_FACT				mOCT_RIFF_TAG('f', 'a', 'c', 't')


//Data types
#define mOCT_AVI_TAG_STR_TYPE_VIDEO		mOCT_RIFF_TAG('v', 'i', 'd', 's')
#define mOCT_AVI_TAG_STR_TYPE_AUDIO		mOCT_RIFF_TAG('a', 'u', 'd', 's')
#define mOCT_AVI_TAG_STR_TYPE_DATA		mOCT_RIFF_TAG('d', 'a', 't', 's')

/*----------------------------------------------------------------------------
	Audio Format tag. Those can be used in the usFormatTag field 
	(see tMEDIA_AVI_AUDIO_FORMAT structure)
----------------------------------------------------------------------------*/
#define mOCT_AVI_TAG_FORMAT_UNKNOWN     0x0000  /*  Microsoft Corporation  */
#define mOCT_AVI_TAG_FORMAT_PCM         0x0001  /*  ?? */
#define mOCT_AVI_TAG_FORMAT_ADPCM       0x0002  /*  Microsoft Corporation  */
#define mOCT_AVI_TAG_FORMAT_IEEE_FLOAT  0x0003  /*  Microsoft Corporation  */
#define mOCT_AVI_TAG_FORMAT_ALAW        0x0006  /*  Microsoft Corporation  */
#define mOCT_AVI_TAG_FORMAT_MULAW       0x0007  /*  Microsoft Corporation  */
#define mOCT_AVI_TAG_FORMAT_G723_ADPCM  0x0014  /*  Antex Electronics Corporation  */
#define mOCT_AVI_TAG_FORMAT_G721_ADPCM  0x0040  /*  Antex Electronics Corporation  */
#define mOCT_AVI_TAG_FORMAT_G728_CELP   0x0041  /*  Antex Electronics Corporation  */
#define mOCT_AVI_TAG_FORMAT_G726_ADPCM  0x0064  /*  APICOM  */
#define mOCT_AVI_TAG_FORMAT_G722_ADPCM  0x0065  /*  APICOM  */


/*----------------------------------------------------------------------------
	Audio format
----------------------------------------------------------------------------*/
#define mOCT_AVI_TAG_FORMAT_ALAW8	    mOCT_RIFF_TAG( 0x01,0x00,0x00,0x00 )
#define mOCT_AVI_TAG_FORMAT_ULAW8	    mOCT_RIFF_TAG('u','l','a','w')


/*----------------------------------------------------------------------------
	Video format
----------------------------------------------------------------------------*/
#define mOCT_AVI_TAG_FORMAT_YUVMB	    mOCT_RIFF_TAG('Y', 'U', 'V', 'M')

/* H.263 */
#define mOCT_AVI_TAG_FORMAT_D263	    mOCT_RIFF_TAG('D', '2', '6', '3')
#define mOCT_AVI_TAG_FORMAT_H263	    mOCT_RIFF_TAG('H', '2', '6', '3')
#define mOCT_AVI_TAG_FORMAT_i263	    mOCT_RIFF_TAG('i', '2', '6', '3')
#define mOCT_AVI_TAG_FORMAT_L263	    mOCT_RIFF_TAG('L', '2', '6', '3') //Ignored for now
#define mOCT_AVI_TAG_FORMAT_M263	    mOCT_RIFF_TAG('M', '2', '6', '3')
#define mOCT_AVI_TAG_FORMAT_VDOW_263	mOCT_RIFF_TAG('V', 'D', 'O', 'W')
#define mOCT_AVI_TAG_FORMAT_VIVO_263	mOCT_RIFF_TAG('V', 'I', 'V', 'O')
#define mOCT_AVI_TAG_FORMAT_x263    	mOCT_RIFF_TAG('x', '2', '6', '3')

/* MPEG 4 format */
#define mOCT_AVI_TAG_FORMAT_MPEG4_FF	mOCT_RIFF_TAG('F', 'M', 'P', '4')
#define mOCT_AVI_TAG_FORMAT_MPEG4       mOCT_RIFF_TAG('M', 'P', '4', 'S')
#define mOCT_AVI_TAG_FORMAT_MPEG4_LMP4  mOCT_RIFF_TAG('M', 'M', 'P', '4')
#define mOCT_AVI_TAG_FORMAT_MPEG4_M4CC  mOCT_RIFF_TAG('M', '4', 'C', 'C')
#define mOCT_AVI_TAG_FORMAT_MPEG4_m4cc  mOCT_RIFF_TAG('m', '4', 'c', 'c')
#define mOCT_AVI_TAG_FORMAT_MPEG4_M4S2  mOCT_RIFF_TAG('M', '4', 'S', '2')
#define mOCT_AVI_TAG_FORMAT_MPEG4_MPG4  mOCT_RIFF_TAG('M', 'P', 'G', '4')

/* H.264 */
#define mOCT_AVI_TAG_FORMAT_H264		mOCT_RIFF_TAG('H', '2', '6', '4')
#define mOCT_AVI_TAG_FORMAT_x264		mOCT_RIFF_TAG('x', '2', '6', '4')
#define mOCT_AVI_TAG_FORMAT_X264		mOCT_RIFF_TAG('X', '2', '6', '4')

/* LMP4
  M4CC
  m4cc
  M4S2
  MPG4*/


/*----------------------------------------------------------------------------
	Strict mode -> Fails on avi syntax errors
----------------------------------------------------------------------------*/
#define cOCT_PLAY_REC_STRICT_MODE


/*----------------------------------------------------------------------------
	Flags values
----------------------------------------------------------------------------*/
#define cOCT_PLAY_REC_AVIIF_LIST        0x00000001
#define cOCT_PLAY_REC_AVIIF_KEYFRAME    0x00000010
#define cOCT_PLAY_REC_AVIIF_NO_TIME     0x00000100


//! Indicates the AVI file has an index.
#define	AVIF_HASINDEX		            0x00000010
//! ?
#define	AVIF_MUSTUSEINDEX	            0x00000020
//! ?
#define	AVIF_TRUSTCKTYPE	            0x00000800
//Indicates the AVI file is interleaved.
#define	AVIF_ISINTERLEAVED              0x00000100
//!Indicates that application should use the index, rather than the physical ordering of the chunks in the file, to determine the order of presentation of the data. For example, this flag could be used to create a list of frames for editing.
#define	AVIF_WASCAPTUREFILE             0x00010000
//! Indicates the AVI file contains copyrighted data and software. When this flag is used, software should not permit the data to be duplicated.
#define	AVIF_COPYRIGHTED	            0x00020000

/*****************************  MACROS **************************************/
#define mOCT_RIFF_TAG(a,b,c,d)          (a | (b << 8) | (c << 16) | (d << 24))


#define mOCT_SWAP32( f_ulValue ) \
		    ( (((f_ulValue) & 0xff000000 ) >> 24) |		                                \
		      (((f_ulValue) & 0x00ff0000 ) >> 8) |		                                \
		      (((f_ulValue) & 0x0000ff00 ) << 8) |		                                \
		      (((f_ulValue) & 0x000000ff ) << 24)  )

/* Writing into stream AVI */
#define mOCT_AVI_SET	memset
#define mOCT_AVI_COPY	memcpy

#define mOCT_AVI_READ_TAG( __AviPtr, __Data )			                                \
			__ReadData = ((tOCT_AVI_FCC*)__AviPtr);		                                \
			((tOCT_AVI_FCC*)__AviPtr)++;

#define mOCT_AVI_VERIFY_TAG( __AviPtr, __ExpectedData)							        \
		{																		        \
			tOCT_UINT32 ulReadData__ = *((tOCT_AVI_FCC*)__AviPtr);				        \
			mMEDIA_DEBUG_ASSERT( (__ExpectedData) == (ulReadData__) );	                \
			(__AviPtr) = (__AviPtr) + 4;										        \
			ulReadData__= 0;													        \
		}

#define mOCT_AVI_WRITE_TAG( __AviPtr, __DataToWrite)				                    \
		{															                    \
			tOCT_AVI_FCC* __pFccPtr = (tOCT_AVI_FCC*) __AviPtr ;	                    \
			(*__pFccPtr) = (__DataToWrite) ;						                    \
			(__AviPtr) = (__AviPtr) + 4;							                    \
		}
			

#define mOCT_AVI_WRITE_FIELD(__AviPtr, _struct_type_, _struct_field ,__DataToWrite )    \
				((_struct_type_*)__AviPtr)->_struct_field = __DataToWrite

#define mOCT_AVI_SEEK_FWD(__AviPtr, __NbBytes)				                            \
			(__AviPtr) = ((tOCT_UINT8*)__AviPtr + (int)(__NbBytes) );	

#define mOCT_AVI_WRITE_LIST( __AviPtr, __ListSize, __listType )	                        \
		mOCT_AVI_WRITE_TAG(__AviPtr, mOCT_AVI_TAG_LIST);		                        \
		mOCT_AVI_WRITE_TAG(__AviPtr, __ListSize);				                        \
		mOCT_AVI_WRITE_TAG(__AviPtr, __listType);				

#define	mOCT_AVI_VERIFY_U32                     mOCT_AVI_VERIFY_TAG
#define	mOCT_AVI_WRITE_U32                      mOCT_AVI_WRITE_TAG


/* Read from stream AVI */
#define mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT( __StreamCtx_to_next )	                    \
        *((tOCT_UINT32*)(__StreamCtx_to_next));                                         \
		((__StreamCtx_to_next)) = ((__StreamCtx_to_next)) + 4;

#define mOCT_AVI_READ_NEXT_TAG( __StreamCtx )	*((tOCT_UINT32*)(__StreamCtx))

#define	mOCT_AVI_READ_NEXT_U32_STEP_TO_NEXT     mOCT_AVI_READ_NEXT_TAG_STEP_TO_NEXT
#define	mOCT_AVI_READ_NEXT_U32				    mOCT_AVI_READ_NEXT_TAG


namespace Octasic
{
	namespace Media
	{

        typedef tOCT_UINT32 tOCT_AVI_FCC;

        
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_AVI_MAIN_HEADER
                            
            Description:    ( Microsoft AVIMAINHEADER structure )
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
        {
	        //!The value must be 'avih'.
            tOCT_AVI_FCC achFCC;					
	        //!Specifies the size of the structure, not including the initial 8 bytes.
            tOCT_UINT32  ulStructSize;				
	        //!Specifies the number of microseconds between frames. This value indicates the overall timing for the file.
            tOCT_UINT32  ulMicroSecPerFrame;		
	        //!Specifies the approximate maximum data rate of the file. 
            tOCT_UINT32  ulMaxBytesPerSec;			
	        //!Specifies the alignment for data, in bytes. Pad the data to multiples of this value.
            tOCT_UINT32  ulPaddingGranularity;		
	        //!
            tOCT_UINT32  ulFlags;					
	        //!Specifies the total number of frames of data in the file.
            tOCT_UINT32  ulTotalFrames;				
	        //!Specifies the initial frame for interleaved files. Noninterleaved files should specify zero.
            tOCT_UINT32  ulInitialFrames;			
	        //!Specifies the number of streams in the file. For example, a file with audio and video has two streams.
            tOCT_UINT32  ulStreams;					
	        //!Specifies the suggested buffer size for reading the file. 
            tOCT_UINT32  ulSuggestedBufferSize;		
	        //!Specifies the width of the AVI file in pixels.
            tOCT_UINT32  ulWidth;					
	        //!Specifies the height of the AVI file in pixels.
            tOCT_UINT32  ulHeight;					
	        //!Reserved. Set this array to zero.
            tOCT_UINT32  ulReserved[4];				

        } tMEDIA_AVI_MAIN_HEADER;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_WAVE_FMT_HEADER
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
        {        	
	        //!Specifies the size of the structure, not including the initial 8 bytes.
            tOCT_UINT32 ulStructSize;				
	        //!PCM = 1 (i.e. Linear quantization) Values other than 1 indicate some form of compression.
            tOCT_UINT16 usAudioFormat;
	        //! Mono = 1, Stereo = 2, etc.
	        tOCT_UINT16 usNumChannel;
	        //!8000, 44100, etc.
	        tOCT_UINT32 ulSampleRate;
	        //!SampleRate * NumChannels * BitsPerSample/8
	        tOCT_UINT32 ulByteRate;
	        //! NumChannels * BitsPerSample/8  The number of bytes for one sample including all channels. I wonder what happens when this number isn't an integer?
	        tOCT_UINT16	usBlockAlign; 
	        //!8 bits = 8, 16 bits = 16, etc.
	        tOCT_UINT16  usBitsPerSample;
	        //! if PCM, then doesn't exist
	        tOCT_UINT16  usExtraParamSize;             

        } tMEDIA_WAVE_FMT_HEADER;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_AVI_STREAM_HEADER
                            
            Description:    ( Microsoft AVISTREAMHEADER structure )
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct 
        {
	        //!The value must be 'strh'.
	        tOCT_AVI_FCC achFCC;					
	        //!Specifies the size of the structure, not including the initial 8 bytes
	        tOCT_UINT32  ulStructSize;				
	        //!Contains a 4 Character code that specifies the type of the data contained in the stream. ('auds', 'mids', 'txts', 'vids) 
	        tOCT_AVI_FCC achType;					
	        //!Optionally, contains a code that identifies a specific data handler.
	        tOCT_AVI_FCC achHandler;				
	        //!
	        tOCT_UINT32  ulFlags;
	        //!Specifies priority of a stream type.
	        tOCT_UINT16  usPriority;				
	        //!Language tag
	        tOCT_UINT16  usLanguage;				
	        //!Specifies how far audio data is skewed ahead of the video frames in interleaved files. 
	        tOCT_UINT32  ulInitialFrames;			
	        /* Used with ulRate to specify the time scale that this stream will use. Dividing dwRate by dwScale
	        gives the number of samples per second. For video streams, this is the frame rate. For audio streams, 
	        this rate corresponds to the time needed to play nBlockAlign bytes of audio, which for PCM audio is 
	        the just the sample rate. */
	        tOCT_UINT32  ulScale;					
	        //!See ulScale
	        tOCT_UINT32  ulRate;
	        //!Specifies the starting time for this stream.
	        tOCT_UINT32  ulStart;					
	        //!Specifies the length of this stream. The units are defined by the ulRate and ulScale members of the stream's header.
	        tOCT_UINT32  ulLength;					
	        //!Specifies how large a buffer should be used to read this stream.
            tOCT_UINT32  ulSuggestedBufferSize;		
	        //!Specifies an indicator of the quality of the data in the stream
	        tOCT_UINT32  ulQuality;					
	        //!Specifies the size of a single sample of data. This is set to zero if the samples can vary in size.
            tOCT_UINT32  ulSampleSize;				
        	
	        /* rcFrame */
	        //!Specifies the destination rectangle for a text or video stream within the movie rectangle specified by the dwWidth and dwHeight members of the AVI main header structure.
	        tOCT_UINT16  usleft;					
	        //!Specifies the destination rectangle for a text or video stream within the movie rectangle specified by the dwWidth and dwHeight members of the AVI main header structure.
            tOCT_UINT16  ustop;						
	        //!Specifies the destination rectangle for a text or video stream within the movie rectangle specified by the dwWidth and dwHeight members of the AVI main header structure.
            tOCT_UINT16  usright;					
	        //!Specifies the destination rectangle for a text or video stream within the movie rectangle specified by the dwWidth and dwHeight members of the AVI main header structure.
            tOCT_UINT16  usbottom;					

        } tMEDIA_AVI_STREAM_HEADER;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_AVI_AUDIO_FORMAT
                            
            Description:    ( Microsoft WAVEFORMATEX structure )
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
        {
	        //!Waveform-audio format type.
	        tOCT_UINT16  usFormatTag;				
	        //!Number of channels in the waveform-audio data. Monaural data uses one channel and stereo data uses two channels.
	        tOCT_UINT16  usChannels;				
	        //!Sample rate, in samples per second (hertz). 
	        tOCT_UINT32  ulSamplesPerSec;		
	        //!Required average data-transfer rate, in bytes per second, for the format tag.
	        tOCT_UINT32  ulAvgBytesPerSec;		
	        //!Block alignment, in bytes. The block alignment is the minimum atomic unit of data for the wFormatTag format type. 
	        tOCT_UINT16  usBlockAlign;				
	        //!Bits per sample for the wFormatTag format type.
	        tOCT_UINT16  usBitsPerSample;			
	        //!Size, in bytes, of extra format information appended to the end of the WAVEFORMATEX structure. 
	        tOCT_UINT16  usSizeOfExtraInfo;	
	        //!Structure alignement
	        tOCT_UINT16  usReserved;				

        } tMEDIA_AVI_AUDIO_FORMAT;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_AVI_VIDEO_FORMAT
                            
            Description:    ( Microsoft BITMAPINFOHEADER structure  )
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
        {
	        //!Specifies the size of the structure, in bytes. 
	        tOCT_UINT32 ulSize;					
            //!Specifies the width of the bitmap, in pixels.
            tOCT_UINT32 ulWidth;					
            //!Specifies the height of the bitmap, in pixels. 
            tOCT_UINT32 ulHeight;					
            //!Specifies the number of planes for the target device. This value must be set to 1. 
            tOCT_UINT16 usPlanes;					
            //!Specifies the number of bits per pixel. 
            tOCT_UINT16 usBitCount;				
            //!Specifies the type of compression for a compressed bottom-up bitmap
            tOCT_UINT32 ulCompression;			
            //!Specifies the size, in bytes, of the image. This may be set to zero for BI_RGB bitmaps. 
            tOCT_UINT32 ulSizeImage;				
            //!Specifies the horizontal resolution, in pixels per meter, of the target device for the bitmap. 
            tOCT_UINT32 ulXPelsPerMeter;			
            //!Specifies the vertical resolution, in pixels per meter, of the target device for the bitmap 
            tOCT_UINT32 ulYPelsPerMeter;			
            //!Specifies the number of color indexes in the color table that are actually used by the bitmap. If this value is zero, the bitmap uses the maximum number of colors corresponding to the value of the biBitCount 
            tOCT_UINT32 ulClrUsed;				
            //!Specifies the number of color indexes required for displaying the bitmap. If this value is zero, all colors are required. 
            tOCT_UINT32 ulClrImportant;

        } tMEDIA_AVI_VIDEO_FORMAT;


        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoFileParserRiff
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoFileParserRiff: public CMsoFileParser
        {
        public:
            //! Constructor
            CMsoFileParserRiff( CFileIoBuffer * f_pFileIo );

            //! Destructor
            ~CMsoFileParserRiff(void) {}

            /* READ INTERFACE */

            //! Retrieve information from AVI/WAVE file
            tOCT_UINT32 ParseHeader(void);

            //! Return the size of the next chunk into the file FileIoBuffer
            virtual tOCT_UINT32 GetChunkSizeAndType( tMEDIA_TYPE * f_peMediaType );
            
            //! Return the memory pointers of data chunk 
            tOCT_UINT32 GetFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor );

            //! Free the previously read data chunk
            virtual void FreeFileChunk( tOCT_UINT32 f_ulNbBytes );

            /* WRITE INTERFACE */

            //! Write information from AVI file
            virtual tOCT_UINT32 WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                             tOCT_UINT32            f_ulNbRemote,
                                             tOCT_BOOL32            f_fUpdateSize );

            //! Write information from AVI file
            virtual tOCT_UINT32 WriteFileChunk( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                                tMEDIA_TYPE               f_eTrackType,
                                                tOCT_BOOL32               f_fChunkStart,
                                                tOCT_BOOL32               f_fChunkEnd   );


        private:

            //! Position of the beginning of the chunk. (Used in write, to update the chunk size before to commit data)
            tOCT_UINT8 * m_pbyChunkStartPtr;
            
            //! Size of the chunk being processed
            tOCT_UINT32 m_ulChunkSize;

            /*  AVI parsing  */

            tOCT_BOOL32 m_bIndexIsPresent;
            //! Number of bytes between the beginning of the file and the movi tag
	        tOCT_UINT32 m_ulAviMoviOffset;
            //! Number of bytes between the beginning of the file and the idx1 tag
	        tOCT_UINT32 m_ulAviIdx1Offset;
            //! Number of bytes between the beginning of the file and the end of the file
            tOCT_UINT32 m_ulAviEndFileOffset;
           
            /*  AVI header parsing  */
	        tOCT_UINT32	m_ulHdrlListSize;
	        tOCT_UINT32	m_aulStrlListSize[4];
	        tOCT_UINT32	m_ulMoviListSize;

           
        };

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoFileParserWave
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoFileParserWave : public CMsoFileParserRiff
        {

        public:
            //! Constructor
            CMsoFileParserWave( CFileIoBuffer * f_pFileIo );

            //! Destructor
            ~CMsoFileParserWave(void) {}

            
            /* READ INTERFACE */

            /* Most of the wave read interface is exactly the same as the base class 
             * The Difference is the chunkSize word alignement.  This is the reason why  
             * A new implementation of FreeFileChunk is necessary 
             */

            //! Free the previously read data chunk
            void FreeFileChunk( tOCT_UINT32 f_ulNbBytes );

            
            /* WRITE INTERFACE */
            
            //! Write information from WAVE file
            tOCT_UINT32 WriteHeader( CMediaStreamRemote *   f_aRemote,  
                                     tOCT_UINT32            f_ulNbRemote,
                                     tOCT_BOOL32            f_fUpdateSize );

            //! Write information from WAVE file
            tOCT_UINT32 WriteFileChunk(tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                                       tMEDIA_TYPE               f_eTrackType,
                                       tOCT_BOOL32               f_fChunkStart,
                                       tOCT_BOOL32               f_fChunkEnd   );

        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_RIFF_PARSER_H__ */
