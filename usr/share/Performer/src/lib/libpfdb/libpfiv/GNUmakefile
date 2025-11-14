#-------------------------------------------------------------------------#
#-- Makefile for libpfiv -- the OpenInventor file loader		--#
#-------------------------------------------------------------------------#
#-- RCS version information						--#
#--   $Revision: 1.2 $							--#
#--   $Date: 2001/10/10 00:47:56 $					--#
#-------------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk


#-- base name of library
LIBRARY	= libpfiv

LCXXDEFS = -D_GCC_ -D__STDC_LIMIT_MACROS

CXXFILES = \
        pfiv.C \
	Rotor.C \
	Shuttle.C \
	Pendulum.C

LDOPTS += -lInventor -lInventorXt -lc

include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
