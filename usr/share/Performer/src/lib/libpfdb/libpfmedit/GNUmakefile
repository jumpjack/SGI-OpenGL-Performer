#!smake
#-------------------------------------------------------------------------#
#-- Makefile for libpfmedit -- the Medit file loader			--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.2 $							--#
#--   $Date: 2001/10/10 00:47:57 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfmedit

CFILES = \
	meditfile.c \
	pfSaveMedit.c \
	pfmedit.c 


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
