#-------------------------------------------------------------------------#
#-- Makefile for "sample13"                           		        --#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.4 $							--#
#--   $Date: 2002/11/22 06:20:36 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

LCXXINCS += -I.. -I../../common

#-- base name of program
TARGET	= sample13

#-- files from which the target is built {some are in the common directory}
CXXFILES = \
	main.C mySelector.C tvset.C myNavigator.C

PFLIB+=-lpfv -lexpat

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

VPATH=..:../../common
