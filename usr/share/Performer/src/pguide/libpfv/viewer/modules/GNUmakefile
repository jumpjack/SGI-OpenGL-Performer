#!smake -J 1
#-------------------------------------------------------------------#
#-- Makefile for Performer/src/pguide/libpfv/viewer/modules directory       --#
#-------------------------------------------------------------------#
#-- RCS version information                                       --#
#--   $Revision: 1.33 $                                            --#
#--   $Date: 2005/11/20 13:20:49 $                                --#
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
DIRS = \
	myModule \
	pfvmNavigator \
	pfvmTrackball \
	pfvmLoader \
	pfvmDrawStyle \
	pfvmPicker \
	pfvmEarthSky \
	pfvmLogo \
	pfvmWorldSwitcher \
	pfvmStats \
	pfvmSnapshot \
	pfvmSceneTree

#--
#--	generic targets
#--

#-- default action is to make optimized dso versions
default: ogldso

#-- make designated target in subdirectories
all debug dso ddso opt dbg oglopt ogldbg ogldso oglddso clean clobber: 
	@for i in $(DIRS); \
	do \
		echo "-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-"; \
		if test ! -d $$i; then \
			echo "SKIPPING $$i: No such directory."; \
		else \
			echo ""; \
			echo "making $$i ($@)"; \
			(cd $$i && ${MAKE} -f GNUmakefile $@) || exit 1; \
			echo ""; \
			if test -d $$i/DBG.I386; then \
				if test ! -f $$i/DBG.I386/lib$$i.so; then \
					echo "creating symbolic link $$i/DBG.I386/lib$$i.so"; \
					(cd $$i/DBG.I386 && ln -s -f lib$$i.so.5 lib$$i.so) \
				fi ; \
			fi ; \
			if test -d $$i/OPT.I386; then \
				if test ! -f $$i/OPT.I386/lib$$i.so; then \
					echo "creating symbolic link $$i/OPT.I386/lib$$i.so"; \
					(cd $$i/OPT.I386 && ln -s -f lib$$i.so.5 lib$$i.so) \
				fi ; \
			fi ; \
			if test -d $$i/DBG.IA64; then \
				if test ! -f $$i/DBG.IA64/lib$$i.so; then \
					echo "creating symbolic link $$i/DBG.IA64/lib$$i.so"; \
					(cd $$i/DBG.IA64 && ln -s -f lib$$i.so.5 lib$$i.so) \
				fi ; \
			fi ; \
			if test -d $$i/OPT.IA64; then \
				if test ! -f $$i/OPT.IA64/lib$$i.so; then \
					echo "creating symbolic link $$i/OPT.IA64/lib$$i.so"; \
					(cd $$i/OPT.IA64 && ln -s -f lib$$i.so.5 lib$$i.so) \
				fi ; \
			fi ; \
		fi ; \
		echo "" ; \
	done

