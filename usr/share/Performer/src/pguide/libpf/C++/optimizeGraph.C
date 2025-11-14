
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

// Includes ////////////////////////////

#include <stdlib.h>

#include <Performer/pf.h>
#include <Performer/pfdu.h>
#include <Performer/pf/pfNode.h>

#ifdef WIN32
#define strcasecmp _stricmp
#endif

// Functions ///////////////////////////

void usage(char **argv)
{
    printf("Usage:\n");
    printf("    %s <inputFile> <outputFile> [options]\n\n", argv[0]);
    printf("    Options:\n");
    printf("      Optimization Flags\n");
    printf("        -aggressive         Enables most aggressive optimizations.\n");
    printf("        -conservative       Enables only safest optimizations.\n");
    printf("        -indexedtris        Enables output to indexed triangles.\n\n");
    
    printf("        -join               Enables merging triangle strips.\n");
    printf("        -nojoin             Disables merging triangle strips.\n");
    printf("        -cachereuse         Reorder strips to maximize cache reuse.\n");
    printf("        -reducedegens       Reorder strips to reduce degnerate triangles.\n");
    printf("        -noreorder          Don't reorder strips for merging.\n");
    printf("        -cachelength <int>  Specify size of GPU cache for merging.\n\n");
    
    printf("      Spatialization Flags\n");
    printf("        -breakup            Enables breaking up large geometry.\n");
    printf("        -nobreakup          Disables breaking up geometry.\n");
    printf("        -spatialize         Enables octree spatialization of scene graph.\n");
    printf("        -nospatialize       Disables spatialization of graph.\n");
    printf("        -octree <int>       Set number of octree levels for spatialization.\n\n");
    
    printf("      Output Flags\n");
    printf("        -geoarray           Force output geometry to be pfGeoArrays.\n");
    printf("        -geoset             Force output geometry to be pfGeoSets.\n");
    printf("        -indexed            Output indexed geometry.\n");
    printf("        -unindexed          Output unindexed geometry.\n\n");
}

int main(int argc, char **argv)
{
    pfNode *root, *newRoot;

    char inputFile[PF_MAXSTRING], outputFile[PF_MAXSTRING];
    unsigned int cacheLength, octreeLevels, maxStripLength, flags;
    int loop;
    
    // Read in command line arguments
    if (argc < 3)
    {
    	usage(argv);
    	return 0;
    }
    
    cacheLength = 0;
    
    octreeLevels = 1;
    maxStripLength = 0;
    
    flags = PFD_OPTIMIZE_CONSERVATIVE;
    
    for (loop = 3; loop < argc; loop ++)
    {
    	if (strcasecmp(argv[loop], "-aggressive") == 0)
	    flags = PFD_OPTIMIZE_AGGRESSIVE;
	else if (strcasecmp(argv[loop], "-conservative") == 0)
	    flags = PFD_OPTIMIZE_CONSERVATIVE;
	else if (strcasecmp(argv[loop], "-indexedtris") == 0)
	    flags = PFD_OPTIMIZE_INDEXED_TRIS;
	    
    	else if (strcasecmp(argv[loop], "-join") == 0)
	    flags |= PFD_MERGE_TRISTRIPS;
	else if (strcasecmp(argv[loop], "-nojoin") == 0)
	    flags &= ~PFD_MERGE_TRISTRIPS;
	else if (strcasecmp(argv[loop], "-cachereuse") == 0)
	{
	    flags |= PFD_REORDER_CACHE_REUSE;
	    flags &= ~PFD_REORDER_REDUCE_DEGENERATES;
	}
	else if (strcasecmp(argv[loop], "-reducedegens") == 0)
	{
	    flags &= ~PFD_REORDER_CACHE_REUSE;
	    flags |= PFD_REORDER_REDUCE_DEGENERATES;
	}
	else if (strcasecmp(argv[loop], "-noreorder") == 0)
	{
	    flags &= ~PFD_REORDER_CACHE_REUSE;
	    flags &= ~PFD_REORDER_REDUCE_DEGENERATES;
	}
	else if (strcasecmp(argv[loop], "-cachelength") == 0)
	{
	    cacheLength = atoi(argv[loop + 1]);
	    loop ++;
	}
	
	else if (strcasecmp(argv[loop], "-breakup") == 0)
	    flags |= PFD_BREAKUP_GEOSETS;
	else if (strcasecmp(argv[loop], "-nobreakup") == 0)
	    flags &= ~PFD_BREAKUP_GEOSETS;
	else if (strcasecmp(argv[loop], "-spatialize") == 0)
	    flags |= PFD_SPATIALIZE_GRAPH;
	else if (strcasecmp(argv[loop], "-nospatialize") == 0)
	    flags &= ~PFD_SPATIALIZE_GRAPH;
	else if (strcasecmp(argv[loop], "-octree") == 0)
	{
	    octreeLevels = atoi(argv[loop + 1]);
	    loop ++;
	}
	else if (strcasecmp(argv[loop], "-striplength") == 0)
	{
	    maxStripLength = atoi(argv[loop + 1]);
	    loop ++;
	}
	
	else if (strcasecmp(argv[loop], "-geoset") == 0)
	    flags |= PFD_OUTPUT_GEOSETS;
	else if (strcasecmp(argv[loop], "-geoarray") == 0)
	    flags |= PFD_OUTPUT_GEOARRAYS;
	else if (strcasecmp(argv[loop], "-indexed") == 0)
	    flags |= PFD_OUTPUT_INDEXED;
	else if (strcasecmp(argv[loop], "-unindexed") == 0)
	    flags &= ~PFD_OUTPUT_INDEXED;
	    
	else
	{
	    pfNotify(PFNFY_WARN, PFNFY_PRINT, 
	    	"Unsupported option:  %s\n", argv[loop]);
	    usage(argv);
	    return 0;
	}
    }

    strcpy(inputFile, argv[1]);
    strcpy(outputFile, argv[2]);

    // Load in scene graph
    pfInit();	
    pfdInitConverter(inputFile);
    pfdInitConverter(outputFile);

    pfConfig();
    
    root = pfdLoadFile(inputFile);
    
    if (root == NULL)
    {
    	pfNotify(PFNFY_FATAL, PFNFY_USAGE, 
	    "Input graph was not found.  Quitting.");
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
    
    // Save new scene graph
    pfdStoreFile(newRoot, outputFile);
}

