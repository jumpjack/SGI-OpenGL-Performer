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
 * pf.h		Include file for Performer rapid prototyping library.
 *
 * $Revision: 1.1 $
 * $Date: 2002/12/08 03:35:21 $
 *
 */

#ifndef __PFV_H__
#define __PFV_H__

/* 
 * When compiling with C++, the following options are available:
 *	
 *	Default			   -> use C++ API/types
 *	#define PF_C_API 1         -> augment C++ API with C API
 *	#define PF_CPLUSPLUS_API 0 -> do not use C++ API/types
 */

/* Default enables C++ API for C++ compiles */
#ifndef PF_CPLUSPLUS_API
#ifdef __cplusplus
#define PF_CPLUSPLUS_API 1 /* enable C++ API, types */
#else
#define PF_CPLUSPLUS_API 0 /* do not enable C++ API, types */
#endif
#endif

/* Default only enables C API if not using C++ API */
#ifndef PF_C_API
#define PF_C_API !PF_CPLUSPLUS_API 
#endif

#if PF_CPLUSPLUS_API

class pfvDisplayMngr;
class pfvDispPipe;
class pfvDispPWin;
class pfvDispChan;
class pfvDispView;

#else

typedef struct _pfvDisplayMngr	pfvDisplayMngr;
typedef struct _pfvDispPipe	pfvDispPipe;
typedef struct _pfvDispPWin	pfvDispPWin;
typedef struct _pfvDispChan	pfvDispChan;
typedef struct _pfvDispView	pfvDispView;

#endif /* PF_CPLUSPLUS_API */


#if PF_C_API

/*
 * ----------------------------- C API --------------------------------
 */


extern DLLEXPORT int			pfvGetDisplayMngrNumPipes(void);
extern DLLEXPORT int			pfvGetDisplayMngrNumChans(void);
extern DLLEXPORT int			pfvGetDisplayMngrNumPWins(void);
extern DLLEXPORT pfvDispChan*		pfvGetDisplayMngrChan(int i);
extern DLLEXPORT pfvDispPWin*		pfvGetDisplayMngrPWin(int i);

extern DLLEXPORT pfChannel*		pfvGetDispChanHandle(pfvDispChan* chan);

extern DLLEXPORT pfPipeWindow*		pfvGetDispPWinHandle(pfvDispPWin* pwin);



#endif /* PF_C_API */

/************************************************************/

#endif /* !__PFV_H__ */
