#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpr/C++ directory         --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.3 $                                           --#
#--   $Date: 2003/11/28 22:10:01 $                                --#
#-------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

# C++ programs must use CC as linker
LINKERF=$(CXXF)

#-- targets are the executables
TARGETS	= \
	fillstats \
	geoArray \
	geomath \
	gset \
	hlcube \
	linmath \
	winfbconfig \
	iostream \
	zrgb

OBJECTS = $(TARGETS:=.o)
CXXFILES = $(TARGETS:=.C)


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
