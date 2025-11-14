#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpui directory            --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.3 $                                           --#
#--   $Date: 2002/12/07 22:12:12 $                                --#
#-------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif


# set some flags used by pfcommondefs

# set PFDOMOTIF to build with motif libs
# needed for motifxformer.c

PFDOMOTIF = 1
#if $(PFDOMOTIF) == 1
NEED_MOTIF_LIBS=1
#endif


include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk



#-- targets are the executables
TARGETS	= \
	trackball	\
	drive		\
	fly		\
	pick

OBJECTS = $(TARGETS:=.o)


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
