#ifndef _VI_UT_CFG_H_
#define _VI_UT_CFG_H_

/*
 * vi_ut compile-time module isolation.
 *
 * VI_UT_MINIMAL: master switch. When enabled (=1), vi_ut is built with only
 * the CVI_VI API (+ the unavoidable SYS/VB infrastructure from libsys.a).
 * Only CASE_PATGEN_FE_DRAM_POST_DRAM is guaranteed to run in this mode;
 * other cases that depend on a non-VI module are macro-isolated out.
 *
 * VI_UT_MINIMAL=0 (make VI_UT_MINIMAL=0): patgen+ISP / sensor+ISP /
 * rawreplay+ISP. vi_ut_isp_helper.c is compiled, ISP_LIBS linked, and
 * patgen cases run the ISP pipeline (3A tuning suppressed via tuning_dis).
 * patgen+ISP requires this non-minimal build.
 *
 * VI_UT_USE_<MOD>: per-module switches. Default to (!VI_UT_MINIMAL) so the
 * full build is unchanged; each can be overridden individually, e.g.
 * -DVI_UT_USE_GDC=1 to keep GDC even under VI_UT_MINIMAL.
 *
 * NOTE: only function CALLS are gated. Module headers stay included
 * unconditionally (their types are used outside gated regions; headers
 * impose zero link cost).
 */

#ifndef VI_UT_MINIMAL
#define VI_UT_MINIMAL 0
#endif

#ifndef VI_UT_USE_ISP
#define VI_UT_USE_ISP   (!VI_UT_MINIMAL)
#endif

#ifndef VI_UT_USE_SNS
#define VI_UT_USE_SNS   (!VI_UT_MINIMAL)
#endif

#ifndef VI_UT_USE_MIPI
#define VI_UT_USE_MIPI  (!VI_UT_MINIMAL)
#endif

#ifndef VI_UT_USE_VPSS
#define VI_UT_USE_VPSS  (!VI_UT_MINIMAL)
#endif

#ifndef VI_UT_USE_GDC
#define VI_UT_USE_GDC   (!VI_UT_MINIMAL)
#endif

#ifndef VI_UT_USE_BIN
#define VI_UT_USE_BIN   (!VI_UT_MINIMAL)
#endif

#endif /* _VI_UT_CFG_H_ */
