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

#include <Performer/pf/pfGroup.h>
#include <Performer/pr/pfGeoSet.h>
#include <Performer/pf/pfGeode.h>
#include <Performer/pr/pfHighlight.h>

#include <stdlib.h>

class myGtkViewer : public pfGTKViewer {
public:
  myGtkViewer(const char *title,GtkWidget *mainWindow) : pfGTKViewer(mainWindow) {
    _tree = 0;

    _hlight = new (pfGetSharedArena()) pfHighlight();
    _hlight->setMode(PFHL_LINES);
    _hlight->setColor(PFHL_FGCOLOR, 1.0f, 0.0f, 1.0f);

    setupGtk(title,mainWindow); 

    // in selection callbacks we will query gtk for toplevel
    // widget and from that retreive the user data.
    gtk_object_set_user_data(GTK_OBJECT(mainWindow),this);
  } 

  pfHighlight *getHighlight() { return _hlight; }

  void setupTreeWidget();

private:
  void setupGtk(const char *title,GtkWidget *mainWindow);
  void addNode(GtkWidget *subtree,pfNode *node);
  void setCallbacks(GtkWidget *item,pfObject *object);
  int  isLeafNode(pfNode *node);
  void clearTree(GtkTree *tree);

  // static methods
  static void deselectChildCB(GtkWidget *rootTree,GtkWidget *child,GtkWidget *subtree);
  static void selectChildCB(GtkWidget *rootTree,GtkWidget *child,GtkWidget *subtree);
  static int  nodeHlightPreDrawFunc(pfTraverser *,void *userData);
  static int  nodeHlightPostDrawFunc(pfTraverser *,void *userData); 
  static void openCB(GtkMenuItem *,gpointer );
  static void fileDialogOKCB(GtkButton *,gpointer );
  static void fileDialogCancelCB(GtkButton *,gpointer );
  static void quitCB(GtkMenuItem *,gpointer );

private:
  GtkWidget *_tree;
  pfHighlight *_hlight;
};

void myGtkViewer::quitCB(GtkMenuItem *,gpointer ) 
{ 
  pfViewerManager::setExitFlag(); 
}

void myGtkViewer::fileDialogCancelCB(GtkButton *,gpointer data)
{ 
  gtk_widget_destroy(GTK_WIDGET(data)); 
}

void myGtkViewer::fileDialogOKCB(GtkButton *,gpointer data)
{
  GtkWidget *widget = GTK_WIDGET(data);
  myGtkViewer *v = (myGtkViewer *)gtk_object_get_user_data(GTK_OBJECT(widget));
  
  v->loadModel(gtk_file_selection_get_filename(GTK_FILE_SELECTION(data)));
  v->setupTreeWidget();

  gtk_widget_destroy(widget);
}

void myGtkViewer::openCB(GtkMenuItem *,gpointer data)
{
  GtkWidget *dialog = gtk_file_selection_new( "Select model to open" );
   
  gtk_signal_connect(GTK_OBJECT(GTK_FILE_SELECTION(dialog)->ok_button),
                     "clicked", GTK_SIGNAL_FUNC(fileDialogOKCB), dialog);
  gtk_signal_connect(GTK_OBJECT(GTK_FILE_SELECTION(dialog)->cancel_button ),
                     "clicked", GTK_SIGNAL_FUNC(fileDialogCancelCB), dialog);

  gtk_object_set_user_data(GTK_OBJECT(dialog),data); // data pts to viewer ptr
			
  gtk_file_selection_complete(GTK_FILE_SELECTION(dialog), "*.pfb" );
  gtk_file_selection_hide_fileop_buttons(GTK_FILE_SELECTION(dialog));
  gtk_window_set_modal(GTK_WINDOW(dialog), TRUE );
  gtk_widget_show( dialog );
}

int myGtkViewer::nodeHlightPreDrawFunc(pfTraverser *,void *userData)
{
  pfEnable(PFEN_HIGHLIGHTING); 
  ((myGtkViewer *)userData)->getHighlight()->apply();

  return PFTRAV_CONT;
}

int myGtkViewer::nodeHlightPostDrawFunc(pfTraverser *,void *)
{
  pfDisable(PFEN_HIGHLIGHTING);

  return PFTRAV_CONT;
}

void myGtkViewer::selectChildCB(GtkWidget *rootTree,GtkWidget *child,GtkWidget *)
{
  if(!child) {
    return;
  }

  pfObject *obj = (pfObject *)gtk_object_get_user_data(GTK_OBJECT(child));

  // not the fastest way to get this ptr but ...
  myGtkViewer *v = 
    (myGtkViewer *)gtk_object_get_user_data(GTK_OBJECT(gtk_widget_get_toplevel(rootTree)));

  if(obj->getType()->isDerivedFrom(pfNode::getClassType())) {
    ((pfNode *)obj)->setTravFuncs(PFTRAV_DRAW, nodeHlightPreDrawFunc, nodeHlightPostDrawFunc);
    ((pfNode *)obj)->setTravData(PFTRAV_DRAW, v);
  } else if(obj->getType()->isDerivedFrom(pfGeoSet::getClassType())) 
    ((pfGeoSet *)obj)->setHlight(v->getHighlight());
}

void myGtkViewer::deselectChildCB(GtkWidget *,GtkWidget *child,GtkWidget *)
{
  if(!child) {
    return;
  }

  pfObject *obj = (pfObject *)gtk_object_get_user_data(GTK_OBJECT(child));

  if(obj->getType()->isDerivedFrom(pfNode::getClassType()))
    ((pfNode *)obj)->setTravFuncs(PFTRAV_DRAW, NULL, NULL);
  else if(obj->getType()->isDerivedFrom(pfGeoSet::getClassType()))
    ((pfGeoSet *)obj)->setHlight(NULL);
}

void myGtkViewer::setupGtk(const char *title,GtkWidget *mainWindow)
{
  GtkWidget *menuBar, *fileMenuItem, *fileMenu, *item;

  gtk_window_set_title( GTK_WINDOW( mainWindow ), title);

  GtkWidget *table = gtk_table_new(2,2,FALSE); 

  menuBar = gtk_menu_bar_new();

  // file menu item
  fileMenuItem = gtk_menu_item_new_with_label( "File" );
  gtk_menu_bar_append( GTK_MENU_BAR( menuBar ), fileMenuItem );
  fileMenu = gtk_menu_new();

  // option option 
  item = gtk_menu_item_new_with_label( "Open" );
  gtk_menu_append( GTK_MENU( fileMenu ), item );
  gtk_signal_connect( GTK_OBJECT( item ), "activate",
                      GTK_SIGNAL_FUNC( openCB ), this );

  // quit option
  item = gtk_menu_item_new_with_label( "Quit" );
  gtk_menu_append( GTK_MENU( fileMenu ), item );
  gtk_signal_connect( GTK_OBJECT( item ), "activate",
                      GTK_SIGNAL_FUNC( quitCB ), NULL );

  gtk_menu_item_set_submenu( GTK_MENU_ITEM( fileMenuItem ), fileMenu );

  gtk_table_attach(GTK_TABLE(table),
		   menuBar,
                   0, 2, 0, 1,
                   GtkAttachOptions(GTK_FILL | GTK_EXPAND | GTK_SHRINK),
                   GtkAttachOptions(GTK_FILL),
                   0, 0);

  _tree = gtk_tree_new();

  gtk_object_set_user_data(GTK_OBJECT(item), this);

  GtkWidget *scrolledWindow = gtk_scrolled_window_new(NULL,NULL);

  gtk_widget_set_usize(scrolledWindow,getWidth()/4,getHeight());

  gtk_scrolled_window_add_with_viewport (
                             GTK_SCROLLED_WINDOW (scrolledWindow), _tree); 

  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolledWindow),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_ALWAYS);

  gtk_signal_connect (GTK_OBJECT(_tree), "select_child",
                      GTK_SIGNAL_FUNC(selectChildCB), _tree);

  gtk_table_attach(GTK_TABLE(table),
                   GTK_WIDGET((GtkWidget *)getWidget()),
                   0, 1, 1, 2,
                   GtkAttachOptions(GTK_FILL),
                   GtkAttachOptions(GTK_FILL | GTK_EXPAND | GTK_SHRINK),
                   0, 0);
  gtk_table_attach(GTK_TABLE(table), 
		   scrolledWindow,
		   1, 2, 1, 2,
                   GtkAttachOptions(GTK_FILL),
                   GtkAttachOptions(GTK_FILL  | GTK_EXPAND | GTK_SHRINK),
		   0, 0);

  gtk_container_add(GTK_CONTAINER(mainWindow),table);
}

int myGtkViewer::isLeafNode(pfNode *node)
{
  return !(node->getType()->isDerivedFrom(pfGroup::getClassType()) ||
           node->getType()->isDerivedFrom(pfGeode::getClassType()));
}

void myGtkViewer::setCallbacks(GtkWidget *item,pfObject *object)
{
  gtk_object_set_user_data(GTK_OBJECT(item),object);
  gtk_signal_connect(GTK_OBJECT(item), "select",
		     GTK_SIGNAL_FUNC(selectChildCB), item);
  gtk_signal_connect(GTK_OBJECT(item), "deselect",
		     GTK_SIGNAL_FUNC(deselectChildCB), item);
}

void myGtkViewer::addNode(GtkWidget *subtree,pfNode *node)
{
  int isLeaf = isLeafNode(node);

  char name[100];

  sprintf(name,"%s: %s",node->getType()->getName(),
	  node->getName()?node->getName():"unnamed");
  
  GtkWidget *item;

  if(isLeaf) {
    item = gtk_tree_item_new_with_label(name);
    gtk_tree_append(GTK_TREE(subtree),item); 
    gtk_widget_show(item);
    setCallbacks(item,node);
  } else {
    int i, n;
    if(node->getType()->isDerivedFrom(pfGroup::getClassType())) {
      for(i=0, n=((pfGroup *)node)->getNumChildren(); i<n; i++) {
        pfNode *child = ((pfGroup *)node)->getChild(i);
        isLeaf = isLeafNode(child);

        sprintf(name,"%s: %s",child->getType()->getName(),
		child->getName()?child->getName():"unnamed");

	item = gtk_tree_item_new_with_label(name);
        setCallbacks(item,child);

        if(!isLeaf) {
          GtkWidget *subtree2 = gtk_tree_new();

	  gtk_tree_append(GTK_TREE(subtree),item);
	  gtk_tree_item_set_subtree(GTK_TREE_ITEM(item), subtree2);
	  gtk_widget_show(item);
          addNode(subtree2,child); // recursion
        } else
	  gtk_tree_append(GTK_TREE(subtree),item);
      } 
    } else { // it's a geode
      for(i=0, n=((pfGeode *)node)->getNumGSets(); i<n; i++) {
        pfGeoSet *geoset = ((pfGeode *)node)->getGSet(i);

	int numPrims = geoset->getNumPrims();

        switch(geoset->getPrimType()) {
	case PFGS_POINTS: 
	  sprintf(name,"%s: %d prims","PFGS_POINTS",numPrims); break;
        case PFGS_LINES:
	  sprintf(name,"%s: %d prims","PFGS_LINES",numPrims); break;
	case PFGS_LINESTRIPS:
	  sprintf(name,"%s: %d prims","PFGS_LINESTRIPS",numPrims); break;
	case PFGS_FLAT_LINESTRIPS:
	  sprintf(name,"%s: %d prims","PFGS_FLAT_LINESTRIPS",numPrims); break;
	case PFGS_TRIS:
	  sprintf(name,"%s: %d prims","PFGS_TRIS",numPrims); break;
	case PFGS_QUADS:
	  sprintf(name,"%s: %d prims","PFGS_QUADS",numPrims); break;
	case PFGS_TRISTRIPS:
	  sprintf(name,"%s: %d prims","PFGS_TRISTRIPS",numPrims); break;
	case PFGS_FLAT_TRISTRIPS:
	  sprintf(name,"%s: %d prims","PFGS_FLAT_TRISTRIPS",numPrims); break;
	case PFGS_TRIFANS:
	  sprintf(name,"%s: %d prims","PFGS_TRIFANS",numPrims); break;
	case PFGS_FLAT_TRIFANS:
	  sprintf(name,"%s: %d prims","PFGS_FLAT_TRIFANS",numPrims); break;
	case PFGS_POLYS:
	  sprintf(name,"%s: %d prims","PFGS_POLYS",numPrims); break;
	default:
	  sprintf(name,"unknown primitive type: %d prims",numPrims);
	  break;
        }

        item = gtk_tree_item_new_with_label(name);

        setCallbacks(item,geoset);
        gtk_tree_append(GTK_TREE(subtree), item);
        gtk_widget_show(item);
      } 
    }
  }
}

void myGtkViewer::clearTree(GtkTree *tree)
{
  // first thing to do: clear existing tree widget
  GList *children = GTK_TREE(tree)->children;
  int length = g_list_length(children);

#if 0
  for(int i=0; i<length; i++) {
    GtkTreeItem *item = GTK_TREE_ITEM(g_list_nth(children,i));
    if(item->subtree) 
      clearTree(GTK_TREE(item->subtree));
  }
#endif

  gtk_tree_clear_items(tree, 0, length);
}

void myGtkViewer::setupTreeWidget()
{
  // first thing to do: clear existing tree widget
  clearTree(GTK_TREE(_tree));

  addNode(_tree,getSceneGraph());
}

int main(int argc,char **argv) 
{
  pfViewerManager::init(argc,argv); 
  pfViewerManager::config(PFVMAN_FORK_GUI, getenv("FORKGUI")?1:0, NULL);

  gtk_init(&argc,&argv);

  myGtkViewer *viewer = new 
    myGtkViewer("GTK Tree View example",gtk_window_new(GTK_WINDOW_TOPLEVEL));

  if(argv[1]) {
    viewer->loadModel(argv[1]);
    viewer->setupTreeWidget();
  }

  pfViewerManager::mainLoop();
}
