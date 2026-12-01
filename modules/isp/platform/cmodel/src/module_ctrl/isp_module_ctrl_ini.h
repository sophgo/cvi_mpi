
#ifndef _ISP_MODULE_CTRL_INI_H_
#define _ISP_MODULE_CTRL_INI_H_

#include "cvi_comm_isp.h"
#include "isp_main_local.h"
#include "isp_debug.h"
#include "isp_defines.h"
#include "isp_mgr_buf.h"
#include "isp_tun_buf_ctrl.h"

#include "isp_ini_fill_ctrl.h"

CVI_S32 isp_blc_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_bnr_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_ca2_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_ca_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_cadj_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_ccm_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_cctrl_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_cnr_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_crosstalk_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_csc_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_dci_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_demosaic_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_dpc_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_drc_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_gamma_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_ldci_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_mlsc_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_mono_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_presharpen_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_rlsc_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_sharpen_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_sts_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_tnr_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_wb_ctrl_postprocess_fill_file(VI_PIPE ViPipe);
CVI_S32 isp_ycontrast_ctrl_postprocess_fill_file(VI_PIPE ViPipe);

#endif

