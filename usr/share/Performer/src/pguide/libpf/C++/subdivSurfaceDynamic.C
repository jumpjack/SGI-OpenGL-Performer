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
// subdivSurfaceDynamic.C: example of an animated subdivision surface
//



#include <stdlib.h>

#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pf/pfNode.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pf/pfSubdivSurface.h>

#include <Performer/pfutil.h>
#include <Performer/pfdu.h>


//
//	Usage() -- print usage advice and exit. This
//      procedure is executed in the application process.
//
static void
Usage (void)
{
    pfNotify(PFNFY_FATAL, PFNFY_USAGE, "Usage: subdivSurfaceDynamic\n");
    exit(1);
}

static pfVec3 *coords;

pfGeoSet *makeCube(void)
{
    pfGeoSet   *gset;
    pfGeoState *gstate;
    int        i;
    float      verts[8][3] =
    {
	{0,0,0},
	{1,0,0},
	{1,0,1},
	{0,0,1},
	{0,1,0},
	{1,1,0},
	{1,1,1},
	{0,1,1},
    };

    gset = new pfGeoSet;

    coords = (pfVec3 *)pfMalloc(sizeof(pfVec3) * 6*4);
    
    i = 0;

    //bottom
    coords[i++] = *(pfVec3*)verts[0];
    coords[i++] = *(pfVec3*)verts[1];
    coords[i++] = *(pfVec3*)verts[2];
    coords[i++] = *(pfVec3*)verts[3];
    
    //front
    coords[i++] = *(pfVec3*)verts[0];
    coords[i++] = *(pfVec3*)verts[4];
    coords[i++] = *(pfVec3*)verts[5];
    coords[i++] = *(pfVec3*)verts[1];
    
    //left
    coords[i++] = *(pfVec3*)verts[0];
    coords[i++] = *(pfVec3*)verts[3];
    coords[i++] = *(pfVec3*)verts[7];
    coords[i++] = *(pfVec3*)verts[4];
    
    //back
    coords[i++] = *(pfVec3*)verts[3];
    coords[i++] = *(pfVec3*)verts[2];
    coords[i++] = *(pfVec3*)verts[6];
    coords[i++] = *(pfVec3*)verts[7];
    
    //right
    coords[i++] = *(pfVec3*)verts[2];
    coords[i++] = *(pfVec3*)verts[1];
    coords[i++] = *(pfVec3*)verts[5];
    coords[i++] = *(pfVec3*)verts[6];
    
    //top
    coords[i++] = *(pfVec3*)verts[5];
    coords[i++] = *(pfVec3*)verts[4];
    coords[i++] = *(pfVec3*)verts[7];
    coords[i++] = *(pfVec3*)verts[6];
    
    gset->setAttr(PFGS_COORD3, PFGS_PER_VERTEX, coords, NULL);
   
    gset->setNumPrims(6);
    gset->setPrimType(PFGS_QUADS);

    gstate = new pfGeoState;
    gstate->setMode(PFSTATE_ENTEXTURE, PF_OFF);
    gstate->setMode(PFSTATE_ENLIGHTING, PF_ON);
    gstate->setMode(PFSTATE_ENWIREFRAME, PF_OFF);
 
    gset->setGState(gstate);

    return gset;
}

void updateCoords(float t)
{
    pfVec3 vert0;
    float val;

    val = fsin(t * 3.0) - 0.5;
    vert0.set(val, val, 0);

    // update all appearances of vertex[0] in coords
    coords[0] = vert0;
    coords[4] = vert0;
    coords[8] = vert0;
}

int
main (int argc, char *argv[])
{
    float   t = 0.0f;
    
    if (argc < 1)
	Usage();
    
    // Initialize Performer
    pfInit();
    
    
    // Use default multiprocessing mode based on number of
    // processors.
    //
    pfMultiprocess( PFMP_DEFAULT );			
    
    // initiate multi-processing mode set in pfMultiprocess call 
    // FORKs for Performer processes,  CULL and DRAW, etc. happen here.
    //
    pfConfig();			
    
    // Attach loaded file to a new pfScene
    pfScene *scene = new pfScene;

    pfSubdivSurface *subdivSurface = new pfSubdivSurface;

    //int method = PFSB_LOOP;
    int method = PFSB_CATMULL_CLARK;

    pfMesh *mesh = new pfMesh;
    if(method == PFSB_LOOP)
	mesh->setFlags(PFM_FLAG_TRIANGULATE, 1);

    pfGeoSet *gset = makeCube();
    mesh->addGeoSet(gset, 0, NULL);  // part 0, no xform (means we can animate)

    subdivSurface->setVal(PFSB_SUBDIVISION_LEVEL, 3);
    subdivSurface->setVal(PFSB_SUBDIVISION_METHOD, (float)method); 
    subdivSurface->setFlags(PFSB_CONTROL_VERTICES_DYNAMIC, 1); 
    subdivSurface->setFlags(PFSB_GPU_SUBDIVISION, 0); 
    subdivSurface->setFlags(PFSB_USE_GEO_ARRAYS, 0);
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
    pw->open();
    
    // Create and configure a pfChannel.
    pfChannel *chan = new pfChannel(p);
    chan->setScene(scene);
    chan->setFOV(45.0f, 0.0f);
    
    
    // determine extent of scene's geometry
    pfSphere bsphere;
    scene->getBound(&bsphere);
    chan->setNearFar(1.0f, 10.0f * bsphere.radius);

    // Simulate for twenty seconds.
    while (t < 20.0f)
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
	view.xyz.set(3.0f * bsphere.radius * s + bsphere.center[0], 
		     -3.0f * bsphere.radius *c + bsphere.center[1], 
		     0.75f * bsphere.radius + bsphere.center[2]);
	chan->setView(view.xyz, view.hpr);

	updateCoords(t);
	subdivSurface->updateControlMesh();
    }
    
    // Terminate parallel processes and exit
    pfExit();
    return 0;
}
