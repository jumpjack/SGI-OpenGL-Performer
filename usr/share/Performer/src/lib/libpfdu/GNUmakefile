#-------------------------------------------------------------------------#
#-- Makefile for Performer/src/lib/libpfdu				--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.8 $							--#
#--   $Date: 2005/06/22 15:13:58 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfdu

CFILES = \
	objfnt.c \
	pfdASDGen.c \
	pfdBillboard.c \
	pfdBreakup.c \
	pfdBuildASD.c \
	pfdBuilder.c \
	pfdCallbacks.c \
	pfdCleanTree.c \
	pfdGSet.c \
	pfdGeoBuilder.c \
	pfdImage.c \
	pfdLayer.c \
	pfdLoadFile.c \
	pfdLoadFont.c \
	pfdLoadImage.c \
	pfdOpenFile.c \
	pfdShare.c \
	pfdSpatial.c \
	pfdTMesher.c \
	type1rd.c \
	pfdTessellate.c \
	pfdAssemble.c

CXXFILES = 	\
	pfdAddNodeToMesh.C   \
	pfdConvertToGeoArrays.C   \
	pfdOptimizeGraph.C \
	pfdLoadAppearance.C



include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk

GCINCS+=-I.

