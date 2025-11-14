#-------------------------------------------------------------------------#
#-- Makefile for Performer/src/lib/libpfui				--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.3 $							--#
#--   $Date: 2001/10/10 00:48:02 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfuiD

CXXFILES = \
 	pfiCollideD.C \
 	cCollideD.C \
 	pfiInitD.C \
 	pfiInputXformD.C \
 	cInputXformD.C \
 	pfiPickD.C \
 	cPickD.C \
 	pfiXformerD.C \
 	pfiDriveD.C \
 	pfiFlyD.C \
	pfiSphericD.C \
 	pfiTrackballD.C \
 	cXformerD.C

HFILES = \
 	pfiCollide.h \
 	pfiInputXform.h \
 	pfiPick.h \
	pfiSpheric.h \
	pfiXformer.h 


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
