/*
 * pfdTessellate.c
 *
 * $Revision: 1.7 $
 * $Date: 2005/11/23 23:58:48 $
 *
 * Functions for tessellating parametric surfaces.
 *
 * Copyright 2003, Silicon Graphics, Inc.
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
 */

#include <stdlib.h>
#include <Performer/pf.h>
#include <Performer/pfdu.h>
#include <Performer/pfutil.h>

typedef int (*surfCBFunc)(pfParaSurface *,void *);

typedef struct {
  pfTessParaSurfaceAction *action;
  int numNodesProcessed;
  surfCBFunc cbFunc;
  int beginRange, endRange;
  int forceRetessellation;
} pfdTessCBData;

typedef struct {
  pfTopo *topo;
  double cumTime;
  int counter;
  int beginRange, endRange;
} pfdTopoCBData;

/* initialize contents of pfdTessCBData */
static void initializeCBData(pfdTessCBData *cbd,surfCBFunc cbf)
{
  char *range = NULL;

  cbd->numNodesProcessed = 0;
  cbd->cbFunc = cbf;
  cbd->action = NULL;

  range = getenv("PF_TESS_BRANGE");
  if(range)
    cbd->beginRange = atoi(range);
  else
    cbd->beginRange = -1;

  range = getenv("PF_TESS_ERANGE");
  if(range)
    cbd->endRange = atoi(range);
  else
    cbd->endRange = -1;

  if(getenv("PF_FORCE_RETESSELLATION"))
    cbd->forceRetessellation = 1;
  else
    cbd->forceRetessellation = 0; 
}

/* ARGSUSED */
static int removeTessellation(pfParaSurface *surf,void *data)
{
  pfParaSurfaceClearTessellation(surf);
  return 1;
}

static int tessellateSurface(pfParaSurface *surf,pfdTessCBData *cbd)
{
  int numGSets = pfGetNumGSets((pfGeode *)surf);
  pfTessellateAction *act = (pfTessellateAction *)cbd->action;
  int oldNumTris = pfGetTessellateActionTriangleCount(act), totNum;

  if ( numGSets )
  {
    if( cbd -> forceRetessellation == 0 )
      return 0 ;
    else 
      removeTessellation( surf, cbd -> action ) ;
  }

  /* finally tessellate the surface */
  pfTessParaSurfaceActionTessellator( cbd -> action, surf ) ;

  /* and spew out some statistics */
  totNum = pfGetTessellateActionTriangleCount( act ) ;
  pfNotify(PFNFY_INFO,PFNFY_MORE,
    "   tess %s surface, id = %d, num tris = %u, tot tris = %u",
    pfGetTypeName(pfGetType(surf)),pfGetParaSurfaceSurfaceId(surf),
    totNum - oldNumTris, totNum ) ;

  return 1;
}

static int surfaceTrav(pfuTraverser *trav)
{	
  int rc = PFTRAV_CONT;

  if ( trav -> node && pfGetMemory( trav -> node ) &&
       pfIsOfType( trav -> node, pfGetParaSurfaceClassType()) )
  {
    pfParaSurface *surf = (pfParaSurface *)trav -> node;
    pfdTessCBData *cbd  = (pfdTessCBData *)trav -> data;
    int       surfaceId = pfGetParaSurfaceSurfaceId( surf ) ;
    int tessellatedSurface = 0;

    if ( cbd == NULL || cbd -> cbFunc == NULL )
    {
      pfNotify(PFNFY_WARN,PFNFY_PRINT,
	       "Surface traversal function is NULL. Skipping node 0x%x",trav->node);
      return PFTRAV_TERM;
    }

    if ( cbd -> beginRange == -1 && cbd->endRange == -1 )
      tessellatedSurface = (cbd->cbFunc)(surf,cbd);
    else
    if( cbd -> beginRange >= 0 )
    {
      if ( surfaceId >= cbd->beginRange &&
	 ( surfaceId <= cbd->endRange || cbd->endRange == -1 ) )
	tessellatedSurface = (cbd->cbFunc)(surf, cbd);
    }
    else
    if ( cbd->endRange >= 0 )
    {
      if ( surfaceId <= cbd -> endRange )
	tessellatedSurface = (cbd->cbFunc)(surf, cbd);
    }
    
    if ( tessellatedSurface )
      cbd -> numNodesProcessed++;
  }

  return rc;
}

PFDUDLLEXPORT
void pfdTessellateGeometry(pfNode *node,pfTessParaSurfaceAction *action)
{
  pfuTraverser trav;
  double startTime, elapsedTime;
  pfdTessCBData cbd;

  initializeCBData(&cbd, tessellateSurface);
  cbd.action = action;

  if(node == NULL) {
    pfNotify(PFNFY_WARN,PFNFY_USAGE,"pfdTessellateGeometry: NULL pfNode");
    return;
  }
  if(action == NULL) {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,
	     "pfdTessellateGeometry: tessellation action is NULL.");
    return;
  }

  pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfdTessellateGeometry traversal");

  pfuInitTraverser(&trav);

  trav.preFunc = surfaceTrav;
  trav.data = &cbd;

  startTime = pfGetTime();
  pfuTraverse(node, &trav);
  elapsedTime = pfGetTime() - startTime;

  pfNotify(PFNFY_INFO,PFNFY_MORE,"  Elapsed time: %g sec",elapsedTime);
  pfNotify(PFNFY_INFO,PFNFY_MORE,"  Tessellated %d surface(s)",
	   cbd.numNodesProcessed);
}

PFDUDLLEXPORT
void pfdClearTessellation(pfNode *node)
{
  pfuTraverser trav;
  double startTime, elapsedTime;
  pfdTessCBData cbd;
  
  initializeCBData(&cbd, removeTessellation);

  if(node == NULL) {
    pfNotify(PFNFY_WARN,PFNFY_USAGE,"pfdClearTessellation: NULL pfNode");
    return;
  }

  pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfdClearTessellation traversal");

  pfuInitTraverser(&trav);

  trav.preFunc = surfaceTrav;
  trav.data = &cbd;

  startTime = pfGetTime();
  pfuTraverse(node, &trav);
  elapsedTime = pfGetTime() - startTime;

  pfNotify(PFNFY_INFO,PFNFY_MORE,"  Elapsed time: %g sec",elapsedTime);
  pfNotify(PFNFY_INFO,PFNFY_MORE,"  Removed tessellations from %d surface(s)",
	   cbd.numNodesProcessed);
}


static int topoTrav(pfuTraverser *trav)
{	
  int rc = PFTRAV_CONT;

  if ( trav -> node && pfGetMemory( trav -> node ) &&
       pfIsOfType( trav -> node, pfGetParaSurfaceClassType()) )
  {
    pfParaSurface *face = (pfParaSurface *)trav -> node ;
    pfdTopoCBData *cbd  = (pfdTopoCBData *)trav -> data ;

    /* internal range check used to debug tessellators: */
    if ( cbd -> beginRange < 0 ||
       ( cbd -> beginRange <= cbd -> counter &&
	 cbd -> counter    <= cbd -> endRange ) )
    {
      double timerStart = pfGetTime(), time ;

      if ( pfTopoAddSurface( cbd -> topo, face ) )
      {
	pfParaSurfaceCopyBackShadowTrimCurve( face ) ;
	pfTopoBuildTopologyCurSur( cbd -> topo, face ) ;
	time = pfGetTime() - timerStart ;

	cbd->cumTime += time;

	pfNotify( PFNFY_NOTICE,PFNFY_PRINT,
		 "%d = %s, time = %5f ms, cum. = %5f sec, ave = %5f ms",
		 cbd->counter, pfGetTypeName(face),
		 time*1000.0, cbd->cumTime,
		 cbd->counter == 0 ? cbd->cumTime * 1000.0 : cbd->cumTime/(double)cbd->counter*1000.0);
      }

      cbd -> counter++ ;
    }
  }

  return rc ;
}

static
void _pfdTopoCleanSamplePoints(pfTopo *topo)
{
  int i, j, k, numSurfaces = topo ? pfGetTopoSurfaceCount(topo) : 0;
  int trimLoopCount, trimCurveCount;
  pfParaSurface *s;
  pfEdge *e;
  pfCurve2d *c;

  for(i=0; i<numSurfaces; i++)
  {
    s = pfGetTopoSurface(topo, i);
    if(s)
    {
      trimLoopCount = pfGetParaSurfaceTrimLoopCount(s);
      for(j=0; j<trimLoopCount; j++)
      {
	trimCurveCount = pfGetParaSurfaceTrimCurveCount(s, j);
	for(k=0; k<trimCurveCount; k++)
	{
	  e = pfGetParaSurfaceTrimCurve(s, j, k);
	  if(e) 
	  {
	    c = pfGetEdgeContCurve(e);
	    if(c)
	    {
	      /* XXX Alex: for now let's use
	       * pfCurve2d's ::setClosed() method with -1
	       * as a flag to indicate that what we actually
	       * want to do is clean up the cache space
	       * because the nb_cleanUpCacheSpace() is private
	       * and we can't change that until the next major
	       * release without breaking binary compatibility.
	       * Gross. 
	       */
#if (PF_MAJOR_VERSION == 3) && (PF_MINOR_VERSION == 2)
	      pfCurve2dClosed(c, -1);
#else
#error "remove this stuff for Performer 3.3 and use pfCurve2dCleanUpCacheSpace(c) instead"
	      pfCurve2dCleanUpCacheSpace(c);
#endif
	    }
	  }
	}
      }
    }
  }
}

PFDUDLLEXPORT
void pfdBuildTopologyTraverse(pfTopo *topo,pfNode *node)
{
  pfuTraverser trav;
  pfdTopoCBData cbd;
  double startTime, elapsedTime;

  if ( topo == NULL )
  {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,
	     "pfdBuildTopologyTraverse() topo is NULL. Returning.");
    return;
  }

  if ( node == NULL )
  {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,
	     "pfdBuildTopologyTraverse() node is NULL. Returning.");
    return;
  }

  /* add check to avoid repeated build */
  if( pfGetTopoSurfaceCount( topo ) > 0 )
  {
    pfNotify( PFNFY_WARN, PFNFY_USAGE,
	     "Abort pfdBuildTopologyTraverse() because it has been build or loaded from files");
    return;
  }

  pfNotify(PFNFY_INFO,PFNFY_PRINT,"pfdBuildTopologyTraverse traversal");

  pfuInitTraverser( &trav ) ;

  /* initialize cb data */
  cbd.topo       = topo ;
  cbd.cumTime    = 0 ;
  cbd.counter    = 0 ;
  cbd.beginRange = pfGetTopoBeginRange( topo ) ;
  cbd.endRange   = pfGetTopoEndRange  ( topo ) ;

  trav.preFunc = topoTrav ;
  trav.data    = &cbd ;

  startTime = pfGetTime() ;
  pfuTraverse( node, &trav ) ;

  _pfdTopoCleanSamplePoints(topo);

  elapsedTime = pfGetTime() - startTime;

  pfNotify(PFNFY_INFO,PFNFY_MORE,"  Elapsed time: %g sec",elapsedTime);
}
