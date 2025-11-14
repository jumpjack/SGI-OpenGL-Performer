/*
 * Copyright 1995, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * UNPUBLISHED -- Rights reserved under the copyright laws of the United
 * States.   Use of a copyright notice is precautionary only and does not
 * imply publication or disclosure.
 *
 * U.S. GOVERNMENT RESTRICTED RIGHTS LEGEND:
 * Use, duplication or disclosure by the Government is subject to restrictions
 * as set forth in FAR 52.227.19(c)(2) or subparagraph (c)(1)(ii) of the Rights
 * in Technical Data and Computer Software clause at DFARS 252.227-7013 and/or
 * in similar or successor clauses in the FAR, or the DOD or NASA FAR
 * Supplement.  Contractor/manufacturer is Silicon Graphics, Inc.,
 * 2011 N. Shoreline Blvd. Mountain View, CA 94039-7311.
 *
 * THE CONTENT OF THIS WORK CONTAINS CONFIDENTIAL AND PROPRIETARY
 * INFORMATION OF SILICON GRAPHICS, INC. ANY DUPLICATION, MODIFICATION,
 * DISTRIBUTION, OR DISCLOSURE IN ANY FORM, IN WHOLE, OR IN PART, IS STRICTLY
 * PROHIBITED WITHOUT THE PRIOR EXPRESS WRITTEN PERMISSION OF SILICON
 * GRAPHICS, INC.
 *
 * pfiv.h 
 *
 *    $Revision: 1.10 $
 *    $Date: 2005/11/11 16:36:03 $
 *
 */

#ifndef __PFIV_H__
#define __PFIV_H__

#ifdef __cplusplus
extern "C" {
#endif

    /*---------------------- Inventor Loader Options -----------------*/

/*
 * Used as the mode argument to 
 * pfdConverterMode() and pfdGetConverterMode() 
 */
#define PFIV_FLATTEN	   	0
#define PFIV_CONVERT_XFORMS	1
#define PFIV_CONVERT_LIGHTS	2
#define PFIV_CONVERT_TWOSIDE	3
#define PFIV_CLEAN	   	4

#ifdef __cplusplus
class SoSeparator;
#else
typedef struct _SoSeparator SoSeparator;
#endif

#ifdef WIN32
#ifdef PFSTATICLIB
#define PFIV_DLLEXPORT __declspec(dllexport)
#else
#ifdef __BUILD_LIBPFDB__
#define PFIV_DLLEXPORT __declspec(dllexport)
#else
#define PFIV_DLLEXPORT __declspec(dllimport)
#endif /* __BUILD_LIBPFDB__ */
#endif
#else
#define PFIV_DLLEXPORT
#endif

PFIV_DLLEXPORT void pfdInitConverter_iv ();
PFIV_DLLEXPORT pfNode* pfdLoadFile_iv (char *fileName);
PFIV_DLLEXPORT pfGroup *pfdConvertFrom_iv(SoSeparator *ivRoot);
PFIV_DLLEXPORT void pfdConverterMode_iv(int mode, int val);
PFIV_DLLEXPORT int pfdGetConverterMode_iv(int mode);

#ifdef __cplusplus
}
#endif

#endif

