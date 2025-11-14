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

// pfGTKViewer
#include "pfGTKViewer.h"

#include "pfViewerManager.h"
#include <gtkgl/gtkglarea.h>

#ifndef _ABIO32
// the following statements will work for either n32, n64 or linux
// but not o32 ...
#pragma weak gtk_init
#pragma weak gtk_window_new
#pragma weak gtk_window_get_type
#pragma weak gtk_type_check_object_cast
#pragma weak gtk_window_set_title
#pragma weak gtk_table_new
#pragma weak gtk_quit_add_destroy
#pragma weak gtk_gl_area_new
#pragma weak gtk_gl_area_new_vargs
#pragma weak gtk_widget_get_type
#pragma weak gtk_widget_set_events
#pragma weak gtk_signal_connect
#pragma weak gtk_table_get_type
#pragma weak gtk_table_attach
#pragma weak gtk_widget_grab_focus
#pragma weak gtk_container_get_type
#pragma weak gtk_container_add
#pragma weak gtk_main
#pragma weak gtk_widget_show_all
#pragma weak gtk_idle_add
#pragma weak gtk_idle_remove
#pragma weak gdk_display
#pragma weak gdk_visual_lookup
#pragma weak gdk_gl_context_share_new
#pragma weak gtk_widget_push_colormap
#pragma weak gtk_widget_push_visual
#pragma weak gtk_type_new
#pragma weak gtk_widget_pop_visual
#pragma weak gtk_widget_pop_colormap
#pragma weak gdk_window_get_origin
#pragma weak gdk_window_get_size
#pragma weak gtk_gl_area_get_type
#pragma weak gdk_colormap_new
#else

#endif


// Class pfGTKViewer 

pfType* pfGTKViewer::classType = 0;

void pfGTKViewer::init()
{
  if(classType == NULL) {
    pfGUIViewer::init();
    classType = new pfType(pfGUIViewer::getClassType(), "pfGTKViewer");
  }
  pfViewerManager::setReturnValueForCallbacks(TRUE);
}

static GtkWidget* gtk_gl_area_with_x11_visual_new(Visual *vi)
{
#ifndef _ABIO32
  GdkVisual *visual;
  GdkGLContext *glcontext;
  GtkGLArea *gl_area;

  visual = gdk_visual_lookup(vi);
  if (visual == NULL)
    return NULL;

  glcontext = gdk_gl_context_share_new(visual, NULL, TRUE);
  if (glcontext == NULL)
    return NULL;

  /* use colormap and visual suitable for OpenGL rendering */
  gtk_widget_push_colormap(gdk_colormap_new(visual,TRUE));
  gtk_widget_push_visual(visual);
  
  gl_area = (GtkGLArea *)gtk_type_new (gtk_gl_area_get_type());
  gl_area->glcontext = glcontext;

  /* pop back defaults */
  gtk_widget_pop_visual();
  gtk_widget_pop_colormap();

  return GTK_WIDGET(gl_area);
#else
  pfNotify(PFNFY_FATAL,PFNFY_PRINT,"pfGTKViewer not supported in o32 ABI.");
  return (GtkWidget *)0;
#endif
}

pfGTKViewer::pfGTKViewer(GtkWidget* parent,pfPipe* p, int numChannels, int stereoMode,int *attrs)
      : pfGUIViewer(p,numChannels,stereoMode,attrs), _workId(0), _glArea(0)
{
  type = pfGTKViewer::getClassType();
  pfViewerManager::setReturnValueForCallbacks(TRUE);

#ifndef _ABIO32
  int parentSpecified = 1;
  if(parent == NULL) {
    int argc = pfViewerManager::getArgc();
    char **argv = pfViewerManager::getArgv();

    gtk_init(&argc,&argv);

    parentSpecified = 0;
    parent = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(parent), "pfGTKViewer Example");

    // XXX -- this is not quite what we want ...
    // probably best off using ICCM WM_PROTOCOLS WM_DELETE stuff ...
#if 0
    gtk_signal_connect(GTK_OBJECT(parent), "delete_event",
                       GTK_SIGNAL_FUNC(gtk_main_quit), NULL);
#endif
  }
  _mainWindow = parent;

  GtkWidget *table = gtk_table_new(1, 1, FALSE);
  
  setWidget(table);

  gtk_quit_add_destroy(1, GTK_OBJECT(table)); // XXX -- necessary?

  Display *dsp = GDK_DISPLAY();

  setDisplay(dsp);

  int config = 0;
  int *conf = &config;
  XVisualInfo *vi =
    pfChooseFBConfigData((void **)&(conf),
			 dsp, -1, NULL, pfGetSharedArena());
  
  void *ptr = 0;
  if(vi && vi->visual) {
    ptr = gtk_gl_area_with_x11_visual_new(vi->visual);
    if(ptr)
     _glArea = GTK_WIDGET(ptr);
  }

  if(!_glArea) {
    ptr = gtk_gl_area_new(conf);
    if(ptr)
      _glArea = GTK_WIDGET(ptr);
  } else {
    // last ditch effort to get some kind of visual ...
    ptr = gtk_gl_area_new_vargs(NULL,
                                GDK_GL_RGBA,
                                GDK_GL_RED_SIZE,1,
                                GDK_GL_GREEN_SIZE,1,
                                GDK_GL_BLUE_SIZE,1,
                                GDK_GL_DEPTH_SIZE,1,
                                GDK_GL_DOUBLEBUFFER,
                                GDK_GL_NONE);
    if(ptr)
      _glArea = GTK_WIDGET(ptr);
  }

  PFASSERTALWAYS(_glArea);

  // Events for widget must be set before X Window is created 

  gtk_widget_set_events( GTK_WIDGET( parent ), GDK_STRUCTURE_MASK );
  gtk_widget_set_events( GTK_WIDGET( _glArea ), 
                         GDK_KEY_PRESS_MASK | GDK_KEY_RELEASE_MASK |
                         GDK_BUTTON_PRESS_MASK | GDK_BUTTON_RELEASE_MASK |
                         GDK_POINTER_MOTION_HINT_MASK | GDK_FOCUS_CHANGE |
                         GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK );

  gtk_signal_connect( GTK_OBJECT( parent ), "map_event",
                      GTK_SIGNAL_FUNC( getTopInput ), this );
  gtk_signal_connect( GTK_OBJECT( parent ), "unmap_event",
                      GTK_SIGNAL_FUNC( getTopInput ), this );

  // set widget size
  GTK_WIDGET(_glArea)->requisition.width = getWidth();
  GTK_WIDGET(_glArea)->requisition.height = getHeight();

  gtk_table_attach( GTK_TABLE( table ), _glArea, 
                    0, 1, 0, 1,
                    GtkAttachOptions(GTK_EXPAND|GTK_FILL|GTK_SHRINK),
                    GtkAttachOptions(GTK_EXPAND|GTK_FILL),
                    0, 0 );

  gtk_widget_grab_focus( GTK_WIDGET( _glArea ) );

  if(!parentSpecified)
    gtk_container_add(GTK_CONTAINER(_mainWindow), GTK_WIDGET(table));
#else
  pfNotify(PFNFY_FATAL,PFNFY_PRINT,"pfGTKViewer not supported in o32 ABI.");
#endif
}


pfGTKViewer::~pfGTKViewer()
{
  //
  // the following is *NOT* correct ... but we may want
  // to do it anyhow ...
  //
  // gtk_main_quit();
}



pfType* pfGTKViewer::getClassType()
{
  return classType;
}

gint pfGTKViewer::getTopInput(GtkWidget* , GdkEvent* event, gpointer userData)
{
  pfGUIViewer *viewer = (pfGUIViewer *)userData;
  
  if(!viewer)
    return FALSE; // XXX should not happen, but does ...
  
  switch(event->type) {
  case GDK_MAP: viewer->mapUnmapCB(PFGUI_MAP); break;
  case GDK_UNMAP: viewer->mapUnmapCB(PFGUI_UNMAP); break;
  default: break;
  }

  return FALSE;
}

void pfGTKViewer::addWorkProc()
{
#ifndef _ABIO32
  _workId = gtk_idle_add((GtkFunction)pfViewerManager::simFrame,NULL);
#else
  pfNotify(PFNFY_FATAL,PFNFY_PRINT,"pfGTKViewer not supported in o32 ABI.");
#endif
}

void pfGTKViewer::removeWorkProc()
{
#ifndef _ABIO32
  gtk_idle_remove(_workId);
#else
  pfNotify(PFNFY_FATAL,PFNFY_PRINT,"pfGTKViewer not supported in o32 ABI.");
#endif
}

void pfGTKViewer::guiMainLoop()
{
  gtk_main();
}

void pfGTKViewer::show()
{
  //gtk_widget_show_all(GTK_WIDGET((GtkWidget *)getWidget()));
#ifndef _ABIO32
  gtk_widget_show_all(GTK_WIDGET(_mainWindow));
  Window w = GDK_WINDOW_XWINDOW(_glArea->window);
  
  setGXWin(w);
  setXWin(w);
#else
  pfNotify(PFNFY_FATAL,PFNFY_PRINT,"pfGTKViewer not supported in o32 ABI.");
#endif
}

long pfGTKViewer::getWorkId()
{
  return _workId;
}
