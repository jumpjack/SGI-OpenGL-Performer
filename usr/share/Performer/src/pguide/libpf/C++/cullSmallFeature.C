//
// Copyright 1995-2001, Silicon Graphics, Inc.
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
// cullSmallFeature.C: simple Performer program to demonstrate the use of
//                     cull programs for small feature culling
//
// $Revision: 1.1 $ 
// $Date: 2003/04/16 18:21:23 $
//



#include <stdlib.h>

#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pf/pfNode.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pf/pfCullProgram.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pf/pfDCS.h>
#include <Performer/pr/pfLight.h>
#include <Performer/pr/pfMaterial.h>

#include <Performer/pfutil.h>
#include <Performer/pfdu.h>

///////////////////////////////////////////////////////////////////////////
//
// structure that resides in shared memory so that the
// application, cull, and draw processes can access it.
typedef struct
{
    float   pixelSize;
} SharedData;

static SharedData *Shared;


// user's draw function
static void DrawChannel(pfChannel *chan, void *data);


//
//	Usage() -- print usage advice and exit. This
//      procedure is executed in the application process.
//
static void
Usage (void)
{
    pfNotify(PFNFY_FATAL, PFNFY_USAGE, "Usage: cullSmallFeature file.ext (preferrable Performer town)\n");
    exit(1);
}

void DrawRectangle(pfChannel *chan, float pixelSize)
{
    int   sx, sy;
    float x,y;

    chan->getOutputSize(&sx, &sy);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, sx, 0, sy, -1, 1);
    
    glDisable(GL_DEPTH_TEST);

    x = 10;
    y = (sy) /2;

    glColor4f(1,1,1,1);

    glBegin(GL_POLYGON);
    glVertex2f(x, y);
    glVertex2f(x+pixelSize, y);
    glVertex2f(x+pixelSize, y+pixelSize);
    glVertex2f(x, y+pixelSize);
    glEnd();

    glEnable(GL_DEPTH_TEST);
    
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

int
main (int argc, char *argv[])
{
    float t = 0.0f;
    
    if (argc < 2)
	Usage();

    // Initialize Performer
    pfInit();
    
    // allocate shared before fork()'ing parallel processes 
    Shared = (SharedData*)pfCalloc(1, sizeof(SharedData), pfGetSharedArena());
    
    // Use default multiprocessing mode based on number of
    // processors.
    //
    pfMultiprocess(PFMP_DEFAULT); //PFMP_DEFAULT or PFMP_APPCULLDRAW
    
    // Load all loader DSO's before pfConfig() forks 
    pfdInitConverter(argv[1]);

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

    if(root)
	scene->addChild(root);
    
    // Create a pfLightSource and attach it to scene
    scene->addChild(new pfLightSource);
    
    
    // Configure and open GL window
    pfPipe *p = pfGetPipe(0);
    pfPipeWindow *pw = new pfPipeWindow(p);
    pw->setWinType(PFPWIN_TYPE_X);
    pw->setName("OpenGL Performer");
    pw->setOriginSize(0,0,1024,768);
    pw->open();
    
    // Create and configure a pfChannel.
    pfChannel *chan = new pfChannel(p);
    chan->setScene(scene);
    chan->setFOV(45.0f, 0.0f);

    // determine extent of scene's geometry
    pfSphere bsphere;
    root->getBound(&bsphere);
    chan->setNearFar(1.0f, 10.0f * bsphere.radius);
    
    // set view
    pfCoord	   view;
    float          s, c;
    pfSinCos(45.0f, &s, &c);
    view.hpr.set(0.0f, -10.0f, 0);
    view.xyz.set(0.4f * bsphere.radius, 
		 0.3f * bsphere.radius, 
		 0.02f * bsphere.radius);
    chan->setView(view.xyz, view.hpr);

    // set user's draw function
    chan->setTravFunc(PFTRAV_DRAW, DrawChannel);
    
    // set light source
    pfLightSource *ls = new pfLightSource;
    ls->setPos(-0.3f, -0.3f, 1.0f, 0.0f);
    ls->setColor(PFLT_AMBIENT, 0.6, 0.6, 0.6);
    ls->setColor(PFLT_DIFFUSE, 0.8, 0.8, 0.6);
    scene->addChild(ls);
 
    ///////////////////////////////////////////////////////////////
    // set cull program
    pfCullProgram *cullPg = chan->getCullProgram();
    cullPg->resetCullProgram(PFCULLPG_GEOSET_PROGRAM | PFCULLPG_NODE_PROGRAM);
    cullPg->addCullProgramOpcode(PFCULLPG_TEST_SMALLER_THAN, 0);
    cullPg->addCullProgramOpcode(PFCULLPG_RETURN, 0);
   
    // no cull program polytope
    cullPg->setNumPolytopes(0);

    // set the cull program bit
    chan->setTravMode(PFTRAV_CULL,  PFCULL_ALL | PFCULL_PROGRAM);
    
    // Simulate for twenty seconds.
    while (t < 120.0f)
    {
	pfCoord	   view;
	
	// Go to sleep until next frame time.
	pfSync();		
 
	// Compute box position, rotate its center around a point
	t = pfGetTime();

	Shared->pixelSize = 86 + 80*fsin(t*0.2);
	cullPg->resetCullProgram(PFCULLPG_GEOSET_PROGRAM | 
				 PFCULLPG_NODE_PROGRAM);
	cullPg->addCullProgramOpcode(PFCULLPG_TEST_SMALLER_THAN, 
				     Shared->pixelSize);
	cullPg->addCullProgramOpcode(PFCULLPG_RETURN, PFCULLPG_CULL_ON_TRUE);

	// Initiate cull/draw for this frame
	pfFrame();
    }
    
    // Terminate parallel processes and exit
    pfExit();
    return 0;
}

static void
DrawChannel (pfChannel *channel, void *)
{
    // erase framebuffer and draw Earth-Sky model 
    channel->clear();
    
    pfDraw();

    // draw rectangle of given size (in pixels)
    DrawRectangle(channel, Shared->pixelSize);
}
      
  
