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

// pfViewkitViewer
#include "pfViewkitViewer.h"

#include <Vk/VkApp.h>
#include <Vk/VkSimpleWindow.h>
#include <Xm/Frame.h>
#ifndef MESA
#include <X11/GLw/GLwMDrawA.h>      // header for OpenGL Motif widget
#else
#include <GL/GLwMDrawA.h>           // header for OpenGL Motif widget
#endif

//
// the following methods need to be pragma weak'ed in order to ensure
// that people can link their Performer programs without requiring
// the Viewkit library. If you add any Viewkit calls to the code
// in this file be sure to update the list of pragma weak symbols!
//
// VkComponent::baseWidget(void) const
// VkSimpleWindow::VkSimpleWindow(const char*,Arg*,unsigned int)
//
// note that VkApp::appContext() is inlined so there is no need
// to do a pragma weak for it.
//
// we should come up with a way to automagically generate the following
// based on output from nm and nm -C.
//

#ifdef __sgi

//
// strangely enough, the two methods we want to pragma weak
// have the same mangled name, regardless of wether or not
// they are compiled in n32 or n64 mode. Huh.
//
#if (_MIPS_SIM == _ABIN32)
#pragma weak baseWidget__11VkComponentCGv
#pragma weak __ct__14VkSimpleWindowGPCcP3ArgUi
#else
#if (_MIPS_SIM == _ABI64)
#pragma weak baseWidget__11VkComponentCGv
#pragma weak __ct__14VkSimpleWindowGPCcP3ArgUi
#else // O32

// for o32 we can't use the pragma weak stuff, unfortunately.
#include <dlfcn.h>

static void *vkLib = 0;

// Widget VkComponent::baseWidget(void) const
extern "C"
Widget baseWidget__11VkComponentCGv(VkComponent *p) 
{
  typedef Widget (*funcPtr)(VkComponent *);
  static funcPtr fptr = 0;

  if(!vkLib)
    vkLib = dlopen("libvk.so", RTLD_LAZY);
  if(!vkLib)
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,"unable to bind libvk.so.");

  if(!fptr)
    fptr = (funcPtr)dlsym(vkLib,"baseWidget__11VkComponentCGv");
  if(!fptr)
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,"unable to bind method "
	"VkComponent::baseWidget(void) const in libvk.so");

  return (*fptr)(p);
}

// VkSimpleWindow::VkSimpleWindow(const char*,Arg*,unsigned int)
extern "C"
void __ct__14VkSimpleWindowGPCcP3ArgUi(void *a,const char *b,Arg *c,unsigned int d)
{
  typedef void (*funcPtr)(void *,const char *,Arg *,unsigned int );
  static funcPtr fptr = 0;

  if(!vkLib)
    vkLib = dlopen("libvk.so", RTLD_LAZY);
  if(!vkLib)
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,"unable to bind libvk.so");

  if(!fptr)
    fptr = (funcPtr)dlsym(vkLib,"__ct__14VkSimpleWindowGPCcP3ArgUi");
  if(!fptr)
    pfNotify(PFNFY_FATAL,PFNFY_PRINT,"unable to bind method "
	"VkSimpleWindow::VkSimpleWindow(const char*,Arg*,unsigned int)");
  
  (*fptr)(a,b,c,d);
}

#endif // !N64
#endif // !N32

#else // __linux__
#pragma weak __14VkSimpleWindowPCcP3ArgUi
#pragma weak baseWidget__C11VkComponent
#endif



//## end module.additionalDeclarations


// Class pfViewkitViewer 

pfType* pfViewkitViewer::classType = 0;

void pfViewkitViewer::init()
{
  if(classType == NULL) {
    pfMotifViewer::init();
    classType = new pfType(pfMotifViewer::getClassType(), "pfViewkitViewer");
  }
}


pfViewkitViewer::pfViewkitViewer(VkApp* app, VkSimpleWindow* win,pfPipe* p, int numChannels, int stereoMode,int *attrs)
      : pfMotifViewer('A',p,numChannels,stereoMode,attrs), _app(0), _win(0)
{
  type = pfViewkitViewer::getClassType();
  _app = app;
  setTopLevelWidget(app->baseWidget());

  Widget topLevel;

  if(win == 0) 
    _win = new VkSimpleWindow("VkSimpleWindow");
  else
    _win = win;
  _mainWindow = topLevel = _win->mainWindowWidget();

  // set app context:
  setAppContext(_app->appContext());

  // determine what the top level widget is
  while(XtParent(topLevel))
    topLevel = XtParent(topLevel);
  setTopLevelWidget(topLevel);

  Widget frameParent =
   XtVaCreateManagedWidget("formParent",
                           xmFrameWidgetClass, Widget(_mainWindow),
                           XmNleftAttachment, XmATTACH_FORM,
                           XmNrightAttachment, XmATTACH_FORM,
                           XmNtopAttachment, XmATTACH_FORM,
                           XmNbottomAttachment, XmATTACH_FORM,
                           NULL);

  Display *dsp = XtDisplay(frameParent);
  int config = 0;

  setDisplay(dsp);

  XVisualInfo *vi = pfChooseFBConfigData((void **)&config,dsp,-1,NULL,
                                         pfGetSharedArena());

  _glWidget = XtVaCreateManagedWidget("glWidget",
                                      glwMDrawingAreaWidgetClass, frameParent,
                                      GLwNvisualInfo, vi,
                                      XmNwidth, getWidth(),
                                      XmNheight, getHeight(),
                                      XmNleftAttachment, XmATTACH_FORM,
                                      XmNrightAttachment, XmATTACH_FORM,
                                      XmNtopAttachment, XmATTACH_FORM,
                                      XmNbottomAttachment, XmATTACH_FORM,
			// XXX set offsets to zero for all sides.
                                      NULL);
  setWidget(_glWidget);
  XtAddEventHandler(Widget(_glWidget), StructureNotifyMask,
                    FALSE, (XtEventHandler)getTopInput, this);
}


pfViewkitViewer::~pfViewkitViewer()
{
}

pfType* pfViewkitViewer::getClassType()
{
  return classType;
}

void pfViewkitViewer::guiMainLoop()
{
  _app->run();
}

void pfViewkitViewer::show()
{
  _win->show();
  setXWin(XtWindow(_glWidget)); 
  setGXWin(XtWindow(_glWidget));
}
