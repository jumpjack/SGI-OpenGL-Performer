#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpfutil directory         --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.3 $                                           --#
#--   $Date: 2005/01/14 21:15:22 $                                --#
#-------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- targets are the executables
TARGETS	= \
	texman\
	texmem\
	movie\
	selectconfig

OBJECTS = $(TARGETS:=.o)


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
