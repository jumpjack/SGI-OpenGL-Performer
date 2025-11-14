#!smake -J 1
#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide directory                   --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.7 $                                            --#
#--   $Date: 2002/12/05 22:52:29 $                                --#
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
	libpf	\
	libpr	\
	libpfui	\
	libpfutil \
	libpfv

#--
#--	generic targets
#--

#-- default action is to make optimized dso versions
default: ogldso

#-- make designated target in subdirectories
all debug dso ddso opt dbg iglopt igldbg igldso iglddso oglopt ogldbg ogldso oglddso clean clobber: 
	@for i in $(DIRS); \
	do \
		echo "\nmaking $$i ($@)"; \
		(cd $$i && ${MAKE} -f GNUmakefile $@) || exit 1; \
	done
