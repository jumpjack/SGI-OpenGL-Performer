//
// Copyright 2005, Silicon Graphics, Inc.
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
// simpleSystemTopology.C:
// simple Performer program to demonstrate use of 
// multiple pfPipe's & pfuSystemTopology (Prism Only) 
// for process placment. 
// 

#include <stdlib.h>
#include <Performer/pf/pfChannel.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pr/pfLight.h>
#include <Performer/pfdu.h>
#include <Performer/pfutil/pfuSystemTopology.h> 
#include <vector>
#include <algorithm>
#if defined(__linux_realtime_support__) 
#ifdef __cplusplus // Prism linux real-time header (sysmp implemention)
extern "C" {
#endif
#include <sgirt.h>
#ifdef __cplusplus
}
#endif
#endif

static char filename[256] = "esprit.flt";
static int NumPipes=1;
static int ProcSplit = PFMP_DEFAULT;
char ProgName[PF_MAXSTRING];

void SimplePipeCpuMapping(unsigned int PipeNumbers,vector<int> &DrawCpu);
static void ConfigPipeDraw(int pipe, uint stage);
static void OpenPipeWin(pfPipeWindow *pw);

vector<int> DrawCpuVector; // vector of cpus for draw process

//
//	Usage() -- print usage advice and exit. This
//      procedure is executed in the application process.
//
static void
Usage (void)
{
    pfNotify(PFNFY_FATAL, PFNFY_USAGE, "Usage: simpleSystemTopology <number of pipes>...\n");
    exit(1);
}


int
main (int argc, char *argv[])
{
    float       t = 0.0f;
    int		arg, found,i;
    int         loop=0;
 

    if(argc<2)
	Usage();
    else
	NumPipes = atoi(argv[1]);

    // Initialize Performer
    pfInit();	
    pfuInit(); //pfutil init
    
    int CpuNums;
    pfQuerySys(PFQSYS_NUM_CPUS,&CpuNums);
    pfNotify(PFNFY_INFO,PFNFY_PRINT,"Number of System Cpus:%d",CpuNums);
    pfNotify(PFNFY_INFO,PFNFY_INFO,"Number of Pipes:%d",NumPipes);

    // specify the number of pfPipes
    pfMultipipe(NumPipes);
    
    // Use default multiprocessing mode based on number of
    // processors.
    //
    pfMultiprocess(PFMP_DEFAULT);
    
    // Load all loader DSO's before pfConfig() forks 
    //for (found = arg; found < argc; found++)
    	pfdInitConverter(filename);

    // pfuSystemTopology 
    // ******************
    // Display Pipe<->CPU info
    pfuSystemTopology::instance().PrintPipeInfo();
    
    // This function will bring the best pipe<->cpu 
    // mapping for process placment in ConfigPipeDraw()
    SimplePipeCpuMapping(NumPipes,DrawCpuVector);

    
    // Configure multiprocessing mode and start parallel
    // processes.
    //
    pfConfig();			
    
      
    // Append to PFPATH additional standard directories where 
    // geometry and textures exist 
    //
    if (!(getenv("PFPATH")))
        pfFilePath(
                   "."
                   ":./data"
                   ":../data"
                   ":../../data"
                   ":/usr/share/Performer/data"
                   );
    
    // Read a single file, of any known type.
    pfNode *root = pfdLoadFile(filename);
    if (root == NULL) 
    {
	pfExit();
	exit(-1);
    }
    
    
    // Attach loaded file to a pfScene.
    pfScene *scene = new pfScene;
    scene->addChild(root);
           

    // determine extent of scene's geometry
    pfSphere bsphere;
    scene->getBound(&bsphere);
    
    // Create a pfLightSource and attach it to scene.
    scene->addChild(new pfLightSource);
    
    // Configure and open GL windows
    
    const int MAX_CHANNEL = 16;
    pfPipe      *pipe;
    pfChannel   *chan[MAX_CHANNEL];
    
    for (loop=0; loop <NumPipes; loop++)
    {
	char str[PF_MAXSTRING];
	
	pipe = pfGetPipe(loop);
	
	pfPipeWindow *pw = new pfPipeWindow(pipe);
	sprintf(str, "OpenGL Performer - Pipe %d", loop);
	
	pw->setName(str);
	pw->setOriginSize(0, 0, 512,512);
	pw->setConfigFunc(OpenPipeWin);
	pw->setScreen(loop);
	pw->config();
    }
    
    for (loop=0; loop < NumPipes; loop++)
    {
	pipe = pfGetPipe(loop);
	chan[loop] = new pfChannel(pipe);
	if (!loop)
	{
	    chan[loop]->setScene(scene);
	    chan[loop]->setNearFar(1.0f, 10.0f * bsphere.radius);
	    chan[loop]->setFOV(45.0f, 0.0f);
	    chan[loop]->setShare(PFCHAN_FOV | PFCHAN_SCENE);
	}
	else
	    chan[0]->attach(chan[loop]);
    }

    // set up optional DRAW pipe stage config callback
    pfStageConfigFunc(-1 /* selects all pipes */, 
			PFPROC_DRAW /* stage bitmask */, 
			ConfigPipeDraw);
    pfConfigStage(-1, PFPROC_DRAW);

    // Simulate for twenty seconds.
    while (t < 20.0f)
    {
	float      s, c;
	pfCoord	   view;
	
	// Go to sleep until next frame time.
	pfSync();		
	
	// Compute new view position
	t = pfGetTime();
	pfSinCos(45.0f*t, &s, &c);
	view.hpr.set(45.0f*t, -10.0f, 0);
	view.xyz.set(2.0f * bsphere.radius * s, 
		     -2.0f * bsphere.radius *c, 
		     0.5f * bsphere.radius);
	
	for (loop=0; loop < NumPipes; loop++){
	    chan[loop]->setView(view.xyz, view.hpr);
	    chan[loop]->drawStats();
	}
     
	// Initiate cull/draw for this frame.
	pfFrame();		

	
    }
    
    // Terminate parallel processes and exit.
    pfExit();
    
    return 0;
}

void SimplePipeCpuMapping(unsigned int PipeNumbers,vector<int> &DrawCpu)
{
#if defined(__linux_realtime_support__)

    list<int> PipeCpuList; // list of the nearest cpu to the pipe
    vector<int> UseCpuVector;  // vector of "used" cpu
    list<int>::iterator pList; 
    vector<int>::iterator pLocation;
  
    int i;
   
    for(i=0;i<PipeNumbers;i++){
	 bool FoundCPU=false;
	 int  PlaceCPU=1;
	// get nearest cpus of pipe i
	pfuSystemTopology::instance().GetCpu(PipeCpuList,i);
	pList=PipeCpuList.begin();
	while( (!FoundCPU) && (pList!=PipeCpuList.end()) )
	    {
		// look for the nearest cpu in the "used" cpu
		pLocation=find(UseCpuVector.begin(),UseCpuVector.end(),*pList); 
		if(pLocation==UseCpuVector.end()){ // found a cpu for placment (cpu not in used list)
		    FoundCPU=1;
		    PlaceCPU=*pList;
		    DrawCpuVector.push_back(*pList);
		    UseCpuVector.push_back(*pList);
		}
		else
		    pList++;
	    }
	if(FoundCPU){
	    pfNotify(PFNFY_INFO,PFNFY_PRINT,
		     "mapping draw process of PIPE:%d to CPU:%d",i,PlaceCPU); 
	}
    }
#endif 
}


// ConfigPipeDraw() --
// Application state for the draw process can be initialized
// here. This is also a good place to do real-time
// configuration for the drawing process.
// There is no graphics state or pfState at this point so no
// rendering calls or pfApply*() calls can be made.
//
static void
ConfigPipeDraw(int pipe, uint stage)
{
    
    pfPipe *p = pfGetPipe(pipe);
    int x, y,i;

    int MapDrawCpu = DrawCpuVector[pipe];

    pfNotify(PFNFY_NOTICE, PFNFY_PRINT,"**********************************");
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT,"Initializing stage 0x%x of pipe %d",stage,pipe);
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT,"**********************************");
#if defined(__linux_realtime_support__)
    if(sysmp(MP_MUSTRUN,MapDrawCpu)<0){
	pfNotify(PFNFY_NOTICE, PFNFY_PRINT,
	     "Fail to place Draw process of PIPE:%d on CPU:%d",pipe,MapDrawCpu);
    }
    else{
	pfNotify(PFNFY_NOTICE, PFNFY_PRINT,
	     "Sucssfully place Draw process of PIPE:%d on CPU:%d",pipe,MapDrawCpu);
    }
#endif
    p->getSize(&x, &y);
    pfNotify(PFNFY_NOTICE, PFNFY_PRINT, "Pipe %d size: %dx%d", pipe, x,y);

    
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
    // open the window on the specified screen. By default,
    // if a screen has not yet been set and we are in multipipe mode,
    // a window of pfPipeID i will now open on screen i
    //
    pw->open();
    
    // create a light source in the "south-west" (QIII)
    pfLight *Sun = new pfLight;
    Sun->setPos(-0.3f, -0.3f, 1.0f, 0.0f);
}
