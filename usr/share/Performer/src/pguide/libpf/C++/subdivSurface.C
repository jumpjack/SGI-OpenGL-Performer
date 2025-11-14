//
// Copyright 1995, Silicon Graphics, Inc.
// ALL RIGHTS RESERVED
//
// This source code ("Source Code") was originally derived from a
// code base owned by Silicon Graphics, Inc. ("SGI")
// 
// LICENSE: SGI grants the user ("Licensee") permission to reproduce,
// distribute, and create derivative works from this Source Code,
// provided that: (1) the user reproduces this entire notice within
// both source and binary format redistributions and any accompanying
// materials such as documentation in printed or electronic format;
// (2) the Source Code is not to be used, or ported or modified for
// use, except in conjunction with OpenGL Performer; and (3) the
// names of Silicon Graphics, Inc.  and SGI may not be used in any
// advertising or publicity relating to the Source Code without the
// prior written permission of SGI.  No further license or permission
// may be inferred or deemed or construed to exist with regard to the
// Source Code or the code base of which it forms a part. All rights
// not expressly granted are reserved.
// 
// This Source Code is provided to Licensee AS IS, without any
// warranty of any kind, either express, implied, or statutory,
// including, but not limited to, any warranty that the Source Code
// will conform to specifications, any implied warranties of
// merchantability, fitness for a particular purpose, and freedom
// from infringement, and any warranty that the documentation will
// conform to the program, or any warranty that the Source Code will
// be error free.
// 
// IN NO EVENT WILL SGI BE LIABLE FOR ANY DAMAGES, INCLUDING, BUT NOT
// LIMITED TO DIRECT, INDIRECT, SPECIAL OR CONSEQUENTIAL DAMAGES,
// ARISING OUT OF, RESULTING FROM, OR IN ANY WAY CONNECTED WITH THE
// SOURCE CODE, WHETHER OR NOT BASED UPON WARRANTY, CONTRACT, TORT OR
// OTHERWISE, WHETHER OR NOT INJURY WAS SUSTAINED BY PERSONS OR
// PROPERTY OR OTHERWISE, AND WHETHER OR NOT LOSS WAS SUSTAINED FROM,
// OR AROSE OUT OF USE OR RESULTS FROM USE OF, OR LACK OF ABILITY TO
// USE, THE SOURCE CODE.
// 
// Contact information:  Silicon Graphics, Inc., 
// 1600 Amphitheatre Pkwy, Mountain View, CA  94043, 
// or:  http://www.sgi.com
//
//
// subdivSurface.C: example of a subdivision surface
//



#include <stdlib.h>

#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pf/pfNode.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pr/pfLight.h>
#include <Performer/pf/pfSubdivSurface.h>

#include <Performer/pfutil.h>
#include <Performer/pfdu.h>

static int method         = PFSB_CATMULL_CLARK;
static int subdivLevel    = 2;
static int maxHeight      = -1;
static int GPUsubdivision = 0;
static int useGeoArrays   = 0;
static int noCreases      = 0;
static char *fileName     = NULL;

/*************************************************************************/
static void
OpenPipeWin(pfPipeWindow *pw)
{
    int constraints[] = {
	//PFFB_DOUBLEBUFFER,
	PFFB_RGBA,
	PFFB_RED_SIZE, 8, 
	PFFB_GREEN_SIZE, 8, 
	PFFB_BLUE_SIZE, 8, 
	PFFB_ALPHA_SIZE, 8, 
	//PFFB_STENCIL_SIZE, 0, 
#ifndef __linux__
	PFFB_DEPTH_SIZE, 15, 
	//PFFB_SAMPLES, 0,    
	//GLX_SAMPLE_BUFFERS_SGIS ,0,
#endif
	NULL};
    
    pw->chooseFBConfig(constraints);

    pw->open();
    
    int rgb_bits;
    pw->query(PFQWIN_RGB_BITS, &rgb_bits);
    printf("RGB bits: %d\n", rgb_bits);
    pw->query(PFQWIN_ALPHA_BITS, &rgb_bits);
    printf("Alpha bits: %d\n", rgb_bits);

    int stencil_bits = -1;
    pw->query(PFQWIN_STENCIL_BITS, &stencil_bits);
    printf("Stencil bits: %d\n", stencil_bits);
    
    // create a light source in the "south-west" (QIII) 
    pfLight *Sun = new pfLight();
    Sun->setPos(-0.3f, -0.3f, 1.0f, 0.0f);
}

/***************************************************************************/
static void Usage(void)
{
    pfNotify(PFNFY_FATAL, PFNFY_USAGE, 
	     "USAGE: subdivSurface file options\n"
	     "  -sb 0/1   subdivision method (0 Catmull-Clark - default, 1 Loop)\n"
	     "  -lev N    subdivision level (default is 2)\n"
	     "  -gpu 0/1  enable subdivision on GPU (off by default)\n"
	     "  -geoa 0/1 use pfGeoArrays (off by default)\n"
	     "  -cr   0/1 creases on or off\n"
	     "  -eps  F   floating point value used to compare vertices (default is 1e-6)\n"
	     "  -out  S   save resulting pfSubdivSurface to file S\n"
	     "  -h    N   maximum height (of data in sw or Pbuffer in hw)\n"
	     );
}

/***************************************************************************/
static int
docmdline(int argc, char *argv[])
{
    int i, found;

    if(argc <= 1) {
	Usage();
	exit(-1);
    }

    i = 1;

    // count file names, if any
    while(i<argc && argv[i][0] != '-')
	i++;
    found = i-1;

    if(found != 1 && argc == 1) {
	Usage();
	exit(1);
    }

    /* process commmand line args */
    for (; i < argc; ++i) {
	if (!strcmp("-sb", argv[i]))
	{
	    if(atoi(argv[++i]) != 0)
		method = PFSB_LOOP;
	    else
		method = PFSB_CATMULL_CLARK;
	}
	else if (!strcmp("-lev", argv[i]))
	{
	    subdivLevel = atoi(argv[++i]);
	}
	else if (!strcmp("-gpu", argv[i]))
	{
	    GPUsubdivision = atoi(argv[++i]);
	}
	else if (!strcmp("-geoa", argv[i]))
	{
	    useGeoArrays = atoi(argv[++i]);
	}
	else if (!strcmp("-cr", argv[i]))
	{
	    noCreases = !atoi(argv[++i]);
	}
	else if (!strcmp("-out", argv[i]))
	{
	    fileName = argv[++i];
	}
	else if (!strcmp("-h", argv[i]))
	{
	    maxHeight = atoi(argv[++i]);
	}
	else {
	    printf("\nUnknown option: %s\n\n", argv[i]);
 	    Usage();
	    exit(1);
	}
    }
	
    return found;
}

/*************************************************************************/
int
main (int argc, char *argv[])
{
    float t = 0.0f;
    int  found;

    found = docmdline(argc, argv);

    // Initialize Performer
    pfInit();
    
    // Use default multiprocessing mode based on number of
    // processors.
    //
    pfMultiprocess( PFMP_DEFAULT );			
    
    // Load all loader DSO's before pfConfig() forks 
    pfdInitConverter(argv[1]);
    if(fileName)
	pfdInitConverter(fileName);

    // initiate multi-processing mode set in pfMultiprocess call 
    // FORKs for Performer processes,  CULL and DRAW, etc. happen here.
    //
    pfConfig();			
    
    // Append to Performer search path, PFPATH, files in 
    //	    /usr/share/Performer/data */
     pfFilePath(".:/usr/share/Performer/data");
    
    pfNode *root = pfdLoadFile(argv[1]);
    if (root == NULL)
    {
	pfExit();
	exit(-1);
    }
    
    // Attach loaded file to a new pfScene
    pfScene *scene = new pfScene;

    pfSubdivSurface *subdivSurface = new pfSubdivSurface;

    pfMesh *mesh = new pfMesh;
    if(method == PFSB_LOOP)
	mesh->setFlags(PFM_FLAG_TRIANGULATE, 1);
    //mesh->setVal(PFM_EPSILON, 1e-8); //test

    pfdAddNodeToMesh(root, mesh, 0); //part 0

    subdivSurface->setVal(PFSB_SUBDIVISION_LEVEL, subdivLevel);
    subdivSurface->setVal(PFSB_SUBDIVISION_METHOD, method); 
    if(maxHeight > 1)
    {
	if(GPUsubdivision)
	    subdivSurface->setVal(PFSB_MAX_PBUFFER_HEIGHT, maxHeight);
	else
	    subdivSurface->setVal(PFSB_MAX_DATA_HEIGHT_SW, maxHeight); 
    }
    subdivSurface->setFlags(PFSB_GPU_SUBDIVISION, GPUsubdivision); 
    subdivSurface->setFlags(PFSB_USE_GEO_ARRAYS, useGeoArrays);

    if(noCreases)
    {
	subdivSurface->setFlags(PFM_FLAG_CREASES_BETWEEN_PARTS, 0); //test
	subdivSurface->setFlags(PFM_FLAG_CREASES_BETWEEN_GEOSTATES, 0); //test
    }

    subdivSurface->setMesh(mesh);

    scene->addChild(subdivSurface);
    
    // Create a pfLightSource and attach it to scene
    // set light source
    pfLightSource *ls = new pfLightSource;
    ls->setPos(-0.3f, -0.6f, 1.0f, 0.0f);
    scene->addChild(ls);
    
    
    // Configure and open GL window
    pfPipe *p = pfGetPipe(0);
    pfPipeWindow *pw = new pfPipeWindow(p);
    pw->setWinType(PFPWIN_TYPE_X);
    pw->setName("OpenGL Performer");
    pw->setOriginSize(0,0,500,500);
#if 1
    pw->open();
#else
    pw->setConfigFunc(OpenPipeWin);
    pw->config();
#endif
    
    // Create and configure a pfChannel.
    pfChannel *chan = new pfChannel(p);
    chan->setScene(scene);
    chan->setFOV(45.0f, 0.0f);
    
    
    // determine extent of scene's geometry
    pfSphere bsphere;
    root->getBound(&bsphere);
    //printf("Bsphere = %g, %g, %g, rad %g\n", bsphere.center[0], bsphere.center[1], bsphere.center[2], bsphere.radius);

    chan->setNearFar(1.0f, 10.0f * bsphere.radius);

    if(fileName)
	pfdStoreFile(subdivSurface, fileName);

    // Simulate for twenty seconds.
    while (1)
    {
	pfCoord	   view;
	float      s, c;
	
	// Go to sleep until next frame time.
	pfSync();		
	
	// Initiate cull/draw for this frame.
	pfFrame();
	
	// Compute new view position.
	t = pfGetTime();
	pfSinCos(45.0f*t, &s, &c);
	view.hpr.set(45.0f*t, -10.0f, 0);
	view.xyz.set(4.0f * bsphere.radius * s + bsphere.center[0], 
		     -4.0f * bsphere.radius *c + bsphere.center[1], 
		     0.75f * bsphere.radius + bsphere.center[2]);
	chan->setView(view.xyz, view.hpr);
    }
    
    // Terminate parallel processes and exit
    pfExit();
    return 0;
}
