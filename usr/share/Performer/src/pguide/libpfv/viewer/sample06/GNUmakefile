#-------------------------------------------------------------------------#
#-- Makefile for "sample06"                           		        --#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.3 $							--#
#--   $Date: 2002/09/21 03:17:03 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

#-- base name of program
TARGET	= sample06

#-- files from which the target is built {some are in the common directory}
CXXFILES = \
	myRotProjector.C \
	myTransProjector.C \
	myDragger.C \
	UndoManager.C \
	myNavigator.C \
	mySelector.C \
	myPickerModule.C \
	main.C

PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

