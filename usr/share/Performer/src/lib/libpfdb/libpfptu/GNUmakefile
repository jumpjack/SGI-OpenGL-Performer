#!smake
#-------------------------------------------------------------------------#
#-- Makefile for libpfptu -- the PTU file loader			--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.2 $							--#
#--   $Date: 2001/10/10 00:47:59 $					--#
#-------------------------------------------------------------------------#

PFROOT ?= $(ROOT)
include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

#if $(PFSTYLE) != "64"
LLDLIBS += -lil
#endif


#-- base name of library
LIBRARY	= libpfptu

CFILES = \
        pfptu.c

CXXFILES = \
	ilgettile.C


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
