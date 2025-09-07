/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_image_magick_text_renderer.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Image Magick Text rendering

Dependencies:
    http://www.imagemagick.org
    
    On Windows XP with "Visual C++ Express Edition" 
        Tested with http://www.imagemagick.org/download/binaries/ImageMagick-6.6.0-0-Q8-windows-dll.exe

    On Ubuntu 9.04
        Tested with "sudo aptitude install imagemagick"


This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/


#ifndef __OCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERER_H__
#define __OCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERER_H__

/*
You need to install imagemagik Program interfaces
http://www.imagemagick.org/script/index.php
*/

#ifdef cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE

/* Octasic header files */
#include "octdev_types.h"

/* ImageMagick header files */
#include <wand/MagickWand.h>

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

/***************************  TYPE DEFINITIONS  ******************************/

/*
 * Imange Magick Obects used for text rendering
 */
typedef struct tOCTVOCSAMPLES_IM_TXT_CTX_TAG
{
    MagickWand	* TemplateImage;
    DrawingWand	* TemplateImageCfg;
    PixelWand	* FontColor;
    PixelWand	* BackgroundColor;
    MagickWand  * ImageCopy;

} tOCTVOCSAMPLES_IM_TXT_CTX, *tPOCTVOCSAMPLES_IM_TXT_CTX, **tPPOCTVOCSAMPLES_IM_TXT_CTX;


/***************************  FUNCTION PROTOTYPES  ***************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererInit

Description:    Initialize the Image Magick librairy

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererInit( );

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererTerminate

Description:    Terminate the Image Magick librairy and interface

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererTerminate( );


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererCreateInstance

Description:    Create and initialize the Image Magick objects needed to render text

Parameters:     
              o f_ImgMagickTextRenderer:
                    Text rendering instance to create

              o f_ulMaxTextWidth:
                    Maximum text width, used to allocate image surface

              o f_ulMaxTextHeight:
                    Maximum text height, used to allocate image surface

              o f_ulFontSize:
                    Text point size

              o f_FontStyleType:
                    Can be set to:
                        NormalStyle
                        ItalicStyle
                        ObliqueStyle
                        AnyStyle (the don't care option)

              o f_ulFontWeight:
                    Font weight, used for bold text, (valid range 100-900)

              o f_szFontName:
                    Font Name

              o f_szFontColor:
                    Font color, specified as character string in the form of "rgb(255,255,255)"

              o f_szBgColor:
                    Background color, specified as character string in the form of "rgb(255,255,255)"

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererCreateInstance(
    tPOCTVOCSAMPLES_IM_TXT_CTX   f_ImgMagickTextRenderer,
    tOCT_UINT32                  f_ulMaxTextWidth,
    tOCT_UINT32                  f_ulMaxTextHeight,
    tOCT_UINT32                  f_ulFontSize,
    StyleType                    f_FontStyleType,
    tOCT_UINT32                  f_ulFontWeight,
    char                       * f_szFontName,
    char                       * f_szFontColor,
    char                       * f_szBgColor);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererCloseInstance

Description:    Free the Image Magick objects needed to render text

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererCloseInstance(
    tPOCTVOCSAMPLES_IM_TXT_CTX f_ImgMagickTextRenderer);


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererGetRenderedPixels

Description:    Render a string in an RGB pixel buffer

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererGetRenderedPixels(
    tPOCTVOCSAMPLES_IM_TXT_CTX    f_ImgMagickTextRenderer,
    char                       *  f_szString,
    tOCT_UINT8                 ** f_ppbyRgbPixels,
    tOCT_UINT32                *  f_pulPixelWidth,
    tOCT_UINT32                *  f_pulPixelHeight,
    tOCT_UINT32                *  f_pulPixelSizeInBytes);

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererReleaseRenderedPixels

Description:    Render a string in an RGB pixel buffer

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererReleaseRenderedPixels(
    tPOCTVOCSAMPLES_IM_TXT_CTX   f_ImgMagickTextRenderer,
    unsigned char              * f_pbyRgbPixels);



#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif /*cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE */

#endif /* __OCTVOCSAMPLES_IMAGE_MAGICK_TEXT_RENDERER_H__ */
