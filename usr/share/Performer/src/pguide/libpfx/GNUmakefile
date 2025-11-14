#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpfx directory            --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.9 $                                            --#
#--   $Date: 2002/09/22 05:43:12 $                                --#
#-------------------------------------------------------------------#

NEED_MOTIF_LIBS=1

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

PFLIB+=-lpfx -lGLw -lGL -lXm -lXt -lX11
LINKERF=$(CXXF)

CXXFLAGS+=-I/usr/X11R6/include

PFDOGTK ?= 0

ifeq ($(PFDOGTK),1)
  GTKTARGETS = customMainWindow customWindowPlusMenubar gtkExampleWithTree
  LCXXDEFS += `gtk-config --cflags` -DWITHGTK
  GTKGLLIB=/usr/local/lib/libgtkgl.a
  PFLIB += $(GTKGLLIB) `gtk-config --libs`
else
  GTKTARGETS = $(NULL)
endif

#-- targets are the executables
TARGETS	= \
	$(GTKTARGETS) \
	motif \
	simple \
	simplest \
	stereo \
	multichannel \
	gui \
	helloCone \
	$(NULL)

PFDOVIEWKIT ?= 0
ifeq ($(PFDOVIEWKIT),1)
  TARGETS += simpleViewkit simplest2 viewkitSample viewkitSample2
  PFLIB += -lvk
endif

OBJECTS = $(TARGETS:=.o)


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
