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

#include <Performer/pfx/pfViewerManager.h>
#include <Performer/pfx/pfSimpleViewer.h>
#include <Performer/pfx/pfSimpleDrawAction.h>

#include <Performer/pf/pfChannel.h>

#include <Performer/pfutil.h>
#include <Performer/pfui.h>

#include <stdlib.h>

pfSimpleDrawAction *da = 0;
pfuWidget *statsWidget = 0;

static 
void toggleStatsCB(pfuWidget *w)
{
  float val = pfuGetWidgetValue(w);

  if(da) {
    if(val == 1.0)
      da->setDrawStatsStatus(1);
    else
      da->setDrawStatsStatus(0);
  }
}

static
pfuPanel *initPanel()
{
  pfuPanel *pan = pfuNewPanel();
  if(!pan)
    return 0;

  float xOrigin, yOrigin, xSize, ySize;
  pfuGetPanelOriginSize(pan,&xOrigin,&yOrigin,&xSize,&ySize);
 
  pfuWidget *wid = pfuNewWidget(pan, PFUGUI_SWITCH, 0);
  statsWidget = wid;
  pfuWidgetDim(wid,0,0,  PFUGUI_BUTTON_MED_XSIZE, PFUGUI_BUTTON_YSIZE);
  pfuWidgetActionFunc(wid,toggleStatsCB);
  pfuWidgetLabel(wid,"stats");

  return pan;
}

static
void doGUI(pfPipeWindow *pw,pfChannel *channel)
{
  pfuInitGUI(pw);
  pfuPanel *guiPanel = initPanel();
  if(!guiPanel)
    pfExit();

  pfuGUIViewport(0.0f, 1.0f, 0.0f, 0.1f);
  pfuEnablePanel(guiPanel);
  pfuEnableGUI(1);

  float foo, top;
  pfuGetGUIViewport(&foo,&foo,&foo,&top);
  channel->setViewport(0.0f, 1.0f, top, 1.0f);
}

static void
ProcessInputIO(pfuEventStream *pfevents)
{
  int i,j,key;
  int dev;
    
  for (j=0; j < pfevents->numDevs; j++)
  {
    dev = pfevents->devQ[j];
    if (pfevents->devCount[dev] > 0)
    {
      if(dev == PFUDEV_KEYBD) {
        for(i=0; i<pfevents->numKeys; i++)
        {
          key = pfevents->keyQ[i];
          if (pfevents->keyCount[key])
          {	// key was pressed count times
            switch(key)
            {
            case 27:	// ESC
              pfViewerManager::setExitFlag();
              break;
            case 'g':
            case 'G':
              da->setDrawStatsStatus(!da->getDrawStatsStatus());
              if(statsWidget)
                pfuWidgetValue(statsWidget,
                               da->getDrawStatsStatus());
              break;
            default:
              break;
            }
          }
        }
        // XXX this is very important or else future keybd events
        // will be lost !!!
        //
        pfevents->devCount[dev] = 0; // mark device done
      } // if dev == keyboard
    } // if have device
  } // for each device
}

int main(int argc,char **argv) 
{
  pfViewerManager::init(argc,argv);
  pfViewerManager::config();
  
  pfViewer *viewer = new pfSimpleViewer();

  pfViewerManager::setEventsFuncPtr(ProcessInputIO);
  doGUI(viewer->getPipeWindow(),viewer->getChannel(0));

  // XXX -- make sure it's a pfSimpleDrawAction.
  da = (pfSimpleDrawAction *)viewer->getDrawAction(0);

  if(argv[1])
    viewer->loadModel(argv[1]);

  pfViewerManager::mainLoop();
}
