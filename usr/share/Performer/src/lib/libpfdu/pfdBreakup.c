/*
 * Copyright 1995,2004 Silicon Graphics, Inc.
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
 * pfdBreakup.c
 *
 * $Revision: 1.25 $
 * $Date: 2004/09/22 20:39:18 $
 *
 * Input: Geodes with geoSets and geoArrays
 *	Input is NOT deleted, this is left to the caller
 * 
 * Output: 
 *      1: The root of a subgraph
 *      2: The subgraph is octree-like, with geodes
 *         of no larger than geodeSize and strips no longer 
 *         than stripLength.
 */

#ifdef mips
#include <bstring.h>
#else
#include <string.h>
#endif

#include <Performer/pf.h>
#include <Performer/pfdu.h>
#include <Performer/pfdu-DLL.h>

extern PFDUDLLEXPORT pfNode *
pfdBreakup(pfGeode *geode, float geodeSize, int stripLength, int geodeChild)
{
    pfSphere bound;
    float divisor, resolution;
    unsigned int octreeLevels;
    
    pfNotify(PFNFY_WARN, PFNFY_USAGE, 
	"pfdBreakup() is now deprecated.");
    pfNotify(PFNFY_WARN, PFNFY_MORE, 
	"Calling pfdSpatializeGraph(geode, geodeSize, stripLength, ");
    pfNotify(PFNFY_WARN, PFNFY_MORE, 
	"    PFD_BREAKUP_GEOSETS | PFD_SPATIALIZE_GRAPH) instead,");
    pfNotify(PFNFY_WARN, PFNFY_MORE, 
	"and ignoring geodeChild parameter.");
    pfNotify(PFNFY_WARN, PFNFY_MORE, 
    	"Check pfdOptimizeGraph man pages for more information.");
    
    /* Compute octree levels. */
    if (geodeSize > 0.0001f)
    {
    	pfGetNodeBSphere(geode, &bound);
    	divisor = 2.0f * bound.radius / geodeSize;
    	
	octreeLevels = 1;
	resolution = 1.0f;

	while (resolution < divisor)
	{
    	    resolution *= 2.0f;
	    octreeLevels ++;    
	}
    }
    else
    	octreeLevels = 1;
    
    return (pfdSpatializeGraph(geode, octreeLevels, 
    	(unsigned int) stripLength, 
	PFD_BREAKUP_GEOSETS | PFD_SPATIALIZE_GRAPH));
}

