#-------------------------------------------------------------------------#
#-- Makefile for "pfview" the basic demonstration program		--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2002/10/21 22:55:12 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

#-- provide a list of alternate locations for file searches
UNIQUE	= ..
COMMON	= ../../common

#-- alternate locatins for included files
LCXXINCS = -I.. -I$(PFROOT)/usr/include/CC -I$(PFROOT)/usr/include

#-- this is a C++ program, so use CC as the linker
LINKERF = $(CXXF)

#-- base name of program
TARGET	= pfview

CXXFILES = pfview.C


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

VPATH=..
