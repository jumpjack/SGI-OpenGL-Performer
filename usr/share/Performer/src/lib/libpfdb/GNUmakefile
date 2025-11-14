#-------------------------------------------------------------------#
#-- Makefile for Performer/src/lib/libpfdb directory              --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.20 $                                            --#
#--   $Date: 2005/03/28 20:01:21 $                                --#
#-------------------------------------------------------------------#

#-------------------------------------------------------------------#
#-- This makefile builds the programs in IRIS Performer's source  --#
#-- directories. The default make target makes "opt" versions of  --#
#-- each program and library. Other (actions) targets are:        --#
#--    build debugging versions: dbg (or debug)                   --#
#--    build optimized versions: opt (or optimize)                --#
#--    build dynamic shared object versions: dso                  --#
#--    remove all unneeded files after a build: clean             --#
#--    remove all machine generated files: clobber                --#
#-------------------------------------------------------------------#

include $(PFROOT)/usr/share/Performer/src/pfmakedefs.gmk

default: dso

DIRS = \
	libpfarcinfo \
	libpfbw \
	libpfbreakup \
	libpfbyu \
	libpfclosest \
	libpfct \
	libpfctol \
	libpfdem \
	libpfdoublerot \
	libpfdoublescale \
	libpfdoubletrans \
	libpfdted \
	libpfdwb \
	libpfdxf \
	libpfgeoa \
	libpfgds \
	libpfgfo \
	libpfgopt \
	libpfgpu \
	libpfim \
	libpfirtp \
	libpflodfix \
	libpflsa \
	libpfm \
	libpfnff \
	libpfobj \
	libpfpfb \
	libpfphd \
	libpfpoly \
	libpfproc \
	libpfprojtex \
	libpfpts \
	libpfrot \
	libpfscale \
	libpfsgf \
	libpfspf \
	libpfsphere \
	libpfspherepatch \
	libpfsponge \
	libpfstar \
	libpfstla \
	libpfsubstclip \
	libpfsv \
	libpfttol \
	libpftrans \
	libpfsubdiv \
	libpftri \
	libpfunc \
	libpfbin \
	libpfcsb \
	libpfbpoly \
	libpfevt \
	libpfpegg \
	libpfpost \
	libpfsgo \
	libpfso \
	libpfstlb \
	libpfmedit \
	libpflsb \
	libpfvct

ifneq ("$(HOST_CPU)", "ia64")
	DIRS += \
	libpf3ds \
	libpfspherepatch3
endif

#	libpfiv

all debug dbg opt dso ddso oglopt ogldbg ogldso oglddso clean clobber: 
	@for i in $(DIRS); \
	do \
		echo "\nmaking $$i ($@)"; \
		(cd $$i && ${MAKE} -k -f GNUmakefile $@) || exit 1; \
	done
