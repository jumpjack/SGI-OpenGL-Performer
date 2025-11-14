#-------------------------------------------------------------------------#
#-- Makefile for Performer/src/lib/libpfx				--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.4 $							--#
#--   $Date: 2001/11/16 02:35:36 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs

CXXFLAGS += -I/usr/X11R6/include

#-- base name of library
LIBRARY	= libpfx

CXXFILES = \
        pfDrawAction.C \
        pfGUIViewer.C \
        pfMotifViewer.C \
        pfSimpleDrawAction.C \
        pfSimpleViewer.C \
        pfViewer.C \
        pfViewerManager.C \
        pfxInit.C \
	$(NULL)

#
# Viewkit for linux is available from ICS at
# http://www.viewkit.com
#
# If you enable this be sure to recompile pfxInit.C
#

PFDOVIEWKIT ?= 0

ifeq ($(PFDOVIEWKIT),1)
  CXXFILES += pfViewkitViewer.C
  CXXFLAGS += -DPFVIEWER_USING_VIEWKIT
endif

#
# Set environment variable PFDOGTK to 1 in order to
# build GTK support into the libpfx library
# Also make sure to recompile pfxInit.C if you change
# this environment variable.
#
# See the man page for pfGTKViewer for more information
# about gtk bindings.
#

PFDOGTK ?= 0

ifeq ($(PFDOGTK),1)
  CXXFILES += pfGTKViewer.C
  CXXFLAGS += `gtk-config --cflags` -DPFVIEWER_USING_GTK
  GTKGL_LIB_LOCATION=/usr/local/lib
  LDOPTS += -L$(GTKGL_LIB_LOCATION) -rpath $(GTKGL_LIB_LOCATION) -lgtkgl
endif


HFILES = \
        pfDrawAction.h \
        pfGTKViewer.h \
        pfGUIViewer.h \
        pfMotifViewer.h \
        pfSimpleDrawAction.h \
        pfSimpleViewer.h \
        pfViewer.h \
        pfViewerManager.h \
        pfViewkitViewer.h \
	pfxinit.h \
	$(NULL)

include $(PFROOT)/usr/share/Performer/src/pfmakerules
