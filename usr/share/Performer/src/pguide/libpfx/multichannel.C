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

#include <stdlib.h>

int main(int argc,char **argv) 
{
  pfViewerManager::init(argc,argv); 
  pfViewerManager::config();
  
#define NUM_CHANNELS 4

  pfSimpleViewer *viewer = new pfSimpleViewer(pfGetPipe(0),NUM_CHANNELS);

  int i;
  for(i=0; i<NUM_CHANNELS; i++)
    viewer->getChannel(i)->setViewport((i+1&0x2)*0.25f,
                                       (i+1&0x2)*0.25f + 0.5f,
                                       (i&0x2)*0.25f,
                                       (i&0x2)*0.25f + 0.5f);

  /*
   *
   * Now for each of the channels let's create a new draw action but
   * with slightly different properties. Not necessary, but a nice
   * demonstration of what can be done with draw actions.
   *
   */
  for(i=0; i<NUM_CHANNELS; i++) {
    pfSimpleDrawAction *da = new pfSimpleDrawAction();

    da->setDrawStyle(PFUSTYLE_FILLED + i);
    viewer->setDrawAction(i,da);

    // turn on stats for every other channel
    if(i%2)
      da->setDrawStatsStatus(1);

    // print out the properties for this draw action
    da->print(PFTRAV_SELF,PFPRINT_VB_INFO,"",stderr);
  }

  if(argv[1])
    viewer->loadModel(argv[1]);

  pfViewerManager::mainLoop();
}
