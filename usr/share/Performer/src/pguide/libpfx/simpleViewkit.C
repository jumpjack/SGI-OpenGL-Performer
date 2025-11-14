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

//
// this is basically a re-write of simple.C but
// with the new pfViewer interface.
//

#include <stdlib.h>
#include <Vk/VkApp.h>
#include <Vk/VkApp.h>
#include <Vk/VkWindow.h>
#include <Vk/VkSubMenu.h>
#include <Performer/pf/pfLightSource.h>
#include <Performer/pr/pfWindow.h>
#include <Performer/pfx/pfViewkitViewer.h>
#include <Performer/pfx/pfViewerManager.h>

static void quitCB(Widget,XtPointer,XtPointer)
{
  pfViewerManager::setExitFlag();
}

static
void postFrameFunc(pfViewer *viewer,void *data)
{
  float      s, c;
  float      radius = *(float *)data;

  float t = pfGetTime();

  pfSinCos(45.0f*t, &s, &c);
  pfCoord view;
  view.hpr.set(45.0f*t, -10.0f, 0);
  view.xyz.set( 2.0f * radius * s,
               -2.0f * radius *c,
                0.5f * radius);

  viewer->setView(view);
}

int main (int argc, char *argv[])
{
  pfViewkitViewer *viewer = 0;

  if(argv[1] == NULL)
    exit(1); // must specify filename on command line

  pfViewerManager::init(argc,argv);
  pfViewerManager::config(PFVMAN_RUN_TIME, double(20.0), 
			  NULL);

  // Create Performer Window

#define TITLE "OpenGL Performer/Viewkit demo"
  VkApp *app = new VkApp(TITLE, &argc,argv);
  VkWindow *win = new VkWindow(TITLE);
  VkSubMenu *pane = win->addMenuPane("File");

  pane->useWorkProcs(0);
  pane->useOverlayMenus(1);
  pane->addConfirmFirstAction("Quit",quitCB);

  viewer = new pfViewkitViewer(app,win);

  viewer->loadModel(argv[1]);

  // determine extent of scene's geometry
  pfSphere bsphere;
  viewer->getSceneGraph()->getBound(&bsphere);
  pfViewerManager::setPostFrameFuncPtr(postFrameFunc,&(bsphere.radius));

  // by default, when creating a pfViewer, a EarthSky model will
  // be attached to the channel(s) and we don't want it so setting it
  // to NULL will get rid of it.
  viewer->setESky(NULL);

  // although the constructor for pfLightSource will set the position
  // for the light to (0,0,1,0), the pfViewer constructor sets the
  // light's position to (-1,-1,2,0). Let's change it so this looks
  // more like what we are used to seeing in simple.C
  viewer->getHeadLight()->setPos(0.0f, 0.0f, 1.0f, 0.0f);

  pfViewerManager::mainLoop();
}
