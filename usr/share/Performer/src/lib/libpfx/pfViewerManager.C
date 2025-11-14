//
// Copyright 2001, Silicon Graphics, Inc.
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

#include "pfViewerManager.h"
#include "pfDrawAction.h"
#include "pfSimpleDrawAction.h"

// pfViewerManager
#include "pfViewerManager.h"

#include <Performer/pr/pfList.h>
#include <Performer/pf.h>
#include <Performer/pf/pfChannel.h>

#include <stdarg.h>
#include <stdlib.h>

#include "pfGUIViewer.h"
#include "pfViewer.h"
#include "pfSimpleViewer.h"
#include "pfxInit.h"

// don't want to have to include <Performer/pfdu.h>
extern "C" int pfdInitConverter(const char *);
#pragma weak pfdInitConverter

// this gets called by atexit()
static void exitCatcher(void) { pfViewerManager::setExitFlag(); }


// Class pfViewerManager 

pfType *pfViewerManager::classType = 0;
pfList* pfViewerManager::_viewers = 0;
int* pfViewerManager::_exitFlag = 0;
int* pfViewerManager::_forkGUI = 0;
char *pfViewerManager::_eventSamplingFilename = 0;
double pfViewerManager::_runTime = 0.0;
int pfViewerManager::_argc = 0;
char** pfViewerManager::_argv = 0;
funcPtr* pfViewerManager::_postFrameFuncPtr = 0;
void* pfViewerManager::_postFrameData = 0;
funcPtr* pfViewerManager::_postSyncFuncPtr = 0;
void* pfViewerManager::_postSyncData = 0;
int pfViewerManager::_returnValueForCallbacks = FALSE;
int pfViewerManager::_winMode = -1;
int pfViewerManager::_usingPFUEvents = 0;
pfuMouse *pfViewerManager::_mouse = 0;
pfuEventStream *pfViewerManager::_events = 0;
eventFuncPtr *pfViewerManager::_processEventsFuncPtr = 0;


pfViewerManager::pfViewerManager()
{
}

void pfViewerManager::init(int argc, char **argv)
{
  if(classType == NULL) {
    pfxInit(); // initialize performer and all other pfx classes
    pfObject::init();
    classType = new pfType(pfObject::getClassType(), "pfViewerManager");
  } else {
    pfNotify(PFNFY_WARN,PFNFY_PRINT,
                    "you can't call pfViewerManager::init() twice in the same app!");
    return;
  }

  _argc = argc;
  _argv = argv;
  
  for(int i=1; i<argc; i++)
    pfdInitConverter(argv[i]);

  _exitFlag = (int *)pfMalloc(sizeof(int),pfGetSharedArena());
  *_exitFlag = 0;

  _forkGUI = (int *)pfMalloc(sizeof(int),pfGetSharedArena());
  *_forkGUI = 0;

  _viewers = new (pfGetSharedArena()) pfList();
}

void pfViewerManager::addViewer(pfViewer* viewer)
{
  if(getNumViewers()) {
    if(viewer->isOfType(getViewer(0)->getType()))
      _viewers->add(viewer);
    else
      pfNotify(PFNFY_FATAL, PFNFY_SYSERR,
        "You can't create two different types of viewers in this"
        " version of the pfViewer interface!");
  } else
    _viewers->add(viewer);
}

int pfViewerManager::removeViewer(pfViewer* viewer)
{
  return _viewers->remove(viewer);
}

void pfViewerManager::config(int arg, ... )
{
  va_list ap;
  int category, numArgsProcessed = 0;
  double frameRate;
  int phase;
  int frameRateSet = 0, phaseSet = 0, eventSamplingSet = 0;

  char *phaseString = 0;
  char *pfPhaseAsString[] = {
    "PFPHASE_LOCK",
    "PFPHASE_FLOAT",
    "PFPHASE_FREE_RUN",
    "PFPHASE_LIMIT",
    "PFPHASE_LOCK | PFPHASE_SPIN_DRAW",
    "PFPHASE_FLOAT | PFPHASE_SPIN_DRAW",
    "PFPHASE_FREE_RUN | PFPHASE_SPIN_DRAW",
    "PFPHASE_LIMIT | PFPHASE_SPIN_DRAW"
  };

  //
  // XXX -- TODO: setup this stuff so that it can be configured
  // via a .somethingrc file and also via environment variables.
  //
  va_start(ap, arg);
  category = arg;
  while(category != 0) { // while catgeory != NULL
    if(numArgsProcessed)
      category = va_arg(ap,int);
    else
      numArgsProcessed++;

    // else we already know the category.
    switch(category) {
    case 0: // end of varag list (NULL terminator)
      break;
    case PFVMAN_FRAME_RATE:
      frameRate = va_arg(ap,double);
      pfNotify(PFNFY_INFO, PFNFY_PRINT, 
               "pfViewerManager::config(), frame rate set to %g\n",
               frameRate);
      frameRateSet = 1;
      break;
    case PFVMAN_PHASE:
      phase = va_arg(ap,int);

      if(phase & PFPHASE_SPIN_DRAW)
        phaseString = pfPhaseAsString[phase ^ PFPHASE_SPIN_DRAW + 4];
      else
        phaseString = pfPhaseAsString[phase];

      pfNotify(PFNFY_INFO, PFNFY_PRINT,
               "pfViewerManager::config(), phase set to %s\n",
               phaseString);

      phaseSet = 1;
      break;
    case PFVMAN_FORK_GUI:
      *_forkGUI = va_arg(ap,int);
      break;
    case PFVMAN_EVENT_SAMPLING:
      _eventSamplingFilename = pfMemory::strdup(va_arg(ap,char*),
                                                pfGetSharedArena());
      pfNotify(PFNFY_INFO, PFNFY_PRINT, 
               "pfViewerManager::config(), evpp filename set to %s\n",
               _eventSamplingFilename);
      eventSamplingSet = 1;
      break;
    case PFVMAN_RUN_TIME:
      _runTime = va_arg(ap,double);
      pfNotify(PFNFY_INFO, PFNFY_PRINT, 
               "pfViewerManager::config(), run time set to %g\n",
               _runTime);
      break;
    case PFVMAN_WIN_MODE:
      _winMode = va_arg(ap,int);
      pfNotify(PFNFY_INFO, PFNFY_PRINT,
               "pfViewerManager::config(), win mode set to %d\n",
               _winMode);
      break;
    default:
      pfNotify(PFNFY_WARN, PFNFY_PRINT,
               "unknown parameter passed for pfViewerManager::config() = %d",
               category);
      category = va_arg(ap,int); // grab following argument just for fun ...
      break;
    }
  }
  va_end(ap);

  if(eventSamplingSet)
    if(_eventSamplingFilename)
      pfInitializeEvents();


  // initiate multi-processing mode set in pfMultiprocess call
  pfConfig();

  if(frameRateSet)
    pfFrameRate(frameRate);
  if(phaseSet)
    pfPhase(phase);

  // specify directories where geometry and textures exist
  if (!(getenv("PFPATH"))) {
    pfFilePath(
               "."
               ":./data"
               ":../data"
               ":../../data"
               ":/usr/share/Performer/data"
               );
    pfNotify(PFNFY_INFO, PFNFY_PRINT,
             "FilePath: %s", pfGetFilePath());
  }
}

void pfViewerManager::config()
{
  config(0); // no arguments, Linux does not like NULL as param here ...
}

void pfViewerManager::setExitFlag()
{
  *_exitFlag = 1;
}

void pfViewerManager::mainLoop()
{
  pid_t _fpid = 0;

  int i;
  PFASSERTALWAYS(getNumViewers());

  //
  // we can have a very simple loop for the viewers that don't derive
  // from pfGUIViewer. 
  //
  if(getViewer(0)->getType()->isDerivedFrom(pfSimpleViewer::getClassType())) {
    // make sure the pipe window is visible.
#if 0
    if(!getViewer(0)->getPipeWindow()->isOpen())
      pfNotify(PFNFY_FATAL,PFNFY_PRINT,"Window not open ... exiting.");
#endif

    if(pfViewerManager::isUsingPFUEvents())
      for(i=0; i<getNumViewers(); i++)
        getViewer(i)->initInput(PFUINPUT_X);

    while(!*_exitFlag)
      simFrame();
  }

  // else we derive from pfGUIViewer, things are a tidbit more
  // tricky in this case ...
  if(*_forkGUI) {
    if((_fpid = fork()) < 0)
       pfNotify(PFNFY_FATAL, PFNFY_SYSERR, "fork of GUI process failed");
    else if(_fpid) 
      pfNotify(PFNFY_NOTICE,PFNFY_PRINT, "gui running in PID = %d",_fpid);
    if(!_fpid) {
      atexit(exitCatcher);
      doGUI();
      exit(0);
    }

    for(i=0; i<getNumViewers(); i++)
      while(!getViewer(i)->getXWin())
        sginap(1);
    initPipes();

    while(!*_exitFlag)
      simFrame();
  } else {
    for(i=0; i<getNumViewers(); i++) 
      ((pfGUIViewer*)getViewer(i))->addWorkProc();
    initPipes();
    doGUI();
  }
}

void pfViewerManager::finish()
{
  if(_eventSamplingFilename) {
    pfNotify(PFNFY_INFO, PFNFY_PRINT,
             "pfViewerManager::finish(), writing sampling data to file: %s",
             _eventSamplingFilename);
    pfEventSampleOff();
    pfWriteEvents(_eventSamplingFilename);
  }

  for(int i=0; i<_viewers->getNum(); i++) {
    pfViewer *v = (pfViewer *)_viewers->get(i);
    while(pfGetRef(v)) 
      v->unref();
    delete v;
  }

  pfDelete(_viewers);

  if(_mouse) pfFree(_mouse);
  if(_events) pfFree(_events);

  // terminate cull and draw processes (if they exist)
  pfExit();

  // exit to operating system
  exit(0); // XXX -- necessary?
}

void pfViewerManager::initPipes()
{
  for(int i=0; i<_viewers->getNum(); i++) {
    pfViewer *viewer = getViewer(i);

    pfPipeWindow *pipeWindow = viewer->getPipeWindow();
    
    if(viewer->getType()->isDerivedFrom(pfGUIViewer::getClassType())) {
      pfGUIViewer *v = (pfGUIViewer *)viewer;

      if(!v->isShowing()) {
        v->show();
        v->setShowing(1); // this will release the waiting application process
      }

      if (!v->getXWin())
        pfNotify(PFNFY_WARN,PFNFY_PRINT, "No GFX Window!!" );
    }

    Display *dpy = _forkGUI ? NULL : viewer->getDisplay();

    pipeWindow->setWSDrawable(dpy, viewer->getGXWin());
    pipeWindow->setWSWindow(dpy, viewer->getXWin());

    if(pfViewerManager::isUsingPFUEvents()) {
      long theEventmask = 
        (FocusChangeMask | ExposureMask | VisibilityChangeMask |
         /* StructureNotifyMask | */
         KeyPressMask | KeyReleaseMask | 
         ButtonPressMask | ButtonReleaseMask |
         PointerMotionMask);

      XSelectInput(viewer->getDisplay(), viewer->getGXWin(), theEventmask);

      viewer->initInput(_forkGUI ? PFUINPUT_NOFORK_X : PFUINPUT_NOFORK_X);
    }
  }
}

void pfViewerManager::processEvents()
{
  int i;
  
  for(i=0; i<_events->numDevs; i++) {
    int dev = _events->devQ[i];
    // int val = _events->devVal[i];
    if(_events->devCount[dev] > 0 && dev == PFUDEV_REDRAW) {
      pfuRedrawGUI();
      _events->devCount[dev] = 0;
      break; // this is all we care about. let the user handle the rest.
    }
  }
}

int pfViewerManager::simFrame()
{
  pfSync();

  if(_usingPFUEvents) {
    pfuGetMouse(_mouse);
    // fprintf(stderr,"mouse: %d, %d\n",_mouse->xpos,_mouse->ypos);
  }

  int y, z, numChannels=0;

  void *data = 0;
  funcPtr *fPtr = getPostSyncFuncPtr(&data);

  for(z=0; z<_viewers->getNum(); z++)  {
    pfViewer *viewer = (pfViewer *)_viewers->get(z);
    viewer->updateView(); // set view parameters

    if(fPtr)
      (*fPtr)(viewer,data);
    
    for(y=0, numChannels = viewer->getNumChannels(); y<numChannels; y++)
      viewer->getChannel(y)->setView(viewer->getView().xyz, viewer->getView().hpr);
  }

  // initiate traversal using current state
  pfFrame();

  if(_usingPFUEvents) {
    pfuGetEvents(_events);
    // call our version of this function first in order to ensure
    // that we update the GUI if necessary
    processEvents();
    // first call the user's version of the function to process events
    // and then ours
    if(_processEventsFuncPtr) {
      (*_processEventsFuncPtr)(_events);
    }

    _events->numDevs = 0;
    _events->numKeys = 0;

    pfuUpdateGUI(_mouse); // XXX -- what if there is no GUI?
  }

  fPtr = getPostFrameFuncPtr(&data);

  for(z=0; z<_viewers->getNum(); z++) {
    pfViewer *viewer = (pfViewer *)_viewers->get(z);

    if(fPtr)
      (*fPtr)(viewer,data);

    if (viewer->getLoadNewModelFlag())
      // load named database in place of current one
      viewer->loadModel((char *)viewer->getLoadFilename());

    int xSize, ySize;
    // read window origin and size (it may have changed)
    // XXX relegate this to a structure notify callback and avoid
    // doing this every frame
    pfPipeWindow *pw = viewer->getChannel(0)->getPWin();

    pw->getSize(&xSize,&ySize);
    pw->setSize(xSize,ySize);  
  }

  if(_runTime > 0.0) {
    if(pfGetTime() >= _runTime)
      *_exitFlag = 1;
  }

  if(*_exitFlag) {
    finish();
    return TRUE;
  }
    
  // note that for GTK the return value here must be set to true
  // while for Motif the return value must be set to false.
  return _returnValueForCallbacks; // don't remove this callback.
}

pfViewer * pfViewerManager::getViewer(int i)
{
  PFASSERTALWAYS(_viewers);
  return (pfViewer *)_viewers->get(i);
}

int pfViewerManager::getNumViewers()
{
  PFASSERTALWAYS(_viewers);
  return _viewers->getNum();
}

void pfViewerManager::usingPFUEvents(int onOrOff)
{
  _usingPFUEvents = onOrOff;

  if(onOrOff) {
    if(!_mouse)
      _mouse = (pfuMouse *)pfMalloc(sizeof(pfuMouse),pfGetSharedArena());
    if(!_events)
      _events = (pfuEventStream *)pfMalloc(sizeof(pfuEventStream),
                                           pfGetSharedArena());
  }
}

void pfViewerManager::setEventsFuncPtr(eventFuncPtr *ptr)
{
  _processEventsFuncPtr = ptr;
  if(ptr)
    usingPFUEvents(1);
}

void pfViewerManager::doGUI()
{
  PFASSERTALWAYS(getNumViewers());
  pfGUIViewer *g = (pfGUIViewer *)getViewer(0);

#ifdef __linux__
  prctl(PR_SET_PDEATHSIG, SIGHUP, 0, 0, 0);
#else
  prctl(PR_TERMCHILD);        // Exit when parent does
  sigset(SIGHUP, SIG_DFL);    // Exit when sent SIGHUP by TERMCHILD
#endif

  if(!*_forkGUI)
    g->addWorkProc();
  else 
    for(int i=0; i<getNumViewers(); i++) {
      pfViewer *v = getViewer(i);
      if(!v->isShowing()) {
        v->show();
        v->setShowing(1);
      }
    }

  g->guiMainLoop();
}

char** pfViewerManager::getArgv()
{
  return _argv;
}

void pfViewerManager::setPostFrameFuncPtr(funcPtr* f, void* data)
{
  _postFrameFuncPtr = f;
  _postFrameData = data;
}

funcPtr* pfViewerManager::getPostFrameFuncPtr(void** data)
{
  *data = _postFrameData;
  return _postFrameFuncPtr;
}

void pfViewerManager::setPostSyncFuncPtr(funcPtr* f, void* data)
{
  _postSyncFuncPtr = f;
  _postSyncData = data;
}

funcPtr* pfViewerManager::getPostSyncFuncPtr(void** data)
{
  *data = _postSyncData;
  return _postSyncFuncPtr;
}

void pfViewerManager::setReturnValueForCallbacks(int value)
{
  _returnValueForCallbacks = value;
}

int pfViewerManager::getWinMode()
{
  return _winMode;
}

pfType* pfViewerManager::getClassType()
{
  return classType;
}

int pfViewerManager::forkedGUI()
{
  return *_forkGUI;
}

int pfViewerManager::getArgc()
{
  return _argc;
}
