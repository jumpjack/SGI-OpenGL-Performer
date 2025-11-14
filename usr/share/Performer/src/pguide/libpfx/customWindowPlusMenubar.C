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
#include <Performer/pfx/pfGTKViewer.h>

// XXX -- Globals
GtkWidget *table = 0;
GtkWidget *mainWindow = 0;
pfGTKViewer *viewer = 0;

static void quitCB(GtkMenuItem *,gpointer ) 
{ 
  pfViewerManager::setExitFlag(); 
}

static void fileDialogCancelCB(GtkButton *,gpointer data)
{ 
  gtk_widget_destroy(GTK_WIDGET(data)); 
}

static void fileDialogOKCB(GtkButton *,gpointer data)
{
  viewer->loadModel(gtk_file_selection_get_filename(GTK_FILE_SELECTION(data)));
  gtk_widget_destroy(GTK_WIDGET(data));
}

static void openCB(GtkMenuItem *,gpointer )
{
  GtkWidget *dialog = gtk_file_selection_new( "Select model to open" );
   
  gtk_signal_connect(GTK_OBJECT(GTK_FILE_SELECTION(dialog)->ok_button),
                     "clicked", GTK_SIGNAL_FUNC(fileDialogOKCB), dialog);
  gtk_signal_connect(GTK_OBJECT(GTK_FILE_SELECTION(dialog)->cancel_button ),
                     "clicked", GTK_SIGNAL_FUNC(fileDialogCancelCB), dialog);
			
  gtk_file_selection_complete(GTK_FILE_SELECTION(dialog), "*.pfb" );
  gtk_file_selection_hide_fileop_buttons(GTK_FILE_SELECTION(dialog));
  gtk_window_set_modal(GTK_WINDOW(dialog), TRUE );
  gtk_widget_show( dialog );
}

void setupGtk(int argc,char **argv)
{
  GtkWidget *menuBar, *fileMenuItem, *fileMenu, *item;

  gtk_init(&argc,&argv);
  mainWindow = gtk_window_new( GTK_WINDOW_TOPLEVEL );

  gtk_window_set_title( GTK_WINDOW( mainWindow ), 
                        "pfGtk Example with custom decorations" );

  table = gtk_table_new(2,1,FALSE); 

  menuBar = gtk_menu_bar_new();

  // file menu item
  fileMenuItem = gtk_menu_item_new_with_label( "File" );
  gtk_menu_bar_append( GTK_MENU_BAR( menuBar ), fileMenuItem );
  fileMenu = gtk_menu_new();

  // option option 
  item = gtk_menu_item_new_with_label( "Open" );
  gtk_menu_append( GTK_MENU( fileMenu ), item );
  gtk_signal_connect( GTK_OBJECT( item ), "activate",
                      GTK_SIGNAL_FUNC( openCB ), NULL );

  // quit option
  item = gtk_menu_item_new_with_label( "Quit" );
  gtk_menu_append( GTK_MENU( fileMenu ), item );
  gtk_signal_connect( GTK_OBJECT( item ), "activate",
                      GTK_SIGNAL_FUNC( quitCB ), NULL );

  gtk_menu_item_set_submenu( GTK_MENU_ITEM( fileMenuItem ), fileMenu );

  gtk_table_attach(GTK_TABLE(table),menuBar,
                   0, 1, 0, 1,
                   GtkAttachOptions(GTK_FILL | GTK_EXPAND | GTK_SHRINK),
                   GtkAttachOptions(GTK_FILL),
                   0, 0 );
}

int main(int argc,char **argv) 
{
  pfViewerManager::init(argc,argv); 
  pfViewerManager::config();

  setupGtk(argc,argv);

  // create viewer
  viewer = new pfGTKViewer(mainWindow);

  // setup attachments
  gtk_table_attach(GTK_TABLE( table ), 
		   GTK_WIDGET((GtkWidget *)viewer->getWidget()),
                   0, 1, 1, 2, 
                   GtkAttachOptions(GTK_FILL ), 
                   GtkAttachOptions(GTK_FILL  | GTK_EXPAND | GTK_SHRINK), 
                   0, 0 );

  gtk_container_add(GTK_CONTAINER(mainWindow),table);

  if(argv[1])
    viewer->loadModel(argv[1]);

  pfViewerManager::mainLoop();
}
