/*
 * pfdConvertToGeoArrays.C
 *
 * Functions for converting geoSets to geoArrays.
 *
 * Copyright 2003,2004, Silicon Graphics, Inc.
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

#include <Performer/pfdu.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <Performer/pf/pfGroup.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pr/pfGeoArray.h>

#include "pfdOptimizeGraph.h"

/**************************************************************************/
extern "C"
PFDUDLLEXPORT pfGeoArray *pfdConvertGeoSetToGeoArray(pfGeoSet *gset, 
    int flags)
{
    _pfdUniqueVertexGeometry *geometry;
    pfList *geoArrayList;
    
    geometry = new _pfdUniqueVertexGeometry(gset);
    
    if (flags & PFD_CONVERT_TO_INDEXED_GEOARRAYS)
    {
    	geometry->unstrip();
	geometry->setIndexMode(TRUE);
    }
    else
    	geometry->setIndexMode(FALSE);
    
    geoArrayList = geometry->makeGeoArrays();

    //
    // geometry optimizaer struct is not needed any more
    //
    delete geometry;
    
    if (geoArrayList->getNum() != 1)
    {
    	pfNotify(PFNFY_DEBUG, PFNFY_PRINT, 
	    "pfdConvertGeoSetToGeoArray -- geoArrayList length = %d\n", 
	    geoArrayList->getNum()); 
    }
    
    return (pfGeoArray*) (geoArrayList->get(0));
}

/************************************************************************/
extern "C"
PFDUDLLEXPORT void pfdConvertNodeGeoSetsToGeoArrays(pfNode *node, int flags)
{
    pfGeode *geode;
    pfGeoSet *gset;
    pfGeoArray *geoa;
    
    int num_children, i;

    // check for geode
    if (node->isExactType(pfGeode::getClassType()))
    {
        geode = (pfGeode *) node;
        int num_sets = geode->getNumGSets();

        for(i = 0; i < num_sets; i++)
        {
	    gset = geode->getGSet(i);
	    geoa = pfdConvertGeoSetToGeoArray(gset, flags);
	    
	    if (geoa)
	    {
		geode->replaceGSet(gset, geoa);

		// we should we delete the geoset, but not its data
		// This should work, right?
		if (pfGetRef(gset) == 0)
		    pfDelete(gset);
	    }
        }
    }
    else
    {   
	// descend if group
	if( node->isOfType(pfGroup::getClassType()))
	{
            num_children = ((pfGroup *)node)->getNumChildren();

	    // traverse all chidren
	    for (i = 0 ; i < num_children ; i ++)
	    {
		pfdConvertNodeGeoSetsToGeoArrays(((pfGroup *)node)->getChild(i), 
		    flags);
	    }
	}
    }
}

