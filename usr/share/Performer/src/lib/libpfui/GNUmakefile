#-------------------------------------------------------------------------#
#-- Makefile for Performer/src/lib/libpfui				--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.2 $							--#
#--   $Date: 2001/10/10 00:48:02 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfui

CXXFILES = \
 	pfiCollide.C \
 	cCollide.C \
 	pfiInit.C \
 	pfiInputXform.C \
 	cInputXform.C \
 	pfiPick.C \
 	cPick.C \
 	pfiXformer.C \
 	pfiDrive.C \
 	pfiFly.C \
	pfiSpheric.C \
 	pfiTrackball.C \
 	cXformer.C

HFILES = \
 	pfiCollide.h \
 	pfiInputXform.h \
 	pfiPick.h \
	pfiSpheric.h \
	pfiXformer.h 


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
