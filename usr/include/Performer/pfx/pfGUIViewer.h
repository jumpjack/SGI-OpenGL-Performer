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

#ifndef pfGUIViewer_h
#define pfGUIViewer_h 1

// pfViewer
#include "pfViewer.h"

#include <Performer/pf.h>

#include <sys/types.h>
#include <signal.h>
#include "pfViewerManager.h"

#define PFGUI_MAP 0
#define PFGUI_UNMAP 1

#define PFGUIVIEWER ((pfGUIViewer*)_pfCurrentBuffer->pf_indexUpdatable(this))

#define PFGUIVIEWERBUFFER ((pfGUIViewer*)buf->pf_indexUpdatable(this))

class pfGUIViewer : public pfViewer
{
  public:
      virtual ~pfGUIViewer();

      static void init();
      static pfType* getClassType();

      int mapUnmapCB(int eventType);
      virtual void addWorkProc() = 0;
      virtual void guiMainLoop() = 0;
      void setWidget(void* widget);
      void* getWidget();
      virtual void show() = 0;
      void* getMainWindow();

  protected:
      pfGUIViewer(pfPipe* p = NULL, int numChannels = 1, int stereoMode = PFVIEWER_MONO,int *attrs = NULL);

      virtual void removeWorkProc() = 0;
      virtual long getWorkId() = 0;
      void* _mainWindow;

  private:
      static pfType* classType;
      pid_t _drawPID;
      void* _widget;
};

// Class pfGUIViewer 

#endif


