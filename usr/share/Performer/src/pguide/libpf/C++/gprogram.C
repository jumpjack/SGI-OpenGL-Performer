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
// 1500 Crittenden Lane, Mountain View, CA  94043, 
// or:  http://www.sgi.com
//
//
// shader.C: demo multiple shaders at once,
//           tests vertex and fragment programs,
//           as well as GProgramParms for these types.
//           derived from multiwin.C and multiTexBox.c
//
// $Revision: 1.4 $ 
// $Date: 2004/08/30 21:39:52 $ 
//
//

#include <stdlib.h>

#include <Performer/pf.h>
#include <Performer/pfutil.h>
#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfScene.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pf/pfSCS.h>
#include <Performer/pr/pfLight.h>

#include <Performer/pr/pfGeoArray.h>
#include <Performer/pr/pfVertexProgram.h>
#include <Performer/pr/pfFragmentProgram.h>
#include <Performer/pr/pfGProgramParms.h>

#include <Performer/pfdu.h>

static pfNode *newShape(int, int, int);
static void   setupProgs();

// dynamic program parameter pointers
float *vlocparms1, *vlocparms2;
float *flocparms1, *flocparms2;
float *venvparms1, *venvparms2;
float *fenvparms1, *fenvparms2;

pfFragmentProgram *fp1, *fp2;
pfVertexProgram *vp1, *vp2;
pfGProgramParms *vlocpp1, *vlocpp2, *venvpp1, *venvpp2;
pfGProgramParms *flocpp1, *flocpp2, *fenvpp1, *fenvpp2;

static void OpenPipeWin(pfPipeWindow *pw);


//
//	Usage() -- print usage advice and exit. This
//      procedure is executed in the application process.
//
static void
Usage (void)
{
    pfNotify(PFNFY_FATAL, PFNFY_USAGE, "Usage: shader - demos multiple shader programs\n");
    exit(1);
}


int
main (int argc, char *argv[])
{
    float       t = 0.0f;
    pfPipeWindow *pwin[16];
    pfChannel   *chan[16];
    int 	loop;
    int		NumWins = 1;
    char	str[PF_MAXSTRING];
    
    // Initialize Performer
    pfInit();	

    if(argc > 1) Usage();
    
    // Use default multiprocessing mode based on number of
    // processors.
    //
    // pfMultiprocess( PFMP_DEFAULT );
    pfMultiprocess( PFMP_APPCULLDRAW );
    
    // Configure multiprocessing mode and start parallel
    // processes.
    //
    pfConfig();			
    
    // Make the scene, daddy-o
    pfScene *scene = new pfScene;
    pfGroup *group = new pfGroup;
    scene->addChild(group);

    
    // create the sets of 
    for(int a = 0; a < 3; a++)
	for(int b = 0; b < 3; b++)
	    for(int n=0; n < 16; n++)
		group->addChild( newShape(a,b,n) );
    
    
    // determine extent of scene's geometry
    pfSphere bsphere;
    scene->getBound(&bsphere);
    
    // Create a pfLightSource and attach it to scene.
    scene->addChild(new pfLightSource);
    
    // Configure and open GL window
    pfPipe *p = pfGetPipe(0);
    for (loop=0; loop < NumWins; loop++)
    {
	pwin[loop] = new pfPipeWindow(p);
	sprintf(str, "OpenGL Performer - Win %d", loop);
	pwin[loop]->setName(str);
	pwin[loop]->setOriginSize((loop&0x1)*315, ((loop&0x2)>>1)*340,
				  800, 800);
	pwin[loop]->setConfigFunc(OpenPipeWin);
	pwin[loop]->config();
    }
    
    // Create and configure a pfChannel.
    for (loop=0; loop < NumWins; loop++)
    {
	chan[loop] = new pfChannel(p);
	pwin[loop]->addChan(chan[loop]);
	chan[loop]->setScene(scene);
	chan[loop]->setNearFar(1.0f, 10.0f * bsphere.radius);
	chan[loop]->setFOV(45.0f, 0.0f);
    }
    
    // Simulate for twenty seconds.
    while (t < 20.0f)
    {
	float      s, c;
	pfCoord	   view;
	
	// Go to sleep until next frame time.
	pfSync();		
	
	// Compute new view position.
	t = pfGetTime();
	pfSinCos(5.0f*t, &s, &c);
	view.hpr.set(5.0f*t, -10.0f, 0);
	view.xyz.set(bsphere.radius + 2.0f * bsphere.radius * s, 
		     bsphere.radius + -2.0f * bsphere.radius *c, 
		     0.5f * bsphere.radius);
	
	for (loop=0; loop < NumWins; loop++)
	    chan[loop]->setView(view.xyz, view.hpr);
	
	// update paramters
	pfSinCos(25.0f*t, &s, &c);
	vlocparms1[0] = 1.0;
	vlocparms1[1] = s;
	vlocparms1[2] = s;
	vlocparms1[3] = s;
	pfSinCos(65.0f*t, &s, &c);
	vlocparms2[0] = 1.0;
	vlocparms2[1] = s;
	vlocparms2[2] = s;
	vlocparms2[3] = s;
	pfSinCos(5.5f*t, flocparms1, flocparms2);
	vlocpp1->update();
	vlocpp2->update();
	flocpp1->update();
	flocpp2->update();
	// Initiate cull/draw for this frame.
	pfFrame();		
    }
    
    // Terminate parallel processes and exit.
    pfExit();
    return 0;
}
//
//	OpenPipeWin() -- create a GL window: set up the
//      window system, OpenGL, and OpenGL Performer. This
//      procedure is executed for each window in the draw process
//	for that pfPipe.
//
static void
OpenPipeWin(pfPipeWindow *pw)
{
    pfPipe *p = pw->getPipe();
// share GL objects with all the windows on the pipe
    pw->open(); 
    // create a light source in the "south-west" (QIII)
    pfLight *Sun = new pfLight;
    Sun->setPos(-0.3f, -0.3f, 1.0f, 0.0f);
}

float *coords = NULL;
float *texCoords;
float *colors;

unsigned int   *coordsIndex;
int   numQuads;


static void
newCoords()
{
    int i;
    coords =  (float *) pfMalloc(sizeof(float)*40*4*13,
				 pfGetSharedArena());
    
    // build a 1x1x4 box, divide "long side" into 40 pieces
    // this allows the vertex program to play with coords

    // coordinate array
    for(i=0; i< 40; i++){
	coords[(i*4 + 0)*3 + 0] = -1.0f;
	coords[(i*4 + 0)*3 + 1] = -1.0f;
	coords[(i*4 + 0)*3 + 2] = float(i)/10.0f;

	coords[(i*4 + 1)*3 + 0] = 1.0f;
	coords[(i*4 + 1)*3 + 1] = -1.0f;
	coords[(i*4 + 1)*3 + 2] = float(i)/10.0f;

	coords[(i*4 + 2)*3 + 0] = 1.0f;
	coords[(i*4 + 2)*3 + 1] = 1.0f;
	coords[(i*4 + 2)*3 + 2] = float(i)/10.0f;

	coords[(i*4 + 3)*3 + 0] = -1.0f;
	coords[(i*4 + 3)*3 + 1] = 1.0f;
	coords[(i*4 + 3)*3 + 2] = float(i)/10.0f;
    }
    
    texCoords =  (float *) pfMalloc(sizeof(float)*40*4*3,
				 pfGetSharedArena());
    // texture coordinate array
    for(i=0; i< 40; i++){
	texCoords[(i*4 + 0)*2 + 0] = 0.0f;
	texCoords[(i*4 + 0)*2 + 1] = float(i)/40.0f;

	texCoords[(i*4 + 1)*2 + 0] = 1.0f;
	texCoords[(i*4 + 1)*2 + 1] = float(i)/40.0f;
	
	texCoords[(i*4 + 2)*2 + 0] = 0.0f;
	texCoords[(i*4 + 2)*2 + 1] = float(i)/40.0f;

	texCoords[(i*4 + 3)*2 + 0] = 1.0f;
	texCoords[(i*4 + 3)*2 + 1] = float(i)/40.0f;
    }
    colors =  (float *) pfMalloc(sizeof(float)*40*4*4,
				 pfGetSharedArena());
    for(i=0; i< 40; i++){
	colors[(i*4 + 0)*4 + 0] = 1.0f;
	colors[(i*4 + 0)*4 + 1] = 1.0f;
	colors[(i*4 + 0)*4 + 2] = 1.0f;
	colors[(i*4 + 0)*4 + 3] = 1.0f;

	colors[(i*4 + 1)*4 + 0] = 1.0f;
	colors[(i*4 + 1)*4 + 1] = 0.0f;
	colors[(i*4 + 1)*4 + 2] = 1.0f;
	colors[(i*4 + 1)*4 + 3] = 1.0f;

	colors[(i*4 + 2)*4 + 0] = 1.0f;
	colors[(i*4 + 2)*4 + 1] = 1.0f;
	colors[(i*4 + 2)*4 + 2] = 0.0f;
	colors[(i*4 + 2)*4 + 3] = 1.0f;

	colors[(i*4 + 3)*4 + 0] = 0.0f;
	colors[(i*4 + 3)*4 + 1] = 0.0f;
	colors[(i*4 + 3)*4 + 2] = 1.0f;
	colors[(i*4 + 3)*4 + 3] = 1.0f;
    }
    
    
	
    coordsIndex =  (unsigned int *) pfMalloc(sizeof(int)*(39*16 + 208),
				 pfGetSharedArena());
    // sides
    for(i=0; i< 39; i++){
	coordsIndex[i*16+0] = i*4 + 0;
	coordsIndex[i*16+1] = i*4 + 1;
	coordsIndex[i*16+2] = (i+1)*4 + 1;
	coordsIndex[i*16+3] = (i+1)*4 + 0;
	
	coordsIndex[i*16+4] = i*4 + 1;
	coordsIndex[i*16+5] = i*4 + 2;
	coordsIndex[i*16+6] = (i+1)*4 + 2;
	coordsIndex[i*16+7] = (i+1)*4 + 1;

	coordsIndex[i*16+8] = i*4 + 2;
	coordsIndex[i*16+9] = i*4 + 3;
	coordsIndex[i*16+10] = (i+1)*4 + 3;
	coordsIndex[i*16+11] = (i+1)*4 + 2;
	
	coordsIndex[i*16+12] = i*4 + 3;
	coordsIndex[i*16+13] = i*4 + 0;
	coordsIndex[i*16+14] = (i+1)*4 + 0;
	coordsIndex[i*16+15] = (i+1)*4 + 3;
    }

    // bottom
    coordsIndex[39*16+0] = 0;
    coordsIndex[39*16+1] = 1;
    coordsIndex[39*16+2] = 2;
    coordsIndex[39*16+3] = 3;
    
    // top
    coordsIndex[39*16+4] = 39*4;
    coordsIndex[39*16+5] = 39*4 + 1;
    coordsIndex[39*16+6] = 39*4 + 2;
    coordsIndex[39*16+7] = 39*4 + 3;

    numQuads = 40*4 + 2;
}




static pfNode* 
newShape(int a, int b, int n)
{
    pfGeoArray *ga;
    pfMatrix mat1;
    pfSCS *scs;

    ga = new pfGeoArray();

    if(coords == NULL){
	newCoords(); // generate coords, use same for all geoSets
	setupProgs();
    }
     
    ga->setAttr(PFGA_COORD_ARRAY, 3, GL_FLOAT, 0, coords);
    ga->setAttr(PFGA_TEX_ARRAY, 2, GL_FLOAT, 0, texCoords);
    ga->setAttr(PFGA_COORD_ARRAY, 4, GL_FLOAT, 0, colors);

    ga->setIndexArray(coordsIndex);

    ga->setPrimType(PFGS_QUADS);
    ga->setNumPrims(numQuads);


    // now create associated geoState, setup with various options

    pfGeoState *gstate = new pfGeoState;
    ga->setGState(gstate);

    // if a, b are 0, no program attached
    if(a == 1){
	gstate->setAttr(PFSTATE_FRAGPROG, fp1);
	gstate->setMode(PFSTATE_ENFRAGPROG,1);
    } else if(a == 2){
	gstate->setAttr(PFSTATE_FRAGPROG, fp2);
	gstate->setMode(PFSTATE_ENFRAGPROG,1);
    } else {
	gstate->setMode(PFSTATE_ENFRAGPROG,0);
    }
    if(b == 1){
	gstate->setAttr(PFSTATE_VTXPROG, vp1);
	gstate->setMode(PFSTATE_ENVTXPROG,1);
    } else if(b == 2){
	gstate->setAttr(PFSTATE_VTXPROG, vp2);
	gstate->setMode(PFSTATE_ENVTXPROG,1);
    } else {
    }
	gstate->setMode(PFSTATE_ENVTXPROG,0);

    if(n&1)
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_VERTEX_LOCAL, vlocpp1);
    else
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_VERTEX_LOCAL, vlocpp2);
    if(n&2)
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_VERTEX_ENV, venvpp1);
    else
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_VERTEX_ENV, venvpp2);

    if(n&4)
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_FRAGMENT_LOCAL, flocpp1);
    else
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_FRAGMENT_LOCAL, flocpp2);
    if(n&8)
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_FRAGMENT_ENV, fenvpp1);
    else
	gstate->setMultiAttr(PFSTATE_GPROGPARMS, PFGP_FRAGMENT_ENV, fenvpp2);


    // attach to geode, give name and transform
    // pfGeode *geode = new pfGeode(pfGetSharedArena());
    pfGeode *geode = new pfGeode;
    {
	char str[64];
	sprintf(str, "geo-f-%d-v-%d-pp-%d", b, a, n);
	geode->setName(str);
    }
    geode->addGSet(ga);
    mat1.makeTrans( 1.0 + a*20 + (n&0x3)*4.0f,
		    1.0 + b*20 + ((n&0xC)>>2)*4.0f, 0.0f);
    scs =  new pfSCS(mat1);
    scs->addChild(geode);
    return((pfNode*) scs);
}

    

    
// vertex program 1
// scales X,Y based on Z coord, create a wiggly shape
// expects Z to be 0 to 4.0
// wiggle from vertex LOC parameters
// colors from vertex ENV parameters

char *vprogStr1 =
"!!ARBvp1.0 \n"
"ATTRIB iPosit         = vertex.position;\n"
"PARAM  mvp[4]       = { state.matrix.mvp };\n"
"OUTPUT oPos         = result.position;\n"
// "OUTPUT oColor       = result.color;\n"
"TEMP	scale;\n"
"TEMP   goof;\n"

"PARAM 	Wiggle = program.local[0];\n"
"PARAM  eColor = program.env[0];\n"
"PARAM xColor = {1,0,0,1};\n"

"MOV	scale.z, iPosit.z;\n"
"SUB	scale.z, scale.z, 2.0;\n"
"ABS	scale.z, scale.z;\n"
"SUB	scale.z, scale.z, 1.0;\n"
"ABS	scale.z, scale.z;\n"
"MOV	scale.x, scale.z;\n"
"MOV	scale.y, scale.z;\n"
"MOV	scale.z, 1.0;\n"
"MOV	scale.w, 1.0;\n"
// "SWZ	goof, Wiggle.x;\n"
// "MOV	Wiggle.z, Wiggle.x;\n"
// "MOV	Wiggle.w, Wiggle.x;\n"
"MUL	scale, scale, Wiggle.x;\n"	// really want wiggle.x
// "MAD	iPos, iPos, scale, iPos.xyzw ;\n"
"MUL	scale, iPosit, scale ;\n"
"ADD	scale, iPosit, scale ;\n"

"# Transform the vertex to clip coordinates.\n"
"DP4   oPos.x, mvp[0], scale;\n"
"DP4   oPos.y, mvp[1], scale;\n"
"DP4   oPos.z, mvp[2], scale;\n"
"DP4   oPos.w, mvp[3], scale;\n"
"\n"
"# Drawing color\n"
// "MOV	oColor, xColor;\n"
"END\n";

// vertex program 2
// scales X,Y based on Z coord, create a parabolic
// expects Z to be 0 to 4.0
// scale from vertex LOC parameters
// colors from vertex ENV parameters

char *vprogStr2 =
"!!ARBvp1.0 \n"
"ATTRIB iPos         = vertex.position; \n"
"PARAM  mvp[4]       = { state.matrix.mvp }; \n"
"OUTPUT oPos         = result.position;\n"
"OUTPUT oColor       = result.color;\n"
"TEMP	scale;\n"
"PARAM  Factor = program.local[0];\n"
"PARAM  eColor = program.env[0];\n"
"PARAM xColor = {1,1,0,1};\n"

"MOV	scale.z, iPos.z;\n"		// scale from z
"MUL	scale.z, scale.z, 0.3;\n" 	// range 0..1.2
"MUL	scale.z, scale.z, scale.z;\n"		// range 0..1.4
"MOV	scale.x, scale.z;\n"
"MOV	scale.y, scale.z;\n"
"MUL	scale, scale, Factor.x;\n"
"MOV	scale.w, 1.0;\n"
"MOV	scale.z, 1.0;\n"
"MUL	scale, iPos, scale;\n"

"# Transform the vertex to clip coordinates.\n"
"DP4   oPos.x, mvp[0], scale;\n"
"DP4   oPos.y, mvp[1], scale;\n"
"DP4   oPos.z, mvp[2], scale;\n"
"DP4   oPos.w, mvp[3], scale;\n"
"\n"
"# Drawing color\n"
//"MOV	oColor, xColor;\n"
"END\n";

// Fragment Program 1
// vary color based on Half Angle
// psuedo-specular highlight

char *fprogStr1 =
"!!ARBfp1.0 \n"
"PARAM  Half   = state.light[0].half;\n"
"PARAM  Factor = program.local[0];\n"
"PARAM  eColor = program.env[0];\n"
"OUTPUT oColor = result.color;\n"
"PARAM xColor = {0,0,1,1};\n"
"TEMP	spot;\n"
"DP3	spot.a, Half, Half;\n"
"RSQ	spot.a, spot.a;\n"
"MUL	oColor, xColor, spot.a;\n"
//"MOV	oColor, xColor;\n"
"END\n";


// Fragment Program 2
// vary color based on SQUARE Half Angle
// psuedo-specular highlight

char *fprogStr2 =
"!!ARBfp1.0 \n"
"PARAM  Half   = state.light[0].half;\n"
"PARAM  Factor = program.local[0];\n"
"PARAM  eColor = program.env[0];\n"
"PARAM xColor = {0,1,0,1};\n"
"OUTPUT oColor = result.color;\n"
"TEMP	spot;\n"
"DP3	spot.a, Half, Half;\n"
"MUL	oColor, xColor, spot.a;\n"
// "MOV	oColor, xColor;\n"
"END\n";


static void
setupProgs()
{
    // 4 programs, 2 of each flavor
    vp1 = new pfVertexProgram();
    vp1->setProgram(vprogStr1);
    
    vp2 = new pfVertexProgram();
    vp2->setProgram(vprogStr2);
    
    fp1 = new pfFragmentProgram();
    fp1->setProgram(fprogStr1);
    
    fp2 = new pfFragmentProgram();
    fp2->setProgram(fprogStr2);

    // parameter sets (2 frag/vert) * (2 loc/env) * (2 each)
    flocpp1 = new pfGProgramParms(PFGP_FRAGMENT_LOCAL);
    flocpp2 = new pfGProgramParms(PFGP_FRAGMENT_LOCAL);
    flocparms1 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    flocparms1[0] = 1.0f;
    flocparms2 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    flocparms2[0] = 1.0f;

    flocpp1->setParameters(0, PF_GPP_FLOAT_4, 1, flocparms1);
    flocpp2->setParameters(0, PF_GPP_FLOAT_4, 1, flocparms2);
    
    fenvpp1 = new pfGProgramParms(PFGP_FRAGMENT_ENV);
    fenvpp2 = new pfGProgramParms(PFGP_FRAGMENT_ENV);
    fenvparms1 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    fenvparms1[0] = 1.0f;
    fenvparms1[1] = 1.0f;
    fenvparms1[2] = 1.0f;
    fenvparms1[3] = 1.0f;
    
    fenvparms2 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    fenvparms2[0] = 1.0f;
    fenvparms2[1] = 1.0f;
    fenvparms2[2] = 1.0f;
    fenvparms2[3] = 1.0f;
    fenvpp1->setParameters(0, PF_GPP_FLOAT_4, 1, fenvparms1);
    fenvpp2->setParameters(0, PF_GPP_FLOAT_4, 1, fenvparms2);

    vlocpp1 = new pfGProgramParms(PFGP_VERTEX_LOCAL);
    vlocpp2 = new pfGProgramParms(PFGP_VERTEX_LOCAL);
    vlocparms1 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    vlocparms2 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());

    vlocparms1 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    vlocparms1[0] = 1.0f;
    vlocparms2 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    vlocparms2[0] = 1.0f;

    vlocpp1->setParameters(0, PF_GPP_FLOAT_4, 1, vlocparms1);
    vlocpp2->setParameters(0, PF_GPP_FLOAT_4, 1, vlocparms2);
    
    venvpp1 = new pfGProgramParms(PFGP_VERTEX_ENV);
    venvpp2 = new pfGProgramParms(PFGP_VERTEX_ENV);
    venvparms1 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    venvparms2 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());

    venvpp1 = new pfGProgramParms(PFGP_FRAGMENT_ENV);
    venvpp2 = new pfGProgramParms(PFGP_FRAGMENT_ENV);
    venvparms1 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    venvparms1[0] = 1.0f;
    venvparms1[1] = 1.0f;
    venvparms1[2] = 1.0f;
    venvparms1[3] = 1.0f;
   
    venvparms2 = (float *) pfMalloc(sizeof(float)*4, pfGetSharedArena());
    venvparms2[0] = 1.0f;
    venvparms2[1] = 1.0f;
    venvparms2[2] = 1.0f;
    venvparms2[3] = 1.0f;
    venvpp1->setParameters(0, PF_GPP_FLOAT_4, 1, venvparms1);
    venvpp2->setParameters(0, PF_GPP_FLOAT_4, 1, venvparms2);
}

