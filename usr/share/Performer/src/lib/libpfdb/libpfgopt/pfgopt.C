/*
 * Copyright 2004, Silicon Graphics, Inc.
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
 * 1500 Crittenden Road, Mountain View, CA  94043,
 * or:  http://www.sgi.com
 */

/*
 * pfgopt.c - ".gopt" pseudo-loader.
 *
 * This pseudoloader uses the graph optimization functions 
 * to optimize an input geometry.
 *
 * parameters can be passed in like so:
 *   foo.pfb.<parameters>.gopt
 *   where parameters is a comma separated list of 
 *   keywords (e.g., aggressive) and keyword=value pairs
 *   (e.g., cachelength=12)
 * or with no parameters (foo.pfb.gopt) defaults to 
 * aggressive mode with geoArray output
 */

#include <stdio.h>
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

#include <Performer/pfdu.h>
#include <Performer/pf/pfNode.h>

#ifdef __linux__
#include <limits.h>
#endif

#ifdef WIN32
#define strncasecmp _strnicmp
#define strcasecmp  _stricmp
#endif

#define GOPT_MAX_PARAMETERS 10

extern "C" PFPFB_DLLEXPORT pfNode *
pfdLoadFile_gopt(char *fileName)
{
    pfNode *root, *newRoot;
    
    char parameter[GOPT_MAX_PARAMETERS][PF_MAXSTRING];
    char modelFile[PF_MAXSTRING];
    unsigned int numParameters, length, start, end, paramStart;
    unsigned int cacheLength, octreeLevels, maxStripLength, flags;
    
    int loop;
    
    // Read in command line parameters
    length = strlen(fileName);
    start = 0;
    end = 0;
    
    for (loop = length - 1; loop > 0; loop --)
    {
    	if (fileName[loop] == '.')
	{
	    if (end == 0)
	    	end = loop;
	    else 
	    {
	    	start = loop;
		break;
	    }
	} 
    }
    
    if (end == 0 || start == 0)
    {
    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
	    "Could not load file %s ", fileName);
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "  - incorrect file name format.");
	// Write out correct format and parameters
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "Correct format is:");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "  - foo.ext.gopt");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "       for aggressive optimization to geoArrays, or");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "  - foo.ext.<parameters>.gopt");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "       where parameters is a comma separated list ");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "       containing one or more of the following ");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "       keywords or keyword=value pairs");
	    
        pfNotify(PFNFY_WARN, PFNFY_MORE, "         aggressive");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         conservative");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         indexedtris");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         merge");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         nomerge");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         staticswitches");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         staticlods");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         staticsequences");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         strip");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         unstrip");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         join");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         nojoin");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         cachereuse");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         reducedegens");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         noreorder");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         cachelength=n");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         breakup");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         nobreakup");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         spatialize");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         nospatialize");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         octree=n");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         striplength=n");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         geoset");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         geoarray");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         indexed");
	pfNotify(PFNFY_WARN, PFNFY_MORE, "         unindexed");
	    
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "For more information on the keywords and their uses,");
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "look at the pfdOptimizeGraph man page.");
	
	return NULL;
    }
    
    // Parse area between start and end for parameters.
    numParameters = 1;
    paramStart = start + 1;
    
    for (loop = start + 1; loop < end; loop ++)
    {
    	if (fileName[loop] == ',')
	{
	    strncpy(parameter[numParameters - 1], 
	    	&(fileName[paramStart]), loop - paramStart);
	    parameter[numParameters - 1][loop - paramStart] = '\0';
	    
	    paramStart = loop + 1;
	    numParameters ++;
	}   
    }
    
    strncpy(parameter[numParameters - 1], 
    	&(fileName[paramStart]), end - paramStart);
    parameter[numParameters - 1][end - paramStart] = '\0';
    
    if (numParameters == 1)
    {
    	// Check that this is actually a parameter
	// Could be no parameters (use default..)
    	if ((strcasecmp(parameter[0], "aggressive") != 0)
	    && (strcasecmp(parameter[0], "conservative") != 0)
	    && (strcasecmp(parameter[0], "indexedtris") != 0)
	    && (strcasecmp(parameter[0], "merge") != 0)
	    && (strcasecmp(parameter[0], "nomerge") != 0)
	    && (strcasecmp(parameter[0], "staticswitches") != 0)
    	    && (strcasecmp(parameter[0], "staticlods") != 0)
	    && (strcasecmp(parameter[0], "staticsequences") != 0)
	    && (strcasecmp(parameter[0], "strip") != 0)
	    && (strcasecmp(parameter[0], "unstrip") != 0)
    	    && (strcasecmp(parameter[0], "join") != 0)
	    && (strcasecmp(parameter[0], "nojoin") != 0)
	    && (strcasecmp(parameter[0], "cachereuse") != 0)
	    && (strcasecmp(parameter[0], "reducedegens") != 0)
	    && (strcasecmp(parameter[0], "noreorder") != 0)
	    && (strncasecmp(parameter[0], "cachelength", 11) != 0)
	    && (strcasecmp(parameter[0], "breakup") != 0)
	    && (strcasecmp(parameter[0], "nobreakup") != 0)
	    && (strcasecmp(parameter[0], "spatialize") != 0)
	    && (strcasecmp(parameter[0], "nospatialize") != 0)
	    && (strncasecmp(parameter[0], "octree", 7) != 0)
	    && (strncasecmp(parameter[0], "striplength", 11) != 0)
	    && (strcasecmp(parameter[0], "geoset") != 0)
	    && (strcasecmp(parameter[0], "geoarray") != 0)
	    && (strcasecmp(parameter[0], "indexed") != 0)
	    && (strcasecmp(parameter[0], "unindexed") != 0))
	{
	    numParameters = 0;
	    start = end;
	}
    }
    
    cacheLength = 0;
    
    octreeLevels = 1;
    maxStripLength = 0;
    
    // Set up flags and values based upon preceeding values
    if (numParameters == 0)
    {
    	flags = PFD_OPTIMIZE_AGGRESSIVE
	    & ~PFD_BREAKUP_GEOSETS | PFD_OUTPUT_GEOARRAYS;
    }
    else
    {
    	flags = 0;
    	
	// Determine selected parameters and update flags 
	// or specified value
	for (loop = 0; loop < numParameters; loop ++)
	{
    	    if (strcasecmp(parameter[loop], "aggressive") == 0)
		flags = PFD_OPTIMIZE_AGGRESSIVE;
	    else if (strcasecmp(parameter[loop], "conservative") == 0)
		flags = PFD_OPTIMIZE_CONSERVATIVE;
	    else if (strcasecmp(parameter[loop], "indexedtris") == 0)
		flags = PFD_OPTIMIZE_INDEXED_TRIS;
	    
	    else if (strcasecmp(parameter[loop], "merge") == 0)
	    	flags |= PFD_MERGE_GEOSETS;
	    else if (strcasecmp(parameter[loop], "nomerge") == 0)
	    	flags &= ~PFD_MERGE_GEOSETS;
	    else if (strcasecmp(parameter[loop], "staticswitches") == 0)
	    	flags |= PFD_STATIC_SWITCHES;
	    else if (strcasecmp(parameter[loop], "staticlods") == 0)
	    	flags |= PFD_STATIC_LODS;
	    else if (strcasecmp(parameter[loop], "staticsequences") == 0)
	    	flags |= PFD_STATIC_SEQUENCES;

    	    else if (strcasecmp(parameter[loop], "strip") == 0)
	    {
		flags |= (PFD_STRIP_UNSTRIPPED_PRIMITIVES
		    | PFD_STRIP_STRIPPED_PRIMITIVES);
		flags &= ~PFD_UNSTRIP_STRIPPED_PRIMITIVES;
	    }
	    else if (strcasecmp(parameter[loop], "unstrip") == 0)
	    {
		flags &= ~(PFD_STRIP_UNSTRIPPED_PRIMITIVES
		    | PFD_STRIP_STRIPPED_PRIMITIVES);
		flags |= PFD_UNSTRIP_STRIPPED_PRIMITIVES;
	    }
    	    else if (strcasecmp(parameter[loop], "join") == 0)
		flags |= PFD_MERGE_TRISTRIPS;
	    else if (strcasecmp(parameter[loop], "nojoin") == 0)
		flags &= ~PFD_MERGE_TRISTRIPS;
	    else if (strcasecmp(parameter[loop], "cachereuse") == 0)
	    {
		flags |= PFD_REORDER_CACHE_REUSE;
		flags &= ~PFD_REORDER_REDUCE_DEGENERATES;
	    }
	    else if (strcasecmp(parameter[loop], "reducedegens") == 0)
	    {
		flags &= ~PFD_REORDER_CACHE_REUSE;
		flags |= PFD_REORDER_REDUCE_DEGENERATES;
	    }
	    else if (strcasecmp(parameter[loop], "noreorder") == 0)
	    {
		flags &= ~PFD_REORDER_CACHE_REUSE;
		flags &= ~PFD_REORDER_REDUCE_DEGENERATES;
	    }
	    else if (strncasecmp(parameter[loop], "cachelength", 11) == 0)
		cacheLength = atoi(&(parameter[loop][12]));

	    else if (strcasecmp(parameter[loop], "breakup") == 0)
		flags |= PFD_BREAKUP_GEOSETS;
	    else if (strcasecmp(parameter[loop], "nobreakup") == 0)
		flags &= ~PFD_BREAKUP_GEOSETS;
	    else if (strcasecmp(parameter[loop], "spatialize") == 0)
		flags |= PFD_SPATIALIZE_GRAPH;
	    else if (strcasecmp(parameter[loop], "nospatialize") == 0)
		flags &= ~PFD_SPATIALIZE_GRAPH;
	    else if (strncasecmp(parameter[loop], "octree", 6) == 0)
		octreeLevels = atoi(&(parameter[loop][7]));
	    else if (strncasecmp(parameter[loop], "striplength", 11) == 0)
		maxStripLength = atoi(&(parameter[loop][12]));

	    else if (strcasecmp(parameter[loop], "geoset") == 0)
		flags |= PFD_OUTPUT_GEOSETS;
	    else if (strcasecmp(parameter[loop], "geoarray") == 0)
		flags |= PFD_OUTPUT_GEOARRAYS;
	    else if (strcasecmp(parameter[loop], "indexed") == 0)
		flags |= PFD_OUTPUT_INDEXED;
	    else if (strcasecmp(parameter[loop], "unindexed") == 0)
		flags &= ~PFD_OUTPUT_INDEXED;

	    else
	    {
		pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	    "Unsupported option:  %s\n", parameter[loop]);
	    }
	}
    }

    // Load in scene graph
    strncpy(modelFile, fileName, start);
    modelFile[start] = '\0';
    
    root = pfdLoadFile(modelFile);
    
    if (root == NULL)
    {
    	pfNotify(PFNFY_WARN, PFNFY_USAGE, 
	    "Could not load file %s ", fileName);
	pfNotify(PFNFY_WARN, PFNFY_MORE,
	    "  - model with given filename did not load correctly.");
	return NULL;
    }

    // Optimize graph
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, 
    	"~~~~~~~~~~~~~ Merging Graph ~~~~~~~~~~~~~~~~~~");
    newRoot = pfdMergeGraph(root, flags);
    
    if (root != newRoot)
    {
    	pfDelete(root);
    	root = newRoot;
    }
    
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, 
    	"~~~~~~~~~~~~~ Optimizing Graph ~~~~~~~~~~~~~~~");
    newRoot = pfdStripGraph(root, cacheLength, flags);
    
    if (root != newRoot)
    {
    	pfDelete(root);
    	root = newRoot;
    }
     
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, 
    	"~~~~~~~~~~~~~ Spatializing Graph ~~~~~~~~~~~~~");
    newRoot = pfdSpatializeGraph(root, octreeLevels, maxStripLength, flags);
    
    if (root != newRoot)
    {
    	pfDelete(root);
    	root = newRoot;
    }
    
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, 
    	"~~~~~~~~~~~~~ Optimization Done ~~~~~~~~~~~~~~");
    
    return root;
}




