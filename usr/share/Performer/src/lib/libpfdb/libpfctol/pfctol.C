/*
 * Copyright 1996, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * This source code ("Source Code") was originally derived from a
 * code base owned by Silicon Graphics, Inc. ("SGI")
 * 
 * LICENSE: SGI grants the user ("Licensee") permission to reproduce,
 * distribute, and create derivative works from this Source Code,
 * provided that: (1) the user reproduces this entire notice within
 * both source and binary format redistributions and any accompanying
 * materials such as documentation in printed or electronic format;
 * (2) the Source Code is not to be used, or ported or modified for
 * use, except in conjunction with OpenGL Performer; and (3) the
 * names of Silicon Graphics, Inc.  and SGI may not be used in any
 * advertising or publicity relating to the Source Code without the
 * prior written permission of SGI.  No further license or permission
 * may be inferred or deemed or construed to exist with regard to the
 * Source Code or the code base of which it forms a part. All rights
 * not expressly granted are reserved.
 * 
 * This Source Code is provided to Licensee AS IS, without any
 * warranty of any kind, either express, implied, or statutory,
 * including, but not limited to, any warranty that the Source Code
 * will conform to specifications, any implied warranties of
 * merchantability, fitness for a particular purpose, and freedom
 * from infringement, and any warranty that the documentation will
 * conform to the program, or any warranty that the Source Code will
 * be error free.
 * 
 * IN NO EVENT WILL SGI BE LIABLE FOR ANY DAMAGES, INCLUDING, BUT NOT
 * LIMITED TO DIRECT, INDIRECT, SPECIAL OR CONSEQUENTIAL DAMAGES,
 * ARISING OUT OF, RESULTING FROM, OR IN ANY WAY CONNECTED WITH THE
 * SOURCE CODE, WHETHER OR NOT BASED UPON WARRANTY, CONTRACT, TORT OR
 * OTHERWISE, WHETHER OR NOT INJURY WAS SUSTAINED BY PERSONS OR
 * PROPERTY OR OTHERWISE, AND WHETHER OR NOT LOSS WAS SUSTAINED FROM,
 * OR AROSE OUT OF USE OR RESULTS FROM USE OF, OR LACK OF ABILITY TO
 * USE, THE SOURCE CODE.
 * 
 * Contact information:  Silicon Graphics, Inc., 
 * 1600 Amphitheatre Pkwy, Mountain View, CA  94043, 
 * or:  http://www.sgi.com
*/

/*
 * pfctol.C - ".ctol" pseudo-loader.
 *
 * To load a file and tessellate it with given ctol, say:
 *	perfly <filename>.<ctol>.ctol
 * Also works with the ".rot" and ".scale" pseudo-loaders.
 *
 * You can also specify a leading + before the ctol value
 * in order to clear existing tessellations.
 *
 * Last but not least, when storing files you can setup the
 * appropriate pfbConverterMode which will prevent higher level
 * curve & surface information being stored by specifying a '~'
 * character in the filename:
 *
 *	pfconv surfaces.pfb geodesOnly.pfb.~.ctol
 *
 * Don't worry, the number can have decimal points (but don't
 * use exponential notation).
 *
 */

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

#ifdef WIN32
#include <windows.h>
#include <limits.h>

#ifndef PFSTATICLIB
#define PFPFB_DLLEXPORT __declspec(dllexport)
#else
#define PFPFB_DLLEXPORT /**/
#endif
#else
#define PFPFB_DLLEXPORT

#endif /* WIN32 */

#include <Performer/pf/pfSCS.h>
#include <Performer/pf/pfTessParaSurfaceAction.h>
#include <Performer/pf/pfTopo.h>
#include <Performer/pfdu.h>
#include <Performer/pfdb/pfpfb.h>
#ifdef __linux__
#include <limits.h>
#endif

extern "C" PFPFB_DLLEXPORT
int pfdStoreFile_ctol(pfNode *root,const char *fileName)
{
  char *copiedFilename = strdup(fileName);
  char *lastdot;
  int dontSaveReps = 0;

  lastdot = strrchr( copiedFilename, '.' ) ;
  if( lastdot == NULL )
  {
    free( copiedFilename ) ;
    return NULL ;
  }

  *lastdot = '\0'; 
  
  char *beforelastdot = strrchr( copiedFilename, '.' ) ;
  if( beforelastdot == NULL )
  {
    free( copiedFilename ) ;
    return NULL ;
  }

  char x = *beforelastdot;
  *beforelastdot = '\0';

  if ( beforelastdot[1] == '~' )
    dontSaveReps = 1 ;

  int oldSaveRepMode = pfdGetConverterMode( ".pfa", PFPFB_DISABLE_REP_SAVE ) ;
  if( dontSaveReps )
  {
    pfdConverterMode( ".pfb", PFPFB_DISABLE_REP_SAVE, 1 ) ;
    pfNotify( PFNFY_NOTICE,PFNFY_PRINT,
	     "Disabling custom save for file %s",copiedFilename);
    pfNotify( PFNFY_NOTICE,PFNFY_MORE,
	     "pfParaSurfaces will be saved as pfGeodes without higher "
	     "level info.");
  }

  int retValue = pfdStoreFile( root, copiedFilename ) ;

  if ( dontSaveReps != oldSaveRepMode )
    pfdConverterMode( ".pfb", PFPFB_DISABLE_REP_SAVE, oldSaveRepMode ) ;

  free( copiedFilename ) ;
  
  return retValue ;
}

extern "C" PFPFB_DLLEXPORT pfNode *
pfdLoadFile_ctol(char *fileName)
{
  char  *copiedFilename = strdup( fileName ) ;
  float ctol = -1.0;
  char  *lastdot;
  int   forceRetessellation = 0;
  int   dontSaveReps = 0;

  lastdot = strrchr( copiedFilename, '.' ) ;

  if ( lastdot == NULL )
  {
    free( copiedFilename ) ;
    return NULL ;
  }

  *lastdot = '\0'; 

  char *beforelastdot = strrchr( copiedFilename, '.' ) ;

  if ( beforelastdot == NULL )
  {
    free( copiedFilename ) ;
    return NULL ;
  }

  char x = *beforelastdot ;
  *beforelastdot = '\0' ;

  char isDecimal = copiedFilename[ strlen( copiedFilename ) -1 ] ;

  int offset = 0 ;

  if ( isDecimal >= '0' && isDecimal <= '9' )
  {
    offset = 0 ;
    char *anotherDot = strrchr( copiedFilename, '.' ) ;

    if ( !anotherDot )
    {
      free( copiedFilename ) ;
      return NULL ;
    }

    *beforelastdot = x ;
    anotherDot++ ;

    if ( anotherDot[0] == '+' )
    {
      forceRetessellation = 1 ;
      offset++ ;
    }

    sscanf( anotherDot+offset, "%g", &ctol ) ;

    copiedFilename[ strlen(copiedFilename) - strlen(anotherDot) - 1 ] = '\0' ;
  }
  else
  {
    offset = 1 ;

    if ( beforelastdot[1] == '+' )
    {
      offset++ ;
      forceRetessellation = 1 ;
    }

    sscanf( beforelastdot+offset, "%g", &ctol ) ;
  }

  pfNotify( PFNFY_INFO, PFNFY_PRINT, "Loading file '%s'.\n", copiedFilename ) ;

  pfGroup *child = (pfGroup *)pfdLoadFile( copiedFilename ) ;

  if ( child && ctol > 0 )
  {
    pfTessParaSurfaceAction *act = new pfTessParaSurfaceAction() ;
    act -> setChordalDevTol( ctol ) ;

    pfNotify( PFNFY_INFO, PFNFY_PRINT, "Setting ctol to %g", ctol ) ;

    if ( forceRetessellation )
    {
      pfNotify( PFNFY_INFO,PFNFY_MORE,"Forcing retessellation to occur" ) ;
      pfdClearTessellation( child ) ;
    }

    pfdTessellateGeometry( child, act ) ;
    pfDelete( act ) ;
  }


  pfNotify( PFNFY_INFO, PFNFY_PRINT, "Tessellated file '%s'", copiedFilename ) ;

  free( copiedFilename ) ;

  return child ;
}
