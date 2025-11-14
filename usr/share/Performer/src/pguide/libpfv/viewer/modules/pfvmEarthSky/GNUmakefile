#-------------------------------------------------------------------------#
#-- Makefile for libpfvmEarthSky
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2002/11/11 23:51:44 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfvmEarthSky

CXXFILES = \
        pfvmEarthSky.C


PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
