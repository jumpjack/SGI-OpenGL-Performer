#-------------------------------------------------------------------------#
#-- Makefile for libpfvmPicker
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.1 $							--#
#--   $Date: 2002/11/12 01:32:35 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfvmPicker

CXXFILES = \
	pfvmDragger.C \
	pfvmPicker.C \
	pfvmRotProjector.C \
	pfvmSelector.C \
	pfvmTransProjector.C \
	pfvmUndoManager.C


PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
