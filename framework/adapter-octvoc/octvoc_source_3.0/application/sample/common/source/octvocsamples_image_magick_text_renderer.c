/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_vspmp_voc_api_stats.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

    Image Magick Text rendering

Dependencies:
    http://www.imagemagick.org
    

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
/* Vocallo samples' common header files */
#include "octvocsamples_image_magick_text_renderer.h"

#ifdef cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE

/***************************  INCLUDE FILES  *********************************/
#include <string.h>

/* ImageMagick header file */
#include <wand/MagickWand.h>


/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererInit

Description:    Initialize the Image Magick librairy

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererInit( )
{
    /*
     * initializes the MagickWand environment, MagickWand is the C API for ImageMagick
     */
    MagickWandGenesis();
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererTerminate

Description:    Terminate the Image Magick librairy and interface

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererTerminate( )
{	
    /*
     * Terminates the MagickWand environment, MagickWand is the C API for ImageMagick
     */
    MagickWandTerminus();
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererCreateInstance

Description:    Create and initialize the Image Magick objects needed to render text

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
    char                       * f_szBgColor)
{
    /*
     * Create the ImageMagick objects we will use to draw our text
     */
    f_ImgMagickTextRenderer->TemplateImage = NewMagickWand();
    MagickSetSize(
        f_ImgMagickTextRenderer->TemplateImage, 
        f_ulMaxTextWidth, 
        f_ulMaxTextHeight);
    MagickSetType(
        f_ImgMagickTextRenderer->TemplateImage, 
        TrueColorType);
    MagickSetFormat(
        f_ImgMagickTextRenderer->TemplateImage, 
        "RGB");

    /*
     *  Set the background color
    */
    f_ImgMagickTextRenderer->BackgroundColor = NewPixelWand();
    PixelSetColor(
        f_ImgMagickTextRenderer->BackgroundColor,
        f_szBgColor);

    /*
     * Set the font color
     */
    f_ImgMagickTextRenderer->FontColor = NewPixelWand();
    PixelSetColor(
        f_ImgMagickTextRenderer->FontColor, 
        f_szFontColor);

    f_ImgMagickTextRenderer->TemplateImageCfg = NewDrawingWand();
    DrawSetFont( 
        f_ImgMagickTextRenderer->TemplateImageCfg, 
        f_szFontName );
    DrawSetFontSize( 
        f_ImgMagickTextRenderer->TemplateImageCfg, 
        f_ulFontSize );
    DrawSetFontStyle( 
        f_ImgMagickTextRenderer->TemplateImageCfg, 
        f_FontStyleType );
    DrawSetFontWeight( 
        f_ImgMagickTextRenderer->TemplateImageCfg, 
        f_ulFontWeight );
    DrawSetFillColor( 
        f_ImgMagickTextRenderer->TemplateImageCfg, 
        f_ImgMagickTextRenderer->FontColor );
    
    /*
     * Create the image we will use as a template
     */
    MagickNewImage(
        f_ImgMagickTextRenderer->TemplateImage, 
        f_ulMaxTextWidth, 
        f_ulMaxTextHeight, 
        f_ImgMagickTextRenderer->BackgroundColor);
    DrawSetGravity(
        f_ImgMagickTextRenderer->TemplateImageCfg, 
        NorthWestGravity);

    /*
     * The image copy in which we will render the text is initially invalid
     */
    f_ImgMagickTextRenderer->ImageCopy = NULL;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererCloseInstance

Description:    Free the Image Magick objects needed to render text

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererCloseInstance(
    tPOCTVOCSAMPLES_IM_TXT_CTX f_ImgMagickTextRenderer)
{
    /*
     * Release the ImageMagick objects
     */
    ClosePixelWand(f_ImgMagickTextRenderer->BackgroundColor);
    ClosePixelWand(f_ImgMagickTextRenderer->FontColor);
    CloseDrawingWand(f_ImgMagickTextRenderer->TemplateImageCfg);
    CloseMagickWand(f_ImgMagickTextRenderer->TemplateImage);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererGetRenderedPixels

Description:    Render a string in an RGB pixel buffer

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererGetRenderedPixels(
    tPOCTVOCSAMPLES_IM_TXT_CTX    f_ImgMagickTextRenderer,
    char                       *  f_szString,
    unsigned char              ** f_ppbyRgbPixels,
    tOCT_UINT32                *  f_pulPixelWidth,
    tOCT_UINT32                *  f_pulPixelHeight,
    tOCT_UINT32                *  f_pulPixelSizeInBytes)
{
    double * pdFontMetrics;
    size_t   ImageDataSize;

    if( f_ImgMagickTextRenderer->ImageCopy == NULL )
    {
        /*
         * Create a copy of the template image
         */
        f_ImgMagickTextRenderer->ImageCopy = CloneMagickWand(f_ImgMagickTextRenderer->TemplateImage);

        /*
         * Add text to the image
         */
        MagickAnnotateImage(
            f_ImgMagickTextRenderer->ImageCopy, 
            f_ImgMagickTextRenderer->TemplateImageCfg, 
            0, 
            0,
            0, 
            f_szString);

        /*
         * Crop the image to the smallest multiple of 4x4 
         */
        pdFontMetrics = MagickQueryFontMetrics(
            f_ImgMagickTextRenderer->ImageCopy, 
            f_ImgMagickTextRenderer->TemplateImageCfg, 
            f_szString);
        MagickCropImage(f_ImgMagickTextRenderer->ImageCopy,
                    ((unsigned long)(pdFontMetrics[4]) + 3) & ~0x3, /* round width to a multiple of 4 */
                    ((unsigned long)(pdFontMetrics[5]) + 3) & ~0x3, /* round height to a multiple of 4 */
                    0, 0);

        /*
         * Get the image pixels
         */
        MagickSetImageDepth(f_ImgMagickTextRenderer->ImageCopy, 8); //imagedepth is not preserved across clones!!!
        *f_ppbyRgbPixels       = MagickGetImageBlob(f_ImgMagickTextRenderer->ImageCopy, &ImageDataSize);
        *f_pulPixelWidth       = MagickGetImageWidth(f_ImgMagickTextRenderer->ImageCopy);
        *f_pulPixelHeight      = MagickGetImageHeight(f_ImgMagickTextRenderer->ImageCopy);
        *f_pulPixelSizeInBytes = ImageDataSize;
    }
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocImageMagickTextRendererReleaseRenderedPixels

Description:    Render a string in an RGB pixel buffer

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void OctVocImageMagickTextRendererReleaseRenderedPixels(
    tPOCTVOCSAMPLES_IM_TXT_CTX   f_ImgMagickTextRenderer,
    unsigned char              * f_pbyRgbPixels)
{
    if( f_ImgMagickTextRenderer->ImageCopy != NULL )
    {
        /*
         * Release resources
         */
        MagickRelinquishMemory(f_pbyRgbPixels);
        CloseMagickWand(f_ImgMagickTextRenderer->ImageCopy);
        f_ImgMagickTextRenderer->ImageCopy = NULL;
    }
}

#endif //cOCTVOCSAMPLES_IMAGE_MAGIK_AVAILABLE