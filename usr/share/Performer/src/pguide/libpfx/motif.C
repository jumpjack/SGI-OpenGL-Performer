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
#include <Performer/pfx/pfMotifViewer.h>
#include <Performer/pfx/pfSimpleDrawAction.h>

#include <Xm/MainW.h>               // various Motif widget headers
#include <Xm/Xm.h>
#include <Xm/Text.h>
#include <Xm/RowColumn.h>
#include <Xm/PushB.h>
#include <Xm/ToggleB.h>
#include <Xm/FileSB.h>
#include <Xm/CascadeB.h>
#include <Xm/Form.h>
#include <Xm/ToggleBG.h>
#include <Xm/PanedW.h>
#include <stdlib.h>


// XXX -- Globals
Widget topLevel = 0, formParent = 0;
XtAppContext appContext = 0;
pfMotifViewer *viewer = 0;

static void quitCB(Widget, XtPointer ,XtPointer ) 
{ 
  pfViewerManager::setExitFlag(); 
}

static void loadFileCB(Widget w,XtPointer ,XtPointer callData)
{ 
  XmFileSelectionBoxCallbackStruct *cbs = 
	(XmFileSelectionBoxCallbackStruct *)callData;

  if(!cbs) return;

  char *loadfile;
  if(!XmStringGetLtoR(cbs->value,XmFONTLIST_DEFAULT_TAG, &loadfile))
    return;
  viewer->loadModel(loadfile);
  XtFree(loadfile);
  XtUnmanageChild(w);
}

static void openCB(Widget w,XtPointer ,XtPointer )
{
  static Widget fsDialog = NULL;
 
  if(!fsDialog) {
    fsDialog = XmCreateFileSelectionDialog(w,"w",NULL,0);
    XtAddCallback(fsDialog,XmNokCallback,loadFileCB,NULL);
    XtAddCallback(fsDialog,XmNcancelCallback,
		(XtCallbackProc)XtUnmanageChild, NULL);
  }

  XtManageChild(fsDialog);
}

void setupMotif(int argc,char **argv)
{
  static String appDefaults[] = {
    "*.sgiMode: True", 
    "*.useSchemes: all",
    NULL
  };

  topLevel =
    XtVaAppInitialize(&appContext,"pfMotifViewer Demo", NULL, 0,
		      &argc,argv,appDefaults, NULL); 

  Widget mainWindow = XmCreateMainWindow(topLevel, "mainWindow", NULL, 0);
  XtManageChild(mainWindow);

  Widget menuBar = XmCreateMenuBar(mainWindow, "menuBar", NULL, 0);
  XtManageChild(menuBar);

  // file -> open
  Widget menuPane = XmCreatePulldownMenu(menuBar, "menuPane", NULL, 0);
  Widget btn = XmCreatePushButton(menuPane, "Open ...", NULL, 0);
  XtAddCallback(btn, XmNactivateCallback, openCB, NULL);
  XtManageChild(btn);

  // file -> quit
  btn = XmCreatePushButton(menuPane, "Quit", NULL, 0);
  XtAddCallback(btn, XmNactivateCallback, quitCB, NULL);
  XtManageChild(btn);
  
  // menu bar -> file menu
  Arg args[8];
  XtSetArg(args[0], XmNsubMenuId, menuPane);
  Widget cascade = XmCreateCascadeButton(menuBar,"File",args,1);
  XtManageChild(cascade);

  formParent = XtVaCreateManagedWidget("formParent",
	xmPanedWindowWidgetClass, mainWindow,	
	XmNleftAttachment, XmATTACH_FORM,
	XmNrightAttachment, XmATTACH_FORM,
	XmNtopAttachment, XmATTACH_FORM,
	XmNbottomAttachment, XmATTACH_FORM,
	NULL);  

  XmMainWindowSetAreas(mainWindow,menuBar,NULL,NULL,NULL,formParent);
}

int main(int argc,char **argv) 
{
  pfViewerManager::init(argc,argv); 
  pfViewerManager::config(PFVMAN_FORK_GUI, getenv("FORKGUI")?1:0, NULL);

  setupMotif(argc,argv);

  // create viewer
  viewer = new pfMotifViewer(formParent);

  if(argv[1])
    viewer->loadModel(argv[1]);

  pfDrawAction *da = viewer->getDrawAction();
  if(da->isOfType(pfSimpleDrawAction::getClassType()))
    ((pfSimpleDrawAction *)da)->setDrawStatsStatus(1);

  pfViewerManager::mainLoop();
}
