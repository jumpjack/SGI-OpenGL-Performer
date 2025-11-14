#-------------------------------------------------------------------------#
#-- Makefile for "sample10"                           		        --#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.2 $							--#
#--   $Date: 2002/09/20 08:42:30 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

#-- base name of program
TARGET	= sample10

#-- files from which the target is built {some are in the common directory}
CXXFILES = \
	main.C \
	myNavigator.C

PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

