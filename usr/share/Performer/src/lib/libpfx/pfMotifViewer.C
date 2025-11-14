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

#include <Performer/pf/pfPipeWindow.h>

#include "pfViewerManager.h"
#include "pfDrawAction.h"
#include "pfSimpleDrawAction.h"

// pfMotifViewer
#include "pfMotifViewer.h"

#include "pfViewerManager.h"
#include <Xm/MainW.h>               // various Motif widget headers
#include <Xm/Xm.h>
#include <Xm/Text.h>
#include <Xm/RowColumn.h>
#include <Xm/PushB.h>
#include <Xm/ToggleB.h>
#include <Xm/FileSB.h>
#include <Xm/CascadeB.h>
#include <Xm/Frame.h>
#include <Xm/Form.h>
#include <Xm/ToggleBG.h>
//#include <Xm/PanedW.h>

#if !defined(MESA) && !defined(__ia64__) \
    && !defined(AMD64) && !defined(__GCC3_3__) && !defined(__i386__)
#include <X11/GLw/GLwMDrawA.h>      // header for OpenGL Motif widget
#else
#include <GL/GLwMDrawA.h>           // header for OpenGL Motif widget
#endif

// Class pfMotifViewer 
pfType* pfMotifViewer::classType = 0;

pfMotifViewer::pfMotifViewer(char ,pfPipe *p,int numChannels,int stereoMode,int *attrs) : pfGUIViewer(p,numChannels,stereoMode,attrs), _appContext(0), _workId(0L), _topLevel(0), _glWidget(0)
{
  type = pfMotifViewer::getClassType();
  pfViewerManager::setReturnValueForCallbacks(FALSE);
}

pfMotifViewer::pfMotifViewer(Widget parent,pfPipe* p, int numChannels, int stereoMode,int *attrs)
      : pfGUIViewer(p,numChannels,stereoMode,attrs), _appContext(0), _workId(0L), _topLevel(0), _glWidget(0)
{
  type = pfMotifViewer::getClassType();
  pfViewerManager::setReturnValueForCallbacks(FALSE);

  int parentSpecified = 1;

  if(parent == NULL) {
    int argc = pfViewerManager::getArgc();
    char **argv = pfViewerManager::getArgv();

    static String appDefaults[] = {
      "*.sgiMode: True",
      "*.useSchemes: all",
      NULL
    };

    parentSpecified = 0;

    _topLevel = XtVaAppInitialize(&_appContext, "pfMotifViewer", NULL, 0,
                                  &argc, argv,
                                  appDefaults, NULL);

    _mainWindow = XmCreateMainWindow(_topLevel, "mainWindow", NULL, 0);
    XtManageChild(Widget(_mainWindow));
  } else {
    _mainWindow = parent;

    // determine what the top level widget is
    _topLevel = parent;
    while(XtParent(_topLevel))
      _topLevel = XtParent(_topLevel);
  }

  // determine app context based on value of parent widget
  _appContext = XtWidgetToApplicationContext((Widget)_mainWindow);

  PFASSERTALWAYS(_mainWindow && _appContext);

  Widget formParent =
   XtVaCreateManagedWidget("formParent",
                           xmFormWidgetClass, Widget(_mainWindow),
                           XmNleftAttachment, XmATTACH_FORM,
                           XmNrightAttachment, XmATTACH_FORM,
                           XmNtopAttachment, XmATTACH_FORM,
                           XmNbottomAttachment, XmATTACH_FORM,
                           NULL);

  if(!parentSpecified) {
    XmMainWindowSetAreas(Widget(_mainWindow), NULL, NULL, NULL, NULL,
                         formParent);
    parent = formParent;
  }
  
  Display *dsp = XtDisplay(formParent);
  int config = 0;

  setDisplay(dsp);

  XVisualInfo *vi = getPipeWindow()->getFBConfig();

  if(!vi)
    vi = pfChooseFBConfigData((void **)&config,dsp,-1,NULL,
                              pfGetSharedArena());

  if(!vi) // bad ...
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,"Unable to find visual with which"
             " to create gl drawing area widget. Exiting");

  _glWidget = XtVaCreateManagedWidget("glWidget",
                                      glwMDrawingAreaWidgetClass, formParent,
                                      GLwNvisualInfo, vi,
                                      XmNwidth, getWidth(),
                                      XmNheight, getHeight(),
                                      XmNleftAttachment, XmATTACH_FORM,
                                      XmNrightAttachment, XmATTACH_FORM,
                                      XmNtopAttachment, XmATTACH_FORM,
                                      XmNbottomAttachment, XmATTACH_FORM,
                                      NULL);

  setWidget(_glWidget);
  XtAddEventHandler(Widget(_glWidget), StructureNotifyMask,
                    FALSE, (XtEventHandler)getTopInput, this);
}

pfMotifViewer::~pfMotifViewer()
{
}

void pfMotifViewer::init()
{
  if(classType == NULL) {
    pfGUIViewer::init();
    classType = new pfType(pfGUIViewer::getClassType(), "pfMotifViewer");
  }
}

pfType* pfMotifViewer::getClassType()
{
  return classType;
}

void pfMotifViewer::getTopInput(Widget , void* callData, XEvent *event)
{
  pfGUIViewer *v = (pfGUIViewer *)callData;
  switch(event->type) {
  case MapNotify: v->mapUnmapCB(PFGUI_MAP); break;
  case UnmapNotify: v->mapUnmapCB(PFGUI_UNMAP); break;
  default: break;
  }
}

void pfMotifViewer::addWorkProc()
{
  _workId = XtAppAddWorkProc(_appContext,(XtWorkProc)pfViewerManager::simFrame,0);
}

void pfMotifViewer::removeWorkProc()
{
  XtRemoveWorkProc(_workId);
}

void pfMotifViewer::guiMainLoop()
{
  XtAppMainLoop(_appContext);
}

void pfMotifViewer::show()
{
  XtRealizeWidget(_topLevel);
  XSync(XtDisplay(_topLevel), FALSE);
  setXWin(XtWindow(_topLevel));
  setGXWin(XtWindow(_glWidget));
}

void pfMotifViewer::setTopLevelWidget(Widget widget)
{
  _topLevel = widget;
}

Widget pfMotifViewer::getTopLevelWidget()
{
  return _topLevel;
}

XtAppContext pfMotifViewer::getAppContext()
{
  return _appContext;
}

void pfMotifViewer::setAppContext(XtAppContext appContext)
{
  _appContext = appContext;
}

long pfMotifViewer::getWorkId()
{
  return long(_workId);
}
