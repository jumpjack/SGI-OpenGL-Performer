#-------------------------------------------------------------------------#
#-- Makefile for libpfvmWorldSwitcher
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2002/11/12 02:00:08 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfvmWorldSwitcher

CXXFILES = \
        pfvmWorldSwitcher.C


PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
