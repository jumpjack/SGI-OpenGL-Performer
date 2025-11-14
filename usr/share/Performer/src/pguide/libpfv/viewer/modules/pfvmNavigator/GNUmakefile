#-------------------------------------------------------------------------#
#-- Makefile for libpfvmNavigator
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2002/11/12 00:47:29 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfvmNavigator

CXXFILES = \
        pfvmNavigator.C


PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
