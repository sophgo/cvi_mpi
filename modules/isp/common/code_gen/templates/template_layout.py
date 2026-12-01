LAYOUT_MODULE_DICT = {
	"ID": "id",
	"READY": True,
	"TYPE": "REG_API_MPI",
	"CONTENTS": {
		"CONTENT": []
	},
	"LAYOUTS": {
		"LAYOUT": []
	}
}

LAYOUT_FIX_DICT = {
	"FUNCTIONS": {
		"ORDER": [
			{
				"ALL": [
					"Top",
					"Pub Attr",
					"LSC",
					"Statistics Config",
					"Exposure attr",
					"WDR Exposure Attr",
					"Smart Exposure Attr",
					"AE Route",
					"IRIS",
					"Exposure Info",
					"Focus Attr",
					"WB Attr",
					"WB Info",
					"FSHDR",
					"DPC",
					"Crosstalk",
					"BNR",
					"BLC",
					"RLSC",
					"DRC",
					"Demosaic",
					"PFR",
					"CCM",
					"RGB Gamma",
					"CLUT",
					"CSC",
					"LDCI",
					"DCI",
					"PreSharpen",
					"3DNR",
					"CNR",
					"Y Sharpen",
					"CA",
					"CA Lite",
					"Y Contrast",
					"Mono",
					"VPSS Adjustment",
					"ISPtoVC"
				]
			}
		],
		"TOP_SWITCH": [
			{
				"TOP_TITLE": "Mlsc",
				"MODULE": "LSC",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Fusion",
				"MODULE": "FSHDR",
				"MODULE_TITLE": "FusionEnable"
			},
			{
				"TOP_TITLE": "MapCurve",
				"MODULE": "FSHDR",
				"MODULE_TITLE": "MCurveEnable"
			},
			{
				"TOP_TITLE": "Dpc",
				"MODULE": "DPC",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "CrossTalk",
				"MODULE": "Crosstalk",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Bnr",
				"MODULE": "BNR",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Blc",
				"MODULE": "BLC",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Rlsc",
				"MODULE": "RLSC",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Drc",
				"MODULE": "DRC",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Demosaic",
				"MODULE": "Demosaic",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Pfr",
				"MODULE": "PFR",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Ccm",
				"MODULE": "CCM",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Gamma",
				"MODULE": "RGB GAMMA",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Clut",
				"MODULE": "CLUT",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Csc",
				"MODULE": "CSC",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Ldci",
				"MODULE": "LDCI",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Dci",
				"MODULE": "DCI",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "PreSharpen",
				"MODULE": "PreSharpen",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Tnr",
				"MODULE": "3DNR",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Cnr",
				"MODULE": "CNR",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Sharpen",
				"MODULE": "Y Sharpen",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Ca",
				"MODULE": "CA",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Ca2",
				"MODULE": "CA Lite",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "YContrast",
				"MODULE": "Y Contrast",
				"MODULE_TITLE": "Enable"
			},
			{
				"TOP_TITLE": "Mono",
				"MODULE": "Mono",
				"MODULE_TITLE": "Enable"
			}
		],
		"FUNCTION": [
			{
				"ID": "Top",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_TOP_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "Top",
							"MEMBER": [
								"ISP_TOP_ATTR_S.ViPipe",
								"ISP_TOP_ATTR_S.ViChn",
								"ISP_TOP_ATTR_S.VpssGrp",
								"ISP_TOP_ATTR_S.VpssChn"
							]
						},
						{
							"TITLE": "RAW PIPE",
							"MEMBER": [
								"ISP_TOP_ATTR_S.Mlsc",
								"ISP_TOP_ATTR_S.Fusion",
								"ISP_TOP_ATTR_S.MapCurve",
								"ISP_TOP_ATTR_S.Dpc",
								"ISP_TOP_ATTR_S.CrossTalk",
								"ISP_TOP_ATTR_S.Bnr",
								"ISP_TOP_ATTR_S.Blc",
								"ISP_TOP_ATTR_S.Rlsc",
								"ISP_TOP_ATTR_S.Drc",
								"ISP_TOP_ATTR_S.Demosaic"
							]
						},
						{
							"TITLE": "RGB PIPE",
							"MEMBER": [
								"ISP_TOP_ATTR_S.Pfr",
								"ISP_TOP_ATTR_S.Ccm",
								"ISP_TOP_ATTR_S.Gamma",
								"ISP_TOP_ATTR_S.Clut",
								"ISP_TOP_ATTR_S.Csc"
							]
						},
						{
							"TITLE": "YUV PIPE",
							"MEMBER": [
								"ISP_TOP_ATTR_S.Ldci",
								"ISP_TOP_ATTR_S.Dci",
								"ISP_TOP_ATTR_S.PreSharpen",
								"ISP_TOP_ATTR_S.Tnr",
								"ISP_TOP_ATTR_S.Cnr",
								"ISP_TOP_ATTR_S.Sharpen",
								"ISP_TOP_ATTR_S.Ca",
								"ISP_TOP_ATTR_S.Ca2",
								"ISP_TOP_ATTR_S.YContrast",
								"ISP_TOP_ATTR_S.Mono"
							]
						}
					]
				}
			},
			{
				"ID": "Pub Attr",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_PUB_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "Pub attr",
							"MEMBER": [
								"ISP_PUB_ATTR_S.f32FrameRate"
							]
						}
					]
				}
			},
			{
				"ID": "WB Attr",
				"READY": True,
				"PREFIX": False,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_WB_ATTR_S",
						"ISP_AWB_Calibration_Gain_S",
						"ISP_AWB_ATTR_EX_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "Common",
							"MEMBER": [
								"ISP_WB_ATTR_S.bByPass",
								"ISP_WB_ATTR_S.enOpType",
								"ISP_WB_ATTR_S.stAuto.bEnable",
								"ISP_WB_ATTR_S.enAlgType",
								"ISP_WB_ATTR_S.stAuto.u16Speed",
								"ISP_WB_ATTR_S.u8AWBRunInterval",
								"ISP_WB_ATTR_S.stAuto.enAlgType",
								"ISP_WB_ATTR_S.stAuto.u16ZoneSel",
								"ISP_WB_ATTR_S.enWdrStsMode",
								"ISP_WB_ATTR_S.u8DebugMode",
								"HEADER:Mannual Attr",
								"ISP_WB_ATTR_S.stManual.u16Rgain",
								"ISP_WB_ATTR_S.stManual.u16Grgain",
								"ISP_WB_ATTR_S.stManual.u16Gbgain",
								"ISP_WB_ATTR_S.stManual.u16Bgain",
								"HEADER:Calibraion Data",
								"ISP_AWB_Calibration_Gain_S.u16ColorTemperature",
								"ISP_AWB_Calibration_Gain_S.u16AvgRgain",
								"ISP_AWB_Calibration_Gain_S.u16AvgBgain",
								"ISP_WB_ATTR_S.stAuto.u16RefColorTemp",
								"ISP_WB_ATTR_S.stAuto.au16StaticWB",
								"ISP_WB_ATTR_S.stAuto.as32CurvePara"
							]
						},
						{
							"TITLE": "Target&Curve",
							"MEMBER": [
								"ISP_AWB_ATTR_EX_S.u8Tolerance",
								"ISP_WB_ATTR_S.stAuto.bGainNormEn",
								"ISP_WB_ATTR_S.stAuto.bShiftLimitEn",
								"ISP_WB_ATTR_S.stAuto.bNaturalCastEn",
								"ISP_AWB_ATTR_EX_S.adjBgainMode",
								"ISP_AWB_ATTR_EX_S.u16TargetCT",
								"ISP_AWB_ATTR_EX_S.u8TargetStrength",
								"HEADER:Curve",
								"ISP_WB_ATTR_S.stAuto.u16HighColorTemp",
								"ISP_WB_ATTR_S.stAuto.u16LowColorTemp",
								"ISP_WB_ATTR_S.stAuto.u16ShiftLimit",
								"ISP_AWB_ATTR_EX_S.u16CurveLLimit",
								"ISP_AWB_ATTR_EX_S.u16CurveRLimit",
								"ISP_WB_ATTR_S.stAuto.stCTLimit.bEnable",
								"ISP_WB_ATTR_S.stAuto.stCTLimit.enOpType",
								"ISP_WB_ATTR_S.stAuto.stCTLimit.u16HighRgLimit",
								"ISP_WB_ATTR_S.stAuto.stCTLimit.u16HighBgLimit",
								"ISP_WB_ATTR_S.stAuto.stCTLimit.u16LowRgLimit",
								"ISP_WB_ATTR_S.stAuto.stCTLimit.u16LowBgLimit",
								"ISP_AWB_ATTR_EX_S.bFineTunEn",
								"ISP_AWB_ATTR_EX_S.u8FineTunStrength",
								"ISP_WB_ATTR_S.stAuto.stCbCrTrack.bEnable",
								"ISP_WB_ATTR_S.stAuto.stCbCrTrack.au16CrMax",
								"ISP_WB_ATTR_S.stAuto.stCbCrTrack.au16CrMin",
								"ISP_WB_ATTR_S.stAuto.stCbCrTrack.au16CbMax",
								"ISP_WB_ATTR_S.stAuto.stCbCrTrack.au16CbMin",
								"ISP_AWB_ATTR_EX_S.stRegion.u16Region1",
								"ISP_AWB_ATTR_EX_S.stRegion.u16Region2",
								"ISP_AWB_ATTR_EX_S.stRegion.u16Region3"
							]
						},
						{
							"TITLE": "Weight",
							"MEMBER": [
								"ISP_AWB_ATTR_EX_S.au16MultiCTBin",
								"ISP_AWB_ATTR_EX_S.au16MultiCTWt",
								"ISP_AWB_ATTR_EX_S.u8ZoneRadius",
								"ISP_AWB_ATTR_EX_S.stInOrOut.bEnable",
								"ISP_AWB_ATTR_EX_S.stInOrOut.enOpType",
								"ISP_AWB_ATTR_EX_S.stInOrOut.enOutdoorStatus",
								"ISP_AWB_ATTR_EX_S.stInOrOut.u32OutThresh",
								"ISP_AWB_ATTR_EX_S.stInOrOut.u16LowStart",
								"ISP_AWB_ATTR_EX_S.stInOrOut.u16LowStop",
								"ISP_AWB_ATTR_EX_S.stInOrOut.u16HighStart",
								"ISP_AWB_ATTR_EX_S.stInOrOut.u16HighStop",
								"ISP_AWB_ATTR_EX_S.stInOrOut.bGreenEnhanceEn",
								"ISP_AWB_ATTR_EX_S.stInOrOut.u8OutShiftLimit",
								"ISP_WB_ATTR_S.stAuto.stLumaHist.bEnable",
								"ISP_WB_ATTR_S.stAuto.stLumaHist.enOpType",
								"ISP_WB_ATTR_S.stAuto.stLumaHist.au8HistThresh",
								"ISP_WB_ATTR_S.stAuto.stLumaHist.au16HistWt",
								"ISP_AWB_ATTR_EX_S.stInterference.u8Mode",
								"ISP_AWB_ATTR_EX_S.stInterference.u8Limit",
								"ISP_AWB_ATTR_EX_S.stInterference.u8Radius",
								"ISP_AWB_ATTR_EX_S.stInterference.u8Ratio",
								"ISP_AWB_ATTR_EX_S.stInterference.u8Distance",
								"ISP_WB_ATTR_S.stAuto.bAWBZoneWtEn",
								"ISP_WB_ATTR_S.stAuto.au8ZoneWt"
							]
						},
						{
							"TITLE": "ExtraLigh&Saturation",
							"MEMBER": [
								"ISP_AWB_ATTR_EX_S.bExtraLightEn",
								"ISP_AWB_ATTR_EX_S.stLightInfo[0].u16WhiteRgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[0].u16WhiteBgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[0].u16ExpQuant",
								"ISP_AWB_ATTR_EX_S.stLightInfo[0].u8LightStatus",
								"ISP_AWB_ATTR_EX_S.stLightInfo[0].u8Radius",
								"ISP_AWB_ATTR_EX_S.stLightInfo[1].u16WhiteRgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[1].u16WhiteBgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[1].u16ExpQuant",
								"ISP_AWB_ATTR_EX_S.stLightInfo[1].u8LightStatus",
								"ISP_AWB_ATTR_EX_S.stLightInfo[1].u8Radius",
								"ISP_AWB_ATTR_EX_S.stLightInfo[2].u16WhiteRgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[2].u16WhiteBgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[2].u16ExpQuant",
								"ISP_AWB_ATTR_EX_S.stLightInfo[2].u8LightStatus",
								"ISP_AWB_ATTR_EX_S.stLightInfo[2].u8Radius",
								"ISP_AWB_ATTR_EX_S.stLightInfo[3].u16WhiteRgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[3].u16WhiteBgain",
								"ISP_AWB_ATTR_EX_S.stLightInfo[3].u16ExpQuant",
								"ISP_AWB_ATTR_EX_S.stLightInfo[3].u8LightStatus",
								"ISP_AWB_ATTR_EX_S.stLightInfo[3].u8Radius",
								"HEADER:Saturation",
								"ISP_AWB_ATTR_EX_S.bMultiLightSourceEn",
								"ISP_AWB_ATTR_EX_S.enMultiLSType",
								"ISP_AWB_ATTR_EX_S.u16MultiLSScaler",
								"ISP_AWB_ATTR_EX_S.u16MultiLSThr",
								"ISP_AWB_ATTR_EX_S.u16CALumaDiff",
								"ISP_AWB_ATTR_EX_S.u16CAAdjustRatio"
							]
						},
						{
							"TITLE": "Local Tune",
							"MEMBER": [
								"ISP_AWB_ATTR_EX_S.stSkin.u8Mode",
								"ISP_AWB_ATTR_EX_S.stSkin.u16RgainDiff",
								"ISP_AWB_ATTR_EX_S.stSkin.u16BgainDiff",
								"ISP_AWB_ATTR_EX_S.stSkin.u8Radius",
								"ISP_AWB_ATTR_EX_S.stSky.u8Mode",
								"ISP_AWB_ATTR_EX_S.stSky.u8ThrLv",
								"ISP_AWB_ATTR_EX_S.stSky.u16Rgain",
								"ISP_AWB_ATTR_EX_S.stSky.u16Bgain",
								"ISP_AWB_ATTR_EX_S.stSky.u16MapRgain",
								"ISP_AWB_ATTR_EX_S.stSky.u16MapBgain",
								"ISP_AWB_ATTR_EX_S.stSky.u8Radius",
								"ISP_AWB_ATTR_EX_S.stGrass.u8Mode",
								"ISP_AWB_ATTR_EX_S.stGrass.u8ThrLv",
								"ISP_AWB_ATTR_EX_S.stGrass.u16Rgain",
								"ISP_AWB_ATTR_EX_S.stGrass.u16Bgain",
								"ISP_AWB_ATTR_EX_S.stGrass.u16MapRgain",
								"ISP_AWB_ATTR_EX_S.stGrass.u16MapBgain",
								"ISP_AWB_ATTR_EX_S.stGrass.u8Radius",
								"ISP_AWB_ATTR_EX_S.stCtLv.bEnable",
								"ISP_AWB_ATTR_EX_S.stCtLv.au16MultiCTBin",
								"ISP_AWB_ATTR_EX_S.stCtLv.s8ThrLv",
								"ISP_AWB_ATTR_EX_S.stCtLv.au16MultiCTWt",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u8LowLvMode",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u16LowLvCT",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u16LowLvThr",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u16LowLvRatio",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u8HighLvMode",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u16HighLvCT",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u16HighLvThr",
								"ISP_AWB_ATTR_EX_S.stShiftLv.u16HighLvRatio",
								"ISP_AWB_ATTR_EX_S.reserve"
							]
						}
					]
				}
			},
			{
				"ID": "WDR Exposure Attr",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_WDR_EXPOSURE_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "WDRExposureAttr",
							"MEMBER": [
								"ISP_WDR_EXPOSURE_ATTR_S.enExpRatioType",
								"ISP_WDR_EXPOSURE_ATTR_S.au32ExpRatio",
								"ISP_WDR_EXPOSURE_ATTR_S.u32ExpRatioMax",
								"ISP_WDR_EXPOSURE_ATTR_S.u32ExpRatioMin",
								"ISP_WDR_EXPOSURE_ATTR_S.u16Tolerance",
								"ISP_WDR_EXPOSURE_ATTR_S.u16Speed",
								"ISP_WDR_EXPOSURE_ATTR_S.u16RatioBias",
								"ISP_WDR_EXPOSURE_ATTR_S.u8SECompensation",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SEHisThr",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SEHis255CntThr1",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SEHis255CntThr2",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SEHisCntRatio1",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SEHisCntRatio2"
							]
						},
						{
							"TITLE": "WDRExposureAttr",
							"MEMBER": [
								"ISP_WDR_EXPOSURE_ATTR_S.au8LEAdjustTargetMin",
								"ISP_WDR_EXPOSURE_ATTR_S.au8LEAdjustTargetMax",
								"ISP_WDR_EXPOSURE_ATTR_S.au8SEAdjustTargetMin",
								"ISP_WDR_EXPOSURE_ATTR_S.au8SEAdjustTargetMax",
								"ISP_WDR_EXPOSURE_ATTR_S.au8FrameAvgLumaMin",
								"ISP_WDR_EXPOSURE_ATTR_S.au8FrameAvgLumaMax",
								"ISP_WDR_EXPOSURE_ATTR_S.u8AdjustTargetDetectFrmNum",
								"ISP_WDR_EXPOSURE_ATTR_S.u32DiffPixelNum",
								"ISP_WDR_EXPOSURE_ATTR_S.u16LELowBinThr",
								"ISP_WDR_EXPOSURE_ATTR_S.u16LEHighBinThr",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SELowBinThr",
								"ISP_WDR_EXPOSURE_ATTR_S.u16SEHighBinThr"
							]
						}
					]
				}
			},
			{
				"ID": "WB Info",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_WB_INFO_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "WBInfo",
							"MEMBER": [
								"ISP_WB_INFO_S.u16Rgain",
								"ISP_WB_INFO_S.u16Grgain",
								"ISP_WB_INFO_S.u16Gbgain",
								"ISP_WB_INFO_S.u16Bgain",
								"ISP_WB_INFO_S.u16Saturation",
								"ISP_WB_INFO_S.u16ColorTemp",
								"ISP_WB_INFO_S.au16CCM",
								"ISP_WB_INFO_S.u32FirstStableTime",
								"ISP_WB_INFO_S.enInOutStatus",
								"ISP_WB_INFO_S.s16Bv"
							]
						}
					]
				}
			},
			{
				"ID": "AE Route",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"PQT_AE_ROUTE_S",
						"PQT_AE_ROUTE_SF_S",
						"PQT_AE_ROUTE_EX_S",
						"PQT_AE_ROUTE_EX_SF_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "AE Route",
							"MEMBER": [
								"PQT_AE_ROUTE_S.ISP_AE_ROUTE_S.u32TotalNum",
								"PQT_AE_ROUTE_S.ISP_AE_ROUTE_S.astRouteNode",
								"HEADER:AE RouteSF",
								"PQT_AE_ROUTE_SF_S.ISP_AE_ROUTE_S.u32TotalNum",
								"PQT_AE_ROUTE_SF_S.ISP_AE_ROUTE_S.astRouteNode"
							]
						},
						{
							"TITLE": "AE RouteEx",
							"MEMBER": [
								"PQT_AE_ROUTE_EX_S.ISP_AE_ROUTE_EX_S.u32TotalNum",
								"PQT_AE_ROUTE_EX_S.ISP_AE_ROUTE_EX_S.astRouteExNode",
								"HEADER:AE RouteExSF",
								"PQT_AE_ROUTE_EX_SF_S.ISP_AE_ROUTE_EX_S.u32TotalNum",
								"PQT_AE_ROUTE_EX_SF_S.ISP_AE_ROUTE_EX_S.astRouteExNode"
							]
						}
					]
				}
			},
			{
				"ID": "IRIS",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_IRIS_ATTR_S",
						"ISP_DCIRIS_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "IrisAttr",
							"MEMBER": [
								"ISP_IRIS_ATTR_S.bEnable",
								"ISP_IRIS_ATTR_S.enOpType",
								"ISP_IRIS_ATTR_S.enIrisType",
								"ISP_IRIS_ATTR_S.enIrisStatus",
								"ISP_IRIS_ATTR_S.stMIAttr.u32HoldValue",
								"ISP_IRIS_ATTR_S.stMIAttr.enIrisFNO"
							]
						},
						{
							"TITLE": "Dciris Attr",
							"MEMBER": [
								"ISP_DCIRIS_ATTR_S.s32Kp",
								"ISP_DCIRIS_ATTR_S.s32Ki",
								"ISP_DCIRIS_ATTR_S.s32Kd",
								"ISP_DCIRIS_ATTR_S.u32MinPwmDuty",
								"ISP_DCIRIS_ATTR_S.u32MaxPwmDuty",
								"ISP_DCIRIS_ATTR_S.u32OpenPwmDuty",
								"ISP_DCIRIS_ATTR_S.u32MaxSafeLuma",
								"ISP_DCIRIS_ATTR_S.u32ToSafePwmDuty",
								"ISP_DCIRIS_ATTR_S.enIrisPIDMode"
							]
						}
					]
				}
			},
			{
				"ID": "Exposure attr",
				"READY": True,
				"PREFIX": False,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_EXPOSURE_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "Exposure",
							"MEMBER": [
								"ISP_EXPOSURE_ATTR_S.bByPass",
								"ISP_EXPOSURE_ATTR_S.enOpType",
								"ISP_EXPOSURE_ATTR_S.u8AERunInterval",
								"ISP_EXPOSURE_ATTR_S.bHistStatAdjust",
								"ISP_EXPOSURE_ATTR_S.bAERouteExValid",
								"ISP_EXPOSURE_ATTR_S.bAEGainSepCfg",
								"ISP_EXPOSURE_ATTR_S.s8SensorSensitivity",
								"ISP_EXPOSURE_ATTR_S.u8DebugMode",
								"HEADER:Exposure Manual",
								"ISP_EXPOSURE_ATTR_S.stManual.enExpTimeOpType",
								"ISP_EXPOSURE_ATTR_S.stManual.enGainType",
								"ISP_EXPOSURE_ATTR_S.stManual.enISONumOpType",
								"ISP_EXPOSURE_ATTR_S.stManual.enAGainOpType",
								"ISP_EXPOSURE_ATTR_S.stManual.enDGainOpType",
								"ISP_EXPOSURE_ATTR_S.stManual.enISPDGainOpType",
								"ISP_EXPOSURE_ATTR_S.stManual.u32ExpTime",
								"ISP_EXPOSURE_ATTR_S.stManual.u32ISONum",
								"ISP_EXPOSURE_ATTR_S.stManual.u32AGain",
								"ISP_EXPOSURE_ATTR_S.stManual.u32DGain",
								"ISP_EXPOSURE_ATTR_S.stManual.u32ISPDGain"
							]
						},
						{
							"TITLE": "Exposure Auto",
							"MEMBER": [
								"ISP_EXPOSURE_ATTR_S.stAuto.stExpTimeRange.u32Max",
								"ISP_EXPOSURE_ATTR_S.stAuto.stExpTimeRange.u32Min",
								"ISP_EXPOSURE_ATTR_S.stAuto.enGainType",
								"ISP_EXPOSURE_ATTR_S.stAuto.stISONumRange.u32Max",
								"ISP_EXPOSURE_ATTR_S.stAuto.stISONumRange.u32Min",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAGainRange.u32Max",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAGainRange.u32Min",
								"ISP_EXPOSURE_ATTR_S.stAuto.stDGainRange.u32Max",
								"ISP_EXPOSURE_ATTR_S.stAuto.stDGainRange.u32Min",
								"ISP_EXPOSURE_ATTR_S.stAuto.stISPDGainRange.u32Max",
								"ISP_EXPOSURE_ATTR_S.stAuto.stISPDGainRange.u32Min",
								"ISP_EXPOSURE_ATTR_S.stAuto.stSysGainRange.u32Max",
								"ISP_EXPOSURE_ATTR_S.stAuto.stSysGainRange.u32Min",
								"ISP_EXPOSURE_ATTR_S.stAuto.enAEStrategyMode",
								"ISP_EXPOSURE_ATTR_S.stAuto.u16AEStrategyThr",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8HighLightLumaThr",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8HighLightBufLumaThr",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8LowLightLumaThr",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8LowLightBufLumaThr",
								"ISP_EXPOSURE_ATTR_S.stAuto.bHistogramAssist"
							]
						},
						{
							"TITLE": "Exposure Auto",
							"MEMBER": [
								"ISP_EXPOSURE_ATTR_S.stAuto.au8AdjustTargetMin",
								"ISP_EXPOSURE_ATTR_S.stAuto.au8AdjustTargetMax",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8Speed",
								"ISP_EXPOSURE_ATTR_S.stAuto.u16BlackSpeedBias",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8Tolerance",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8Compensation",
								"ISP_EXPOSURE_ATTR_S.stAuto.u16EVBias",
								"ISP_EXPOSURE_ATTR_S.stAuto.u16StsWithWBGainStr",
								"ISP_EXPOSURE_ATTR_S.stAuto.u16HistRatioSlope",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8MaxHistOffset",
								"ISP_EXPOSURE_ATTR_S.stAuto.enAEMode",
								"ISP_EXPOSURE_ATTR_S.stAuto.u32GainThreshold",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAntiflicker.bEnable",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAntiflicker.enFrequency",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAntiflicker.enMode",
								"ISP_EXPOSURE_ATTR_S.stAuto.stSubflicker.bEnable",
								"ISP_EXPOSURE_ATTR_S.stAuto.stSubflicker.u8LumaDiff",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAEDelayAttr.u16BlackDelayFrame",
								"ISP_EXPOSURE_ATTR_S.stAuto.stAEDelayAttr.u16WhiteDelayFrame",
								"ISP_EXPOSURE_ATTR_S.stAuto.bManualExpValue",
								"ISP_EXPOSURE_ATTR_S.stAuto.u32ExpValue",
								"ISP_EXPOSURE_ATTR_S.stAuto.enFSWDRMode",
								"ISP_EXPOSURE_ATTR_S.stAuto.bWDRQuick",
								"ISP_EXPOSURE_ATTR_S.stAuto.u16ISOCalCoef",
								"ISP_EXPOSURE_ATTR_S.stAuto.bEnableFaceAE",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8FaceTargetLuma",
								"ISP_EXPOSURE_ATTR_S.stAuto.u8FaceWeight",
								"ISP_EXPOSURE_ATTR_S.stAuto.au32Reserve"
							]
						}
					]
				}
			},
			{
				"ID": "Smart Exposure Attr",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_SMART_EXPOSURE_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "SmartExposureAttr",
							"MEMBER": [
								"ISP_SMART_EXPOSURE_ATTR_S.bEnable",
								"ISP_SMART_EXPOSURE_ATTR_S.bIRMode",
								"ISP_SMART_EXPOSURE_ATTR_S.enSmartExpType",
								"ISP_SMART_EXPOSURE_ATTR_S.u8LumaTarget",
								"ISP_SMART_EXPOSURE_ATTR_S.u16ExpCoef",
								"ISP_SMART_EXPOSURE_ATTR_S.u16ExpCoefMax",
								"ISP_SMART_EXPOSURE_ATTR_S.u16ExpCoefMin",
								"ISP_SMART_EXPOSURE_ATTR_S.u8SmartInterval",
								"ISP_SMART_EXPOSURE_ATTR_S.u8SmartSpeed",
								"ISP_SMART_EXPOSURE_ATTR_S.u16SmartDelayNum",
								"ISP_SMART_EXPOSURE_ATTR_S.u8Weight",
								"ISP_SMART_EXPOSURE_ATTR_S.u8NarrowRatio"
							]
						}
					]
				}
			},
			{
				"ID": "Exposure Info",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_EXP_INFO_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "ExposureInfo",
							"MEMBER": [
								"ISP_EXP_INFO_S.u32ExpTime",
								"ISP_EXP_INFO_S.u32ShortExpTime",
								"ISP_EXP_INFO_S.u32MedianExpTime",
								"ISP_EXP_INFO_S.u32LongExpTime",
								"ISP_EXP_INFO_S.u32WDRExpRatio",
								"ISP_EXP_INFO_S.u32AGain",
								"ISP_EXP_INFO_S.u32DGain",
								"ISP_EXP_INFO_S.u32ISPDGain",
								"ISP_EXP_INFO_S.u32AGainSF",
								"ISP_EXP_INFO_S.u32DGainSF",
								"ISP_EXP_INFO_S.u32ISPDGainSF",
								"ISP_EXP_INFO_S.u32Exposure",
								"ISP_EXP_INFO_S.bExposureIsMAX",
								"ISP_EXP_INFO_S.s16HistError",
								"ISP_EXP_INFO_S.au32AE_Hist256Value",
								"ISP_EXP_INFO_S.u8AveLum",
								"ISP_EXP_INFO_S.u32LinesPer500ms",
								"ISP_EXP_INFO_S.u32PirisFNO",
								"ISP_EXP_INFO_S.u32Fps",
								"ISP_EXP_INFO_S.bGainSepStatus"
							]
						},
						{
							"TITLE": "ExposureInfo",
							"MEMBER": [
								"ISP_EXP_INFO_S.u32ISO",
								"ISP_EXP_INFO_S.u32ISOSF",
								"ISP_EXP_INFO_S.u32ISOCalibrate",
								"ISP_EXP_INFO_S.u32RefExpRatio",
								"ISP_EXP_INFO_S.u32FirstStableTime",
								"ISP_EXP_INFO_S.stAERoute.u32TotalNum",
								"ISP_EXP_INFO_S.stAERoute.astRouteNode",
								"ISP_EXP_INFO_S.stAERouteEx.u32TotalNum",
								"ISP_EXP_INFO_S.stAERouteEx.astRouteExNode",
								"ISP_EXP_INFO_S.stAERouteSF.u32TotalNum",
								"ISP_EXP_INFO_S.stAERouteSF.astRouteNode",
								"ISP_EXP_INFO_S.stAERouteSFEx.u32TotalNum",
								"ISP_EXP_INFO_S.stAERouteSFEx.astRouteExNode",
								"ISP_EXP_INFO_S.u8WDRShortAveLuma",
								"ISP_EXP_INFO_S.u8LEFrameAvgLuma",
								"ISP_EXP_INFO_S.u8SEFrameAvgLuma",
								"ISP_EXP_INFO_S.fLightValue"
							]
						}
					]
				}
			},
			{
				"ID": "Focus Attr",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_FOCUS_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "Focus Attr",
							"MEMBER": [
								"ISP_FOCUS_ATTR_S.bEnable",
								"ISP_FOCUS_ATTR_S.enOpType",
								"ISP_FOCUS_ATTR_S.u8RunInterval",
								"ISP_FOCUS_ATTR_S.bRealTimeFocus",
								"ISP_FOCUS_ATTR_S.bChasingFocus",
								"ISP_FOCUS_ATTR_S.bReFocus",
								"ISP_FOCUS_ATTR_S.bMixHlc",
								"ISP_FOCUS_ATTR_S.u8DebugMode",
								"ISP_FOCUS_ATTR_S.u8RtFocusStableFrm",
								"ISP_FOCUS_ATTR_S.u16RtMaxDiffFvRatio",
								"ISP_FOCUS_ATTR_S.u16MaxDiffFvRatio",
								"ISP_FOCUS_ATTR_S.u16MaxDiffLumaRatio",
								"ISP_FOCUS_ATTR_S.u16DetectDiffRatio",
								"ISP_FOCUS_ATTR_S.u16SearchDiffRatio",
								"ISP_FOCUS_ATTR_S.u16LocalDiffRatio",
								"ISP_FOCUS_ATTR_S.u8InitStep",
								"ISP_FOCUS_ATTR_S.u8FindStep",
								"ISP_FOCUS_ATTR_S.u8LocateStep",
								"ISP_FOCUS_ATTR_S.enInitDir",
								"ISP_FOCUS_ATTR_S.u16MaxRotateCnt",
								"ISP_FOCUS_ATTR_S.enChasingFocusMode"
							]
						},
						{
							"TITLE": "Manual Attr",
							"MEMBER": [
								"ISP_FOCUS_ATTR_S.stManual.enOpType",
								"ISP_FOCUS_ATTR_S.stManual.enManualDir",
								"ISP_FOCUS_ATTR_S.stManual.u16ManualStep",
								"ISP_FOCUS_ATTR_S.stManual.u16ManualPos"
							]
						}
					]
				}
			},
			{
				"ID": "Statistics Config",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"ISP_STATISTICS_CFG_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "AE Config",
							"MEMBER": [
								"ISP_STATISTICS_CFG_S.stAECfg.bHisStatisticsEnable",
								"ISP_STATISTICS_CFG_S.stAECfg.stCrop[0].bEnable",
								"ISP_STATISTICS_CFG_S.stAECfg.stCrop[0].u16X",
								"ISP_STATISTICS_CFG_S.stAECfg.stCrop[0].u16Y",
								"ISP_STATISTICS_CFG_S.stAECfg.stCrop[0].u16W",
								"ISP_STATISTICS_CFG_S.stAECfg.stCrop[0].u16H",
								"ISP_STATISTICS_CFG_S.stAECfg.u8StatisticsShiftBits",
								"ISP_STATISTICS_CFG_S.stAECfg.u16RGain",
								"ISP_STATISTICS_CFG_S.stAECfg.u16GGain",
								"ISP_STATISTICS_CFG_S.stAECfg.u16BGain",
								"ISP_STATISTICS_CFG_S.stAECfg.au8Weight"
							]
						},
						{
							"TITLE": "AF Config",
							"MEMBER": [
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.bEnable",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u16Hwnd",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u16Vwnd",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stCrop.bEnable",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stCrop.u16X",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stCrop.u16Y",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stCrop.u16W",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stCrop.u16H",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stRawCfg.PreGammaEn",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stRawCfg.PreGammaTable",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.stPreFltCfg.PreFltEn",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8HFltShift",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u16HighLumaTh",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.s8HVFltLpCoeff",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stHParam_FIR0.s8HFltHpCoeff",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stHParam_FIR1.s8HFltHpCoeff",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stVParam_FIR.s8VFltHpCoeff",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8ThLow",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8ThHigh",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8GainLow",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8GainHigh",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8SlopLow",
								"ISP_STATISTICS_CFG_S.stFocusCfg.stConfig.u8SlopHigh"
							]
						},
						{
							"TITLE": "AWB Config",
							"MEMBER": [
								"ISP_STATISTICS_CFG_S.stWBCfg.u16BlackLevel",
								"ISP_STATISTICS_CFG_S.stWBCfg.u16WhiteLevel",
								"ISP_STATISTICS_CFG_S.stWBCfg.stCrop.bEnable",
								"ISP_STATISTICS_CFG_S.stWBCfg.stCrop.u16X",
								"ISP_STATISTICS_CFG_S.stWBCfg.stCrop.u16Y",
								"ISP_STATISTICS_CFG_S.stWBCfg.stCrop.u16W",
								"ISP_STATISTICS_CFG_S.stWBCfg.stCrop.u16H"
							]
						}
					]
				}
			},
			{
				"ID": "VPSS Adjustment",
				"READY": True,
				"TYPE": "REG_API_MPI",
				"CONTENTS": {
					"CONTENT": [
						"VPSS_ADJUSTMENT_ATTR_S"
					]
				},
				"LAYOUTS": {
					"LAYOUT": [
						{
							"TITLE": "VPSS Adjustment",
							"MEMBER": [
								"VPSS_ADJUSTMENT_ATTR_S.brightness",
								"VPSS_ADJUSTMENT_ATTR_S.contrast",
								"VPSS_ADJUSTMENT_ATTR_S.saturation",
								"VPSS_ADJUSTMENT_ATTR_S.hue"
							]
						}
					]
				}
			},
		]
	}
}
