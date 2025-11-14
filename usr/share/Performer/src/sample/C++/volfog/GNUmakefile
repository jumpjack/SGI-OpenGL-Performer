#-------------------------------------------------------------------------#
#-- Makefile for "volfog" the demonstration program			--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.2 $							--#
#--   $Date: 2001/10/10 00:48:03 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

#-- provide a list of alternate locations for file searches
UNIQUE	= ..

ifndef PFROOT
PFROOT = $(ROOT)
endif


#-- alternate locatins for included files
LCINCS += \
	-I${UNIQUE}


#-- base name of program
TARGET	= volfog

#-- files from which the target is built {some are in the common directory}
CXXFILES = \
	draw.C \
	smoke.C \
	fog.C


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

#-- objects are built from either unique or common files
VPATH=${UNIQUE}
