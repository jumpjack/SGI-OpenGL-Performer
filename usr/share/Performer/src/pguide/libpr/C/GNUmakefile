#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpr/C directory           --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.2 $                                           --#
#--   $Date: 2001/10/10 00:48:06 $                                --#
#-------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

# Need /usr/include/vl* and /usr/lib/libvl.so for video programs.
# LIBVL = -lvl
# VIDEOCMDS = siriusvidtex 


#-- targets are the executables
TARGETS	= \
	benchgs \
	cliptex \
	cliptex_mwin \
	fillstats \
	geomath \
	gset \
	hlcube \
	icache \
	icache_mwin \
	linmath \
	mipmap \
	texlist \
	texlod \
	zrgb \
	packedattrs \
	pipestats \
	queryftr \
	querysys \
	queryperf \
	vchan \
	winfbconfig

OBJECTS = $(TARGETS:=.o)


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
