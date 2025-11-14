#-------------------------------------------------------------------------#
#-- Makefile for libpfrot -- pseudo-loader that rotates a scene		--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2005/03/22 02:10:57 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfgpu

CXXFILES = \
        pfgpu.C


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

LIBS += -lpfv 
