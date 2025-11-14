#-------------------------------------------------------------------------#
#-- Makefile for libpfvmSceneTree
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2005/09/29 23:50:57 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfvmSceneTree

CXXFILES = \
        pfvmSceneTree.C


PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
