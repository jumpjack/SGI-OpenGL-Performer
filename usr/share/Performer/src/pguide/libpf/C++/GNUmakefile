#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpf/C++ directory         --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.29 $                                           --#
#--   $Date: 2005/11/09 14:54:24 $                                --#
#-------------------------------------------------------------------#

ifndef PFROOT
PFROOT = $(ROOT)
endif


# needed for motif.c
PFDOMOTIF ?= 1
#if $(PFDOMOTIF)
NEED_MOTIF_LIBS = 1
#endif

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

# C++ programs must use CC as linker
LINKERF=$(CXXF)

.BEGIN:
	@if [ $(PFDOMOTIF) = "1" ]; then \
	echo "Linking with motif libraries. setenv PFDOMOTIF 0 to turn off."; \
	else \
	echo "Not linking with motif libraries can't build motif.c. setenv PFDOMOTIF 1 to enable."; \
	fi

LCXXDEFS = -fwritable-strings -fno-for-scope

#-- targets are the executables
TARGETS	= \
	anisotropic \
        bench \
        bump \
	blend_engine \
	complex \
	cubeMap \
	cullPgmSimple \
	cullPgmMultipass \
	detail \
	earthsky \
	fcs_animate \
	fcs_engine \
	floatTexture \
	flux_bbox \
	flux_color \
	flux_switch \
	flux_sync_complete \
	fluxed_gset \
	fog \
	gsetCB \
	gprogram \
	hello \
	inherit \
	intersect \
	iostream \
	layer \
	makeSequence \
	morph_engine \
	morph_LOD \
	multichan \
	multipipe \
	multiwin \
	multiTexShader \
	occlusionCull \
	occlusionCullConcave \
	optimizeGraph \
	pfi_movie \
	pickdemo \
        projective \
	regCmbTexBlend \
	shaderSample \
	shadowsNew \
	simple \
	simpleSystemTopology \
	simpleASD \
	stats \
	stringBin \
	strobe_engine \
	subdivSurface \
	subdivSurfaceDynamic \
	sum_engine \
	text \
	text3D \
	texture \
	topoTest \
	torusLOD \
	user_engine \
	volume \
	writeascii \
	IBRnode \
	repTest

OBJECTS = $(TARGETS:=.o) \
	culldl.o


include $(PFROOT)/usr/share/Performer/src/pfmakerules.gmk
