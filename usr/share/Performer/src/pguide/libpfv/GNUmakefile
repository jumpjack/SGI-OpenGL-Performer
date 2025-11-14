#!smake 
#
# samples/pguide/libpfpicker Makefile
#
# $Revision: 1.5 $
# $Date: 2002/12/05 22:52:29 $
#

PFDEPTH = ../..

default target: descend

SUBDIRS = \
	picker \
	viewer

HEADERS_SUBDIRS = 

SUBDIRS_MAKERULE = \
	@for d in $(SUBDIRS); do \
		(echo "cd $$d; $(MAKE) "); \
		(cd $$d && $(MAKE) ) || exit 1; \
	done;

SUBDIRS_CLEANRULE = \
	@for d in $(SUBDIRS); do \
		(echo "cd $$d; $(MAKE) clean"); \
		(cd $$d && $(MAKE) clean) || exit 1; \
	done;

descend:
	$(SUBDIRS_MAKERULE)

static debug:

clean:
	$(SUBDIRS_CLEANRULE)

$(PFBASICTARGS) $(COMMONTARGS): 
	cd $@; $(MAKE) 

# no dependency on .MAKE, since non-make commands are executed...
install doinst dosrcinst dso ddso opt dbg ogldso oglddso oglopt ogldbg clean clobber:
	@for d in $(SUBDIRS); do \
		(echo "make $$d;"); \
		(cd $$d; $(MAKE) $(MAKEARGS) $@) || exit 1; \
 	done
