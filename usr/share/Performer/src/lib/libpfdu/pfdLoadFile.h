/*
 * Copyright 2005, Silicon Graphics, Inc.
 * ALL RIGHTS RESERVED
 *
 * This source code ("Source Code") was originally derived from a
 * code base owned by Silicon Graphics, Inc. ("SGI")
 * 
 * LICENSE: SGI grants the user ("Licensee") permission to reproduce,
 * distribute, and create derivative works from this Source Code,
 * provided that: (1) the user reproduces this entire notice within
 * both source and binary format redistributions and any accompanying
 * materials such as documentation in printed or electronic format;
 * (2) the Source Code is not to be used, or ported or modified for
 * use, except in conjunction with OpenGL Performer; and (3) the
 * names of Silicon Graphics, Inc.  and SGI may not be used in any
 * advertising or publicity relating to the Source Code without the
 * prior written permission of SGI.  No further license or permission
 * may be inferred or deemed or construed to exist with regard to the
 * Source Code or the code base of which it forms a part. All rights
 * not expressly granted are reserved.
 * 
 * This Source Code is provided to Licensee AS IS, without any
 * warranty of any kind, either express, implied, or statutory,
 * including, but not limited to, any warranty that the Source Code
 * will conform to specifications, any implied warranties of
 * merchantability, fitness for a particular purpose, and freedom
 * from infringement, and any warranty that the documentation will
 * conform to the program, or any warranty that the Source Code will
 * be error free.
 * 
 * IN NO EVENT WILL SGI BE LIABLE FOR ANY DAMAGES, INCLUDING, BUT NOT
 * LIMITED TO DIRECT, INDIRECT, SPECIAL OR CONSEQUENTIAL DAMAGES,
 * ARISING OUT OF, RESULTING FROM, OR IN ANY WAY CONNECTED WITH THE
 * SOURCE CODE, WHETHER OR NOT BASED UPON WARRANTY, CONTRACT, TORT OR
 * OTHERWISE, WHETHER OR NOT INJURY WAS SUSTAINED BY PERSONS OR
 * PROPERTY OR OTHERWISE, AND WHETHER OR NOT LOSS WAS SUSTAINED FROM,
 * OR AROSE OUT OF USE OR RESULTS FROM USE OF, OR LACK OF ABILITY TO
 * USE, THE SOURCE CODE.
 * 
 * Contact information:  Silicon Graphics, Inc., 
 * 1600 Amphitheatre Pkwy, Mountain View, CA  94043, 
 * or:  http://www.sgi.com
 */

#ifndef __PFD_LOAD_FILE_H__
#define __PFD_LOAD_FILE_H__

#include <Performer/pfdu.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void		(*initFunc)(void);

typedef pfNode* 	(*loadFunc)(const char *fileName);
typedef int	 	(*storeFunc)(pfNode *, const char *fileName);

typedef void	 	(*loadNeededDSOsFunc)(const char *fileName);

typedef pfNode*	 	(*convertFromFunc)(void*);
typedef void*	 	(*convertToFunc)(pfNode*);

typedef void		(*setConverterModeFunc)(int mode, int val);
typedef int		(*getConverterModeFunc)(int mode);
typedef void		(*setConverterAttrFunc)(int which, void *attr);
typedef void*		(*getConverterAttrFunc)(int which);
typedef void		(*setConverterValFunc)(int which, float val);
typedef float		(*getConverterValFunc)(int which);

typedef struct
{
    void *			dso;
    initFunc			initConverter;
    loadFunc			loadFile;
    storeFunc			storeFile;
    loadNeededDSOsFunc		loadNeededDSOs;
    convertToFunc		convertTo;
    convertFromFunc		convertFrom;
    setConverterModeFunc	setMode;
    getConverterModeFunc	getMode;
    setConverterAttrFunc	setAttr;
    getConverterAttrFunc	getAttr;
    setConverterValFunc		setVal;
    getConverterValFunc		getVal;
    char *			name;
} ConverterDSO;

#if defined(WIN32) && defined(PFSTATICLIB)

#define SUPPORT_PFB 1
#define SUPPORT_PFA 1
#define SUPPORT_CSB 1
#define SUPPORT_OBJ 1
#define SUPPORT_FLT 1
#define SUPPORT_IV 1
#define SUPPORT_ARCINFO 1
#define SUPPORT_BW 1
#define SUPPORT_BREAKUP 1
#define SUPPORT_DWB 1
#define SUPPORT_DXF 1
#define SUPPORT_DOUBLETRANS 1
#define SUPPORT_DOUBLESCALE 1
#define SUPPORT_DOUBLEROT 1
#define SUPPORT_DEM 1
#define SUPPORT_CT 1
#define SUPPORT_CTOL 1
#define SUPPORT_CLOSEST 1
#define SUPPORT_BPOLY 1
#define SUPPORT_BYU 1
#define SUPPORT_GEOA 1
#define SUPPORT_GDS 1
#define SUPPORT_GFO 1
#define SUPPORT_GOPT 1
#define SUPPORT_LODFIX 1
#define SUPPORT_LSA 1
#define SUPPORT_IM 1
#define SUPPORT_IRTP 1 
#define SUPPORT_M 1
#define SUPPORT_NFF 1
#define SUPPORT_PHD 1
#define SUPPORT_POLY 1
#define SUPPORT_PROC 1
#define SUPPORT_PROJTEX 1 
#define SUPPORT_PTS 1
#define SUPPORT_ROT 1
  /* #define SUPPORT_RPC 1 */ /* if support for the RPC loader is included then you'll need the RPC dlls as well */
#define SUPPORT_SCALE 1 
#define SUPPORT_SGF 1
#define SUPPORT_SPHERE 1
#define SUPPORT_SPHEREPATCH 1
#define SUPPORT_SPHEREPATCH3 1
#define SUPPORT_SPF 1
#define SUPPORT_SPONGE 1
#define SUPPORT_POST 1
#define SUPPORT_STAR 1
#define SUPPORT_STLA 1
#define SUPPORT_SUBSTCLIP 1
#define SUPPORT_SV 1
#define SUPPORT_TRI 1
#define SUPPORT_TTOL 1
#define SUPPORT_TRANS 1
#define SUPPORT_SUBDIV 1
#define SUPPORT_UNC 1
#define SUPPORT_SGO 1
#define SUPPORT_STLB 1
#define SUPPORT_LSB 1
#define SUPPORT_EVT 1
#define SUPPORT_BIN 1
#define SUPPORT_H 1
#define SUPPORT_DTED 1
#define SUPPORT_VCT 1
#define SUPPORT_3DS 1
#define SUPPORT_PEGG 1
#define SUPPORT_MEDIT 1

#if defined(SUPPORT_PFB) || defined(SUPPORT_PFA)
#include <Performer/pfdb/pfpfb.h>
#pragma comment(lib,"libpfpfb.lib")
#endif
#ifdef SUPPORT_CSB
#include <Performer/pfdb/pfcsb.h>
#pragma comment(lib,"libpfcsb.lib")
#endif
#ifdef SUPPORT_OBJ
#pragma comment(lib,"libpfobj.lib")
extern pfNode *pfdLoadFile_obj(char *fileName);
#endif
#ifdef SUPPORT_CT
#pragma comment(lib,"libpfct.lib")
extern void pfdInitConverter_ct();
extern pfNode *pfdLoadFile_ct(char *fileName);
extern pfNode *pfdLoadFile_cte(char *fileName);
#endif
#ifdef SUPPORT_ARCINFO
#pragma comment(lib,"libpfarcinfo.lib")
extern pfNode *pfdLoadFile_arcinfo(char *fileName);
#endif
#ifdef SUPPORT_FLT
#include <Performer/pfdb/pfflt.h>
#pragma comment(lib,"libpfflt.lib")
#endif
#ifdef SUPPORT_GEOA
#pragma comment(lib,"libpfgeoa.lib")
extern pfNode *pfdLoadFile_geoa(char *fileName);
#endif
#ifdef SUPPORT_GOPT
#pragma comment(lib,"libpfgopt.lib")
extern pfNode *pfdLoadFile_gopt(char *fileName);
#endif
#ifdef SUPPORT_BW
#pragma comment(lib,"libpfbw.lib")
extern pfNode *pfdLoadFile_bw(char *fileName);
#endif
#ifdef SUPPORT_DXF
#pragma comment(lib,"libpfdxf.lib")
extern pfNode *pfdLoadFile_dxf(char *fileName);
#endif
#ifdef SUPPORT_BREAKUP
#pragma comment(lib,"libpfbreakup.lib")
extern pfNode *pfdLoadFile_breakup(char *fileName);
#endif
#ifdef SUPPORT_GDS
#pragma comment(lib,"libpfgds.lib")
extern pfNode *pfdLoadFile_gds(char *fileName);
#endif
#ifdef SUPPORT_GFO
#pragma comment(lib,"libpfgfo.lib")
extern pfNode *pfdLoadFile_gfo(char *fileName);
#endif
#ifdef SUPPORT_MEDIT
#pragma comment(lib,"libpfmedit.lib")
extern pfNode *pfdLoadFile_medit(char *fileName);
extern void pfdGetConverterMode_medit(int mode,int val);
extern int pfdConverterMode_medit(int mode);
#endif
#ifdef SUPPORT_PEGG
#pragma comment(lib,"libpfpegg.lib")
extern pfNode *pfdLoadFile_pegg(char *fileName);
#endif
#ifdef SUPPORT_3DS
#pragma comment(lib,"libpf3ds.lib")
extern pfNode *pfdLoadFile_3ds(char *fileName);
#endif
#ifdef SUPPORT_VCT
#pragma comment(lib,"libpfvct.lib")
extern pfNode *pfdLoadFile_vct(char *fileName);
#endif
#ifdef SUPPORT_DTED
#pragma comment(lib,"libpfdted.lib")
extern pfNode *pfdLoadFile_dted(char *fileName);
#endif
#ifdef SUPPORT_H
#pragma comment(lib,"libpfh.lib")
extern pfNode *pfdLoadFile_h(char *fileName);
extern int pfdStoreFile_h(pfNode *root,const char *filename);
#endif
#ifdef SUPPORT_BIN
#pragma comment(lib,"libpfbin.lib")
extern pfNode *pfdLoadFile_bin(char *fileName);
#endif
#ifdef SUPPORT_EVT
#pragma comment(lib,"libpfevt.lib")
extern pfNode *pfdLoadFile_evt(char *fileName);
#endif
#ifdef SUPPORT_LSB
#pragma comment(lib,"libpflsb.lib")
extern pfNode *pfdLoadFile_lsb(char *fileName);
#endif
#ifdef SUPPORT_STLB
#pragma comment(lib,"libpfstlb.lib")
extern pfNode *pfdLoadFile_stlb(char *fileName);
#endif
#ifdef SUPPORT_SGO
#pragma comment(lib,"libpfsgo.lib")
extern pfNode *pfdLoadFile_sgo(char *fileName);
#endif
#ifdef SUPPORT_UNC
#pragma comment(lib,"libpfunc.lib")
extern pfNode *pfdLoadFile_unc(char *fileName);
#endif
#ifdef SUPPORT_SUBDIV
#pragma comment(lib,"libpfsubdiv.lib")
extern pfNode *pfdLoadFile_subdiv(char *fileName);
#endif
#ifdef SUPPORT_TRANS
#pragma comment(lib,"libpftrans.lib")
extern pfNode *pfdLoadFile_trans(char *fileName);
#endif
#ifdef SUPPORT_TTOL
#pragma comment(lib,"libpfttol.lib")
extern pfNode *pfdLoadFile_ttol(char *fileName);
#endif
#ifdef SUPPORT_TRI
#pragma comment(lib,"libpftri.lib")
extern pfNode *pfdLoadFile_tri(char *fileName);
#endif
#ifdef SUPPORT_SV
#pragma comment(lib,"libpfsv.lib")
extern pfNode *pfdLoadFile_sv(char *fileName);
#endif
#ifdef SUPPORT_SUBSTCLIP
#pragma comment(lib,"libpfsubstclip.lib")
extern pfNode *pfdLoadFile_substclip(char *fileName);
#endif
#ifdef SUPPORT_STLA
#pragma comment(lib,"libpfstla.lib")
extern pfNode *pfdLoadFile_stla(char *fileName);
#endif
#ifdef SUPPORT_SPONGE
#pragma comment(lib,"libpfsponge.lib")
extern pfNode *pfdLoadFile_sponge(char *fileName);
#endif
#ifdef SUPPORT_SPF
#pragma comment(lib,"libpfspf.lib")
extern pfNode *pfdLoadFile_spf(char *fileName);
#endif
#ifdef SUPPORT_SPHERE
#pragma comment(lib,"libpfsphere.lib")
extern pfNode *pfdLoadFile_sphere(char *fileName);
#endif
#ifdef SUPPORT_SPHEREPATCH
#pragma comment(lib,"libpfspherepatch.lib")
extern pfNode *pfdLoadFile_spherepatch(char *fileName);
#endif
#ifdef SUPPORT_SPHEREPATCH3
#pragma comment(lib,"libpfspherepatch3.lib")
extern void pfdInitConverter_spherepatch3();
extern pfNode *pfdLoadFile_spherepatch3(char *fileName);
#endif
#ifdef SUPPORT_SGF
#pragma comment(lib,"libpfsgf.lib")
extern pfNode *pfdLoadFile_sgf(char *fileName);
#endif
#ifdef SUPPORT_SCALE
#pragma comment(lib,"libpfscale.lib")
extern pfNode *pfdLoadFile_scale(char *fileName);
#endif
#ifdef SUPPORT_ROT
#pragma comment(lib,"libpfrot.lib")
extern pfNode *pfdLoadFile_rot(char *fileName);
#endif
#ifdef SUPPORT_PTS
#pragma comment(lib,"libpfpts.lib")
extern pfNode *pfdLoadFile_pts(char *fileName);
#endif
#ifdef SUPPORT_PROJTEX
#pragma comment(lib,"libpfprojtex.lib")
extern pfNode *pfdLoadFile_projtex(char *fileName);
#endif
#ifdef SUPPORT_PROC
#pragma comment(lib,"libpfproc.lib")
extern pfNode *pfdLoadFile_proc(char *fileName);
#endif
#ifdef SUPPORT_POLY
#pragma comment(lib,"libpfpoly.lib")
extern pfNode *pfdLoadFile_poly(char *fileName);
#endif
#ifdef SUPPORT_PHD
#pragma comment(lib,"libpfphd.lib")
extern pfNode *pfdLoadFile_phd(char *fileName);
#endif
#ifdef SUPPORT_NFF
#pragma comment(lib,"libpfnff.lib")
extern pfNode *pfdLoadFile_nff(char *fileName);
#endif
#ifdef SUPPORT_M
#pragma comment(lib,"libpfm.lib")
extern pfNode *pfdLoadFile_m(char *fileName);
#endif
#ifdef SUPPORT_IRTP
#pragma comment(lib,"libpfirtp.lib")
extern pfNode *pfdLoadFile_irtp(char *fileName);
#endif
#ifdef SUPPORT_IM
#pragma comment(lib,"libpfim.lib")
extern pfNode *pfdLoadFile_im(char *fileName);
#endif
#ifdef SUPPORT_LSA
#pragma comment(lib,"libpflsa.lib")
extern pfNode *pfdLoadFile_lsa(char *fileName);
#endif
#ifdef SUPPORT_LODFIX
#pragma comment(lib,"libpflodfix.lib")
extern pfNode *pfdLoadFile_lodfix(char *fileName);
#endif
#ifdef SUPPORT_DWB
#pragma comment(lib,"libpfdwb.lib")
extern pfNode *pfdLoadFile_dwb(char *fileName);
#endif
#ifdef SUPPORT_DOUBLETRANS
#pragma comment(lib,"libpfdoubletrans.lib")
extern pfNode *pfdLoadFile_doubletrans(char *fileName);
#endif
#ifdef SUPPORT_DOUBLESCALE
#pragma comment(lib,"libpfdoublescale.lib")
extern pfNode *pfdLoadFile_doublescale(char *fileName);
#endif
#ifdef SUPPORT_DOUBLEROT
#pragma comment(lib,"libpfdoublerot.lib")
extern pfNode *pfdLoadFile_doublerot(char *fileName);
#endif
#ifdef SUPPORT_DEM
#pragma comment(lib,"libpfdem.lib")
extern pfNode *pfdLoadFile_dem(char *fileName);
#endif
#ifdef SUPPORT_CTOL
#pragma comment(lib,"libpfctol.lib")
extern pfNode *pfdLoadFile_ctol(char *fileName);
#endif
#ifdef SUPPORT_CLOSEST
#pragma comment(lib,"libpfclosest.lib")
extern pfNode *pfdLoadFile_closest(char *fileName);
#endif
#ifdef SUPPORT_BPOLY
#pragma comment(lib,"libpfbpoly.lib")
extern pfNode *pfdLoadFile_bpoly(char *fileName);
#endif
#ifdef SUPPORT_BYU
#pragma comment(lib,"libpfbyu.lib")
extern pfNode *pfdLoadFile_byu(char *fileName);
#endif
#ifdef SUPPORT_RPC
#pragma comment(lib,"libpfrpc.lib")
#include <Performer/pfdb/pfrpc.h>
#endif
#ifdef SUPPORT_IV
#pragma comment(lib,"libpfiv.lib")
#include <Performer/pfdb/pfiv.h>
#endif


ConverterDSO dsos[] = {
#ifdef SUPPORT_PFB
    { 
      NULL, 
      NULL,
      pfdLoadFile_pfb, 
      pfdStoreFile_pfb,
      pfdLoadNeededDSOs_pfb,
      NULL,
      NULL,
      pfdConverterMode_pfb,
      pfdGetConverterMode_pfb,
      pfdConverterAttr_pfb,
      pfdGetConverterAttr_pfb,
      pfdConverterVal_pfb,
      pfdGetConverterVal_pfb,
      "pfb"
    },
#endif
#ifdef SUPPORT_PFA
    {
      NULL, 
      NULL,
      pfdLoadFile_pfa, 
      pfdStoreFile_pfa,
      pfdLoadNeededDSOs_pfa,
      NULL,
      NULL,
      pfdConverterMode_pfa,
      pfdGetConverterMode_pfa,
      pfdConverterAttr_pfa,
      pfdGetConverterAttr_pfa,
      pfdConverterVal_pfa,
      pfdGetConverterVal_pfa,
      "pfa"
    },
#endif
#ifdef SUPPORT_OBJ
    {
      NULL, NULL, pfdLoadFile_obj, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "obj"
    },
#endif
#ifdef SUPPORT_FLT
    {
      NULL, 
      pfdInitConverter_flt,
      pfdLoadFile_flt, 
      NULL,
      NULL,
      NULL,
      NULL,
      pfdConverterMode_flt,
      pfdGetConverterMode_flt,
      pfdConverterAttr_flt,
      pfdGetConverterAttr_flt,
      pfdConverterVal_flt,
      pfdGetConverterVal_flt,
      "flt"
    },
#endif
#ifdef SUPPORT_GEOA
    {
      NULL, NULL, pfdLoadFile_geoa, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "geoa"
    },
#endif
#ifdef SUPPORT_GOPT
    {
      NULL, NULL, pfdLoadFile_gopt, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "gopt"
    },
#endif
#ifdef SUPPORT_BW
    {
      NULL, NULL, pfdLoadFile_bw, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "bw"
    },
#endif
#ifdef SUPPORT_BW
    {
      NULL, NULL, pfdLoadFile_breakup, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "breakup"
    },
#endif
#ifdef SUPPORT_GDS
    {
      NULL, NULL, pfdLoadFile_gds, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "gds"
    },
#endif
#ifdef SUPPORT_GFO
    {
      NULL, NULL, pfdLoadFile_gfo, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "gfo"
    },
#endif
#ifdef SUPPORT_MEDIT
    {
      NULL, NULL, pfdLoadFile_medit,
      NULL, NULL, NULL, NULL,
      pfdConverterMode_medit, pfdGetConverterMode_medit,
      NULL, NULL, NULL, NULL, "medit"
    },
#endif
#ifdef SUPPORT_PEGG
    {
      NULL, NULL, pfdLoadFile_pegg, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "pegg"
    },
#endif
#ifdef SUPPORT_3DS
    {
      NULL, NULL, pfdLoadFile_3ds, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "3ds"
    },
#endif
#ifdef SUPPORT_VCT
    {
      NULL, NULL, pfdLoadFile_vct, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "vct"
    },
#endif
#ifdef SUPPORT_DTED
    {
      NULL, NULL, pfdLoadFile_dted, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "dted"
    },
#endif
#ifdef SUPPORT_H
    {
      NULL, NULL, pfdLoadFile_h, pfdStoreFile_h,
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "h"
    },
#endif
#ifdef SUPPORT_BIN
    {
      NULL, NULL, pfdLoadFile_bin, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "bin"
    },
#endif
#ifdef SUPPORT_EVT
    {
      NULL, NULL, pfdLoadFile_evt, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "evt"
    },
#endif
#ifdef SUPPORT_LSB
    {
      NULL, NULL, pfdLoadFile_lsb, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "lsb"
    },
#endif
#ifdef SUPPORT_STLB
    {
      NULL, NULL, pfdLoadFile_stlb, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "stlb"
    },
#endif
#ifdef SUPPORT_SGO
    {
      NULL, NULL, pfdLoadFile_sgo, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "sgo"
    },
#endif
#ifdef SUPPORT_UNC
    {
      NULL, NULL, pfdLoadFile_unc, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "unc"
    },
#endif
#ifdef SUPPORT_SUBDIV
    {
      NULL, NULL, pfdLoadFile_subdiv, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "subdiv"
    },
#endif
#ifdef SUPPORT_TRANS
    {
      NULL, NULL, pfdLoadFile_trans, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "trans"
    },
#endif
#ifdef SUPPORT_TTOL
    {
      NULL, NULL, pfdLoadFile_ttol, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "ttol"
    },
#endif
#ifdef SUPPORT_TRI
    {
      NULL, NULL, pfdLoadFile_tri, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "tri"
    },
#endif
#ifdef SUPPORT_SV
    {
      NULL, NULL, pfdLoadFile_sv, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "sv"
    },
#endif
#ifdef SUPPORT_SUBSTCLIP
    {
      NULL, NULL, pfdLoadFile_substclip, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "substclip"
    },
#endif
#ifdef SUPPORT_STLA
    {
      NULL, NULL, pfdLoadFile_stla, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "stla"
    },
#endif



#ifdef SUPPORT_SPONGE
    {
      NULL, NULL, pfdLoadFile_sponge, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "sponge"
    },
#endif
#ifdef SUPPORT_SPF
    {
      NULL, NULL, pfdLoadFile_spf, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "spf"
    },
#endif
#ifdef SUPPORT_SPHERE
    {
      NULL, NULL, pfdLoadFile_sphere, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "sphere"
    },
#endif
#ifdef SUPPORT_SGF
    {
      NULL, NULL, pfdLoadFile_sgf, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "sgf"
    },
#endif
#ifdef SUPPORT_SCALE
    {
      NULL, NULL, pfdLoadFile_scale, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "scale"
    },
#endif
#ifdef SUPPORT_ROT
    {
      NULL, NULL, pfdLoadFile_rot, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "rot"
    },
#endif
#ifdef SUPPORT_PTS
    {
      NULL, NULL, pfdLoadFile_pts, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "pts"
    },
#endif
#ifdef SUPPORT_PROJTEX
    {
      NULL, NULL, pfdLoadFile_projtex, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "projtex"
    },
#endif
#ifdef SUPPORT_PROC
    {
      NULL, NULL, pfdLoadFile_proc, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "proc"
    },
#endif
#ifdef SUPPORT_POLY
    {
      NULL, NULL, pfdLoadFile_poly, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "poly"
    },
#endif
#ifdef SUPPORT_PHD
    {
      NULL, NULL, pfdLoadFile_phd, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "phd"
    },
#endif
#ifdef SUPPORT_NFF
    {
      NULL, NULL, pfdLoadFile_nff, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "nff"
    },
#endif
#ifdef SUPPORT_M
    {
      NULL, NULL, pfdLoadFile_m, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "m"
    },
#endif
#ifdef SUPPORT_IRTP
    {
      NULL, NULL, pfdLoadFile_irtp, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "irtp"
    },
#endif
#ifdef SUPPORT_IM
    {
      NULL, NULL, pfdLoadFile_im, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "im"
    },
#endif
#ifdef SUPPORT_LSA
    {
      NULL, NULL, pfdLoadFile_lsa, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "lsa"
    },
#endif
#ifdef SUPPORT_LODFIX
    {
      NULL, NULL, pfdLoadFile_lodfix, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "lodfix"
    },
#endif
#ifdef SUPPORT_DWB
    {
      NULL, NULL, pfdLoadFile_dwb, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "dwb"
    },
#endif
#ifdef SUPPORT_DOUBLETRANS
    {
      NULL, NULL, pfdLoadFile_doubletrans, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "doubletrans"
    },
#endif
#ifdef SUPPORT_DOUBLESCALE
    {
      NULL, NULL, pfdLoadFile_doublescale, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "doublescale"
    },
#endif
#ifdef SUPPORT_DOUBLEROT
    {
      NULL, NULL, pfdLoadFile_doublerot, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "doublerot"
    },
#endif
#ifdef SUPPORT_DEM
    {
      NULL, NULL, pfdLoadFile_dem, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "dem"
    },
#endif
#ifdef SUPPORT_CTOL
    {
      NULL, NULL, pfdLoadFile_ctol, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "ctol"
    },
#endif
#ifdef SUPPORT_CLOSEST
    {
      NULL, NULL, pfdLoadFile_closest, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "closest"
    },
#endif
#ifdef SUPPORT_BPOLY
    {
      NULL, NULL, pfdLoadFile_bpoly, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "bpoly"
    },
#endif
#ifdef SUPPORT_BYU
    {
      NULL, NULL, pfdLoadFile_byu, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "buy"
    },
#endif
#ifdef SUPPORT_CT
    {
      NULL, pfdInitConverter_ct, pfdLoadFile_ct, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "ct"
    },
#if 0
    { /* XXX Alex -- libpfcte.lib doesn't get created ... */
      NULL, NULL, pfdLoadFile_cte, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "cte"
    },
#endif
#endif
#ifdef SUPPORT_DXF
    {
      NULL, NULL, pfdLoadFile_dxf, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "dxf"
    },
#endif
#ifdef SUPPORT_ARCINFO
    {
      NULL, NULL, pfdLoadFile_arcinfo, 
      NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, "arcinfo"
    },
#endif
#ifdef SUPPORT_RPC
    { 
      NULL, 
      NULL,
      pfdLoadFile_rpc, 
      NULL,
      NULL,
      NULL,
      NULL,
      pfdConverterMode_rpc,
      pfdGetConverterMode_rpc,
      pfdConverterAttr_rpc,
      pfdGetConverterAttr_rpc,
      pfdConverterVal_rpc,
      pfdGetConverterVal_rpc,
      "rpc"
    },
#endif
#ifdef SUPPORT_IV
    { 
      NULL, 
      pfdInitConverter_iv,
      pfdLoadFile_iv, 
      NULL,
      NULL,
      NULL,
      pfdConvertFrom_iv,
      pfdConverterMode_iv,
      pfdGetConverterMode_iv,
      NULL,
      NULL,
      NULL,
      NULL,
      "iv"
    },
#endif
};
#endif /* WIN32 && PFSTATICLIB */

#ifdef __cplusplus
}
#endif

#endif /* __PFD_LOAD_FILE_H__ */
