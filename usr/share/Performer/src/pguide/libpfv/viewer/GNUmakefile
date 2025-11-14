#!smake -J 1
#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpfv/viewer directory       --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.4 $                                            --#
#--   $Date: 2004/11/02 02:03:17 $                                --#
#-------------------------------------------------------------------#

#-------------------------------------------------------------------#
#-- This makefile builds the programs in OpenGL Performer's sample--#
#-- directories. The default make target makes "opt" versions of  --#
#-- each program and library. Other (actions) targets are:        --#
#--    build debugging versions: dbg (or debug)                   --#
#--    build optimized versions: opt (or optimize)                --#
#--    build dynamic shared object versions: dso                  --#
#--    remove all unneeded files after a build: clean             --#
#--    remove all machine generated files: clobber                --#
#-------------------------------------------------------------------#

#--
#--	definitions
#--

#-- directories that need building
DIRS	= \
	modules \
	sample01 \
	sample02 \
	sample03 \
	sample04 \
	sample05 \
	sample06 \
	sample07 \
	sample08 \
	sample09 \
	sample10 \
	sample11 \
	sample12 \
	sample13 \
	sample14



#--
#--	generic targets
#--

#-- default action is to make optimized dso versions
default: ogldso

#-- make designated target in subdirectories
all debug dso ddso opt dbg oglopt ogldbg ogldso oglddso clean clobber: 
	@for i in $(DIRS); \
	do \
		echo "\nmaking $$i ($@)"; \
		(cd $$i && ${MAKE} -f GNUmakefile $@) || exit 1; \
	done
