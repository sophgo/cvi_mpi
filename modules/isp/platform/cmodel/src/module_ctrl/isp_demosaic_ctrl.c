#include "isp_module_ctrl_ini.h"

CVI_S32 isp_demosaic_ctrl_postprocess_fill_file(VI_PIPE ViPipe)
{
	CVI_S32 ret = CVI_SUCCESS;
	struct isp_demosaic_ctrl_runtime *runtime = _get_demosaic_ctrl_runtime(ViPipe);

	if (runtime == CVI_NULL) {
		return CVI_FAILURE;
	}

	const ISP_DEMOSAIC_ATTR_S *demosaic_attr = NULL;

	isp_demosaic_ctrl_get_demosaic_attr(ViPipe, &demosaic_attr);

	isp_ini_fill_section("cfa");

	/* reg_cfa_cfa_reg0 (skip hw_auto_cg_en) */
	isp_ini_fill_value("cfa:reg_cfa_enable", demosaic_attr->Enable);
	isp_ini_fill_value("cfa:reg_cfa_denoise_enable", demosaic_attr->CfaDenoiseEnable);
	isp_ini_fill_value("cfa:reg_u1_cfa_drcnr_rawgf_enable", 0);
	isp_ini_fill_value("cfa:reg_u1_cfa_drcnr_enable", 0);
	isp_ini_fill_value("cfa:reg_u2_cfa_drcnr_luma_mode", 0);

	/* reg_cfa_cfa_eth_0 */
	isp_ini_fill_value("cfa:reg_cfa_edge_dth", demosaic_attr->CfaEdgeDth);
	isp_ini_fill_value("cfa:reg_cfa_edge_dth2", demosaic_attr->CfaEdgeDth2);

	/* reg_cfa_cfa_freq_0 */
	isp_ini_fill_value("cfa:reg_cfa_freq_th", demosaic_attr->CfaFreqTh);
	isp_ini_fill_value("cfa:reg_cfa_freq_blend", demosaic_attr->CfaFreqBlend);

	/* reg_cfa_cfa_kf_0 */
	isp_ini_fill_value("cfa:reg_cfa_kfmax", demosaic_attr->CfaKfmax);
	isp_ini_fill_value("cfa:reg_cfa_kfmin", demosaic_attr->CfaKfmin);

	/* reg_cfa_cfa_eth_1 */
	isp_ini_fill_value("cfa:reg_cfa_eth0", demosaic_attr->CfaEth0);
	isp_ini_fill_value("cfa:reg_cfa_eth1", demosaic_attr->CfaEth1);
	isp_ini_fill_value("cfa:reg_cfa_eth2", demosaic_attr->CfaEth2);
	isp_ini_fill_value("cfa:reg_cfa_dth", demosaic_attr->CfaDth);

	/* skip reg_cfa_shadow_rd_sel */

	/* sync from cmodel, may costdown in phobos3
	 * missing: reg_cfa_tuningMode
	 */

	return ret;
}
