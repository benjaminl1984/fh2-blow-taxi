/* Car IDs (Data_Car.ID) per entry of ts_cars, matched against the game's own car names (fh2_auto_namen_final.json).
 * tools/gen_cars.py writes the exact table straight from the game database. 0 = not known: the mod uses 90000 + index. */
#include <stddef.h>
#include "cars.h"

const int ts_car_ids[] = {
    368, /* ACU_IntegraR_01 */
    422, /* ACU_RSXTypeS_02 */
    1393, /* ALF_155_92 */
    1549, /* ALF_33Stradale_68 */
    2038, /* ALF_4C_14 */
    1032, /* ALF_8C_08 */
    0, /* ALF_BreraTi_09 */
    2161, /* ALF_GiuliaTZ2_65 */
    0, /* ALF_Giulietta_11 */
    0, /* ALF_Spider_86 */
    1267, /* AMC_JavelinAMX_71 */
    1572, /* AMC_Rebel_70 */
    1651, /* ARI_Atom_13 */
    2393, /* ARM_GurkhaFF_14 */
    1105, /* AST_DB5Vantage_64 */
    0, /* AST_DBR1_58 */
    0, /* AST_DBSTF_08 */
    1181, /* AST_One77_10 */
    2181, /* AST_V12VantageS_14 */
    2378, /* AST_V12Zagato_12 */
    1636, /* AST_Vanquish_13 */
    0, /* AUD_R8PlusTF_13 */
    2010, /* AUD_R8Plus_13 */
    1370, /* AUD_RS2_95 */
    1216, /* AUD_RS3_11 */
    1607, /* AUD_RS4Avant_13 */
    2178, /* AUD_RS4_01 */
    419, /* AUD_RS4_06 */
    1417, /* AUD_RS5_11 */
    0, /* AUD_RS6_15 */
    0, /* AUD_RS7TF_13 */
    2179, /* AUD_S1_15 */
    428, /* AUD_S4_04 */
    0, /* AUD_S4_13 */
    633, /* AUD_SportQuattro_83 */
    0, /* AUD_TTRS_10 */
    2182, /* AUD_TTS_15 */
    2041, /* BEN_ContinentalGTS_13 */
    0, /* BMW_1M_11 */
    1269, /* BMW_2002Turbo_73 */
    0, /* BMW_850CSi_96 */
    382, /* BMW_E36M3_97 */
    1040, /* BMW_M1_81 */
    2156, /* BMW_M2_15 */
    642, /* BMW_M3E30_91 */
    1011, /* BMW_M3E92_08 */
    2154, /* BMW_M4_14 */
    1368, /* BMW_M5E28_88 */
    0, /* BMW_M5TF_12 */
    1388, /* BMW_M5_12 */
    1418, /* BMW_M5_95 */
    2018, /* BMW_M6_13 */
    1350, /* BMW_X5M_11 */
    1218, /* BMW_Z4_11 */
    1494, /* BOW_NemesisEXR_12 */
    1219, /* BUG_EB110SS_92 */
    1328, /* BUG_VeyronSS_11 */
    0, /* BUI_GSX_70 */
    417, /* BUI_RegalGNX_87 */
    1626, /* CAD_Escalade_12 */
    1652, /* CAT_R500_13 */
    0, /* CHE_7_SST_13 */
    1459, /* CHE_BelAir_57 */
    1033, /* CHE_CamaroIROCZ_90 */
    289, /* CHE_CamaroSS_69 */
    2183, /* CHE_CamaroZ28_15 */
    1330, /* CHE_CamaroZ28_70 */
    1064, /* CHE_CamaroZ28_79 */
    0, /* CHE_CamaroZL1_12 */
    299, /* CHE_Chevelle_70 */
    0, /* CHE_CorvetteGSFF_63 */
    0, /* CHE_CorvetteStingray_14 */
    312, /* CHE_CorvetteStingray_67 */
    2177, /* CHE_CorvetteZ06_15 */
    1069, /* CHE_CorvetteZR1_09 */
    315, /* CHE_CorvetteZR1_70 */
    2006, /* CHE_CorvetteZR1_95 */
    1564, /* CHE_Corvette_53 */
    1093, /* CHE_Corvette_60 */
    1300, /* CHE_ImpalaSS_64 */
    1575, /* CHE_MonteCarlo_88 */
    2134, /* CHE_SS_14 */
    1277, /* CHR_Cuda426_71 */
    1331, /* CHR_GTX_71 */
    0, /* DOD_Challenger392_12 */
    0, /* DOD_Challenger392_H2_12 */
    0, /* DOD_ChallengerFast7_15 */
    639, /* DOD_ChallengerHemi_70 */
    0, /* DOD_ChargerDaytonaFF_69 */
    1063, /* DOD_ChargerDaytona_69 */
    0, /* DOD_ChargerFF_68 */
    0, /* DOD_ChargerFast7_15 */
    2280, /* DOD_ChargerFast7_70 */
    513, /* DOD_ChargerRT_69 */
    2152, /* DOD_ChargerSRT8_12 */
    1332, /* DOD_Dart_68 */
    2144, /* DOD_RamRunner_13 */
    0, /* DOD_ViperGTSACR_99 */
    2105, /* DON_D8GTO_13 */
    1578, /* FER_250GTLusso_63 */
    249, /* FER_250GTO_64 */
    0, /* FER_250GT_60 */
    1154, /* FER_250TestaRossa_57 */
    252, /* FER_330P4_67 */
    253, /* FER_355Berlinetta_94 */
    297, /* FER_360Challenge_03 */
    2184, /* FER_458Speciale_15 */
    0, /* FER_500TR_54 */
    257, /* FER_575_02 */
    1062, /* FER_California_09 */
    326, /* FER_Dino246_69 */
    333, /* FER_Enzo_02 */
    1570, /* FER_F12_13 */
    0, /* FER_F142TF_10 */
    0, /* FER_F142_10 */
    340, /* FER_F40_87 */
    1022, /* FER_F430Scuderia_07 */
    342, /* FER_F50_95 */
    358, /* FER_GTO_84 */
    2034, /* FER_LaFerrari_13 */
    1124, /* FIA_131AbarthStradale_80 */
    1115, /* FIA_500AbarthSS_10 */
    2017, /* FIA_595SS_68 */
    1555, /* FIA_8VSupersonic_53 */
    1666, /* FIA_AbarthPuntoSS_13 */
    0, /* FIA_PuntoEvoSport_10 */
    2187, /* FOR_Bronco_75 */
    1529, /* FOR_Capri_74 */
    2389, /* FOR_EscortRS1600FF_70 */
    1302, /* FOR_EscortRS1800_77 */
    1272, /* FOR_EscortRSCosworth_92 */
    1581, /* FOR_F100_56 */
    2011, /* FOR_FiestaST_14 */
    0, /* FOR_FiestaST_H2_14 */
    1082, /* FOR_Fiesta_09 */
    2158, /* FOR_Fiesta_81 */
    2019, /* FOR_FocusRS_03 */
    1086, /* FOR_FocusRS_09 */
    1399, /* FOR_FocusST_12 */
    355, /* FOR_GT40_66 */
    348, /* FOR_GT_05 */
    0, /* FOR_Ka_11 */
    1668, /* FOR_MustangBoss302_69 */
    405, /* FOR_MustangCobraR_00 */
    1654, /* FOR_MustangGT500_13 */
    0, /* FOR_MustangGT_15 */
    1066, /* FOR_MustangKingCobra_78 */
    1041, /* FOR_MustangSVTCobraR_93 */
    1108, /* FOR_RS200Evolution_87 */
    1293, /* FOR_RS500_87 */
    2145, /* FOR_RangerT6_14 */
    2408, /* FOR_SVTRaptorCheetos_11 */
    1460, /* FOR_SVTRaptor_12 */
    0, /* FOR_ShelbyRaptor_13 */
    1477, /* FOR_TransitSSV_11 */
    631, /* FOR_Transit_11 */
    1532, /* HEN_VenomGT_12 */
    0, /* HON_CRXMugen_84 */
    320, /* HON_CRXsi_91 */
    302, /* HON_CivicR_04 */
    1650, /* HON_CivicSi_86 */
    1273, /* HON_CivicTypeR_97 */
    0, /* HON_NSXRTF_05 */
    412, /* HON_NSXR_92 */
    2005, /* HON_S2000CR_09 */
    0, /* HON_S2000FF_01 */
    1345, /* HUM_H1Alpha_06 */
    1569, /* HYU_GenesisCoupe_13 */
    0, /* HYU_Veloster_12 */
    1301, /* JAG_DType_56 */
    336, /* JAG_Etype_61 */
    2162, /* JAG_FTypeCoupe_15 */
    2185, /* JAG_XFRS_15 */
    489, /* JAG_XJ220_93 */
    1485, /* JAG_XK120_54 */
    0, /* JAG_XKRS_12 */
    2108, /* JEE_Cherokee_14 */
    2206, /* JEE_Wagoneer_91 */
    2049, /* JEE_WillysMB_45 */
    0, /* JEE_WranglerFast7_13 */
    1522, /* JEE_Wrangler_12 */
    0, /* KIA_Ceed_11 */
    1397, /* KOE_Agera_11 */
    1653, /* KTM_XBow_13 */
    316, /* LAM_Countach_88 */
    325, /* LAM_DiabloSV_97 */
    1322, /* LAM_GallardoLP570_11 */
    0, /* LAM_HuracanTF_15 */
    2164, /* LAM_Huracan_15 */
    1584, /* LAM_Jalpa_88 */
    2176, /* LAM_LM002_86 */
    1173, /* LAM_LP6704SV_10 */
    1398, /* LAM_LP7004_12 */
    637, /* LAM_MiuraP400_67 */
    1625, /* LAM_Urus_12 */
    2042, /* LAM_Veneno_13 */
    1295, /* LAN_037Stradale_82 */
    1661, /* LAN_DeltaS4_86 */
    323, /* LAN_Delta_92 */
    1585, /* LAN_Fulvia_68 */
    458, /* LAN_Stratos_74 */
    1535, /* LEX_GS350_13 */
    1260, /* LEX_LFA_10 */
    2175, /* LEX_RCF_15 */
    2146, /* LOC_RallyFighter_14 */
    1187, /* LOT_2Eleven_09 */
    291, /* LOT_Carlton_89 */
    1486, /* LOT_Cortina_66 */
    1558, /* LOT_Eleven_56 */
    335, /* LOT_Esprit_02 */
    1523, /* LOT_ExigeS_12 */
    2135, /* LR_Defender_97 */
    2110, /* LR_RangeRover_14 */
    2165, /* Lot_EvoraS_11 */
    1462, /* MAS_300S_57 */
    0, /* MAS_GhibliFast7_14 */
    1304, /* MAS_GranTurismoS_10 */
    391, /* MAS_MC12_04 */
    1524, /* MAS_Tipo61_60 */
    1587, /* MAZ_Cosmo_72 */
    2171, /* MAZ_MX5_05 */
    2004, /* MAZ_MX5_13 */
    2267, /* MAZ_MX5_16 */
    1221, /* MAZ_Mazdaspeed3_10 */
    0, /* MAZ_Miata_10 */
    2255, /* MAZ_Miata_90 */
    1110, /* MAZ_Miata_94 */
    424, /* MAZ_RX7_97 */
    1426, /* MAZ_RX8R3_11 */
    2189, /* MCL_650S_15 */
    338, /* MCL_F1GT_97 */
    1314, /* MCL_F1_93 */
    2061, /* MCL_MP412C_11 */
    0, /* MCL_P1TF_13 */
    1667, /* MCL_P1_13 */
    1296, /* MER_190E_90 */
    1559, /* MER_300SL_54 */
    1089, /* MER_A200Turbo_09 */
    1658, /* MER_A45AMG_13 */
    0, /* MER_A45AMG_H2_13 */
    286, /* MER_C32AMG_04 */
    1500, /* MER_C63AMG_12 */
    2021, /* MER_E63AMG_13 */
    1627, /* MER_G65AMG_13 */
    1090, /* MER_SL65AMG_09 */
    1525, /* MER_SLK55AMG_12 */
    447, /* MER_SLR_05 */
    1202, /* MER_SLSAMG_11 */
    2147, /* MG_Metro6R4_86 */
    1662, /* MIN_CooperS_65 */
    2003, /* MIN_JCWGP_13 */
    2148, /* MIN_XRaidCountryman_13 */
    0, /* MIT_EclipseFF_95 */
    1381, /* MIT_GalantVR4_92 */
    375, /* MIT_LancerEvoVIGSR_99 */
    378, /* MIT_LancerEvoVIIIMR_04 */
    1009, /* MIT_LancerEvoXGSR_08 */
    1613, /* MRC_Coupe_49 */
    1282, /* NIS_240SX_94 */
    1103, /* NIS_370Z_10 */
    0, /* NIS_510_70 */
    343, /* NIS_Fairlady432Z_69 */
    0, /* NIS_FairladyZFF_02 */
    0, /* NIS_FairladyZTF_03 */
    0, /* NIS_FairladyZvSTwinTurbo_94 */
    2261, /* NIS_GShock_370Z_10 */
    2002, /* NIS_GTR_12 */
    2213, /* NIS_IDxNISMO_15 */
    2466, /* NIS_JukePringles_14 */
    2136, /* NIS_Juke_14 */
    440, /* NIS_SilviaK_92 */
    441, /* NIS_SilviaSpecR_00 */
    1042, /* NIS_Skyline2000GTR_71 */
    0, /* NIS_SkylineFF_99 */
    445, /* NIS_SkylineGTRVSpecII_02 */
    444, /* NIS_SkylineGTR_93 */
    1253, /* NOB_M600_10 */
    1336, /* OLD_442_69 */
    1427, /* PAG_Huayra_12 */
    1369, /* PAG_ZondaCinque_09 */
    414, /* PG_BUS_14 */
    1674, /* PG_BoxTruck_14 */
    0, /* PLY_CudaFast7_70 */
    0, /* PLY_RoadRunnerFast7_70 */
    1276, /* PON_FirebirdTransAm_77 */
    1309, /* PON_GTOJudge_69 */
    1045, /* PON_TransAmGTA_87 */
    1005, /* PON_TransAm_73 */
    1539, /* POR_911GT2_12 */
    2297, /* POR_911GT3RS_12 */
    2289, /* POR_911TurboS_14 */
    265, /* POR_911Turbo_82 */
    0, /* POR_914_70 */
    2290, /* POR_918Spyder_14 */
    268, /* POR_944Turbo_89 */
    269, /* POR_959_87 */
    292, /* POR_CarreraGT_03 */
    1542, /* POR_Cayenne_12 */
    2293, /* POR_CaymanGTS_15 */
    2295, /* POR_MecanTurbo_15 */
    634, /* REN_5Turbo_80 */
    1536, /* REN_AlpineA110_73 */
    2022, /* REN_ClioRS_13 */
    2149, /* REN_ClioWilliams_93 */
    0, /* REN_Clio_03 */
    1204, /* REN_MeganeRS250_10 */
    1515, /* RUF_CTR2_95 */
    0, /* RUF_Rt12S_11 */
    0, /* RUF_Yellowbird_87 */
    306, /* SHE_Cobra427_65 */
    1155, /* SHE_CobraDaytona_65 */
    2140, /* SUB_BRAT_81 */
    1655, /* SUB_BRZ_13 */
    363, /* SUB_Impreza22b_98 */
    379, /* SUB_LegacyB4GT_05 */
    1382, /* SUB_LegacyRS_90 */
    2168, /* SUB_WRXSTI_15 */
    365, /* SUB_WRXSTi_05 */
    1060, /* SUB_WRXSTi_08 */
    1323, /* SUB_WRXSTi_11 */
    2101, /* TES_ModelS_14 */
    0, /* TOY_2000GT_69 */
    1592, /* TOY_CelicaGT_74 */
    1034, /* TOY_CelicaST205_94 */
    2007, /* TOY_GT86_13 */
    0, /* TOY_MR2GT_95 */
    455, /* TOY_Sprinter_85 */
    0, /* TOY_SupraFF_95 */
    0, /* TOY_SupraFast7_98 */
    461, /* TOY_SupraRZ_98 */
    1047, /* TOY_YarisS_08 */
    433, /* TVR_Sagaris_05 */
    2045, /* ULT_GTR720_12 */
    1490, /* VAU_Astra_12 */
    0, /* VAU_CorsaVXR_09 */
    0, /* VIP_ViperTF_13 */
    1562, /* VIP_Viper_13 */
    2259, /* VOL_S60Polestar_15 */
    0, /* VW_Baja_70 */
    0, /* VW_Beetle_66 */
    0, /* VW_BoraVR6_03 */
    0, /* VW_Corrado_95 */
    0, /* VW_Fox_11 */
    0, /* VW_GTIVR6_98 */
    2257, /* VW_GlobalRallyCross_Bug_15 */
    353, /* VW_GolfGTi16vMk2_92 */
    0, /* VW_GolfR32_03 */
    0, /* VW_GolfR_10 */
    1107, /* VW_RabbitGTI_84 */
    0, /* VW_Scirocco16v_88 */
    0, /* VW_SciroccoR_11 */
    0, /* VW_SciroccoS_81 */
    2151, /* VW_Type2_63 */
};

/* the name to show: an entry of ts_car_names (-1 = make and model from ts_cars) */
const short ts_car_name_of[] = {
    52, /* ACU_IntegraR_01 */
    69, /* ACU_RSXTypeS_02 */
    261, /* ALF_155_92 */
    329, /* ALF_33Stradale_68 */
    419, /* ALF_4C_14 */
    125, /* ALF_8C_08 */
    -1, /* ALF_BreraTi_09 */
    493, /* ALF_GiuliaTZ2_65 */
    -1, /* ALF_Giulietta_11 */
    -1, /* ALF_Spider_86 */
    194, /* AMC_JavelinAMX_71 */
    344, /* AMC_Rebel_70 */
    379, /* ARI_Atom_13 */
    617, /* ARM_GurkhaFF_14 */
    155, /* AST_DB5Vantage_64 */
    -1, /* AST_DBR1_58 */
    144, /* AST_DBSTF_08 */
    172, /* AST_One77_10 */
    507, /* AST_V12VantageS_14 */
    614, /* AST_V12Zagato_12 */
    377, /* AST_Vanquish_13 */
    -1, /* AUD_R8PlusTF_13 */
    404, /* AUD_R8Plus_13 */
    249, /* AUD_RS2_95 */
    181, /* AUD_RS3_11 */
    367, /* AUD_RS4Avant_13 */
    505, /* AUD_RS4_01 */
    67, /* AUD_RS4_06 */
    270, /* AUD_RS5_11 */
    -1, /* AUD_RS6_15 */
    403, /* AUD_RS7TF_13 */
    506, /* AUD_S1_15 */
    74, /* AUD_S4_04 */
    -1, /* AUD_S4_13 */
    109, /* AUD_SportQuattro_83 */
    -1, /* AUD_TTRS_10 */
    508, /* AUD_TTS_15 */
    421, /* BEN_ContinentalGTS_13 */
    -1, /* BMW_1M_11 */
    196, /* BMW_2002Turbo_73 */
    -1, /* BMW_850CSi_96 */
    57, /* BMW_E36M3_97 */
    128, /* BMW_M1_81 */
    490, /* BMW_M2_15 */
    115, /* BMW_M3E30_91 */
    120, /* BMW_M3E92_08 */
    489, /* BMW_M4_14 */
    247, /* BMW_M5E28_88 */
    258, /* BMW_M5TF_12 */
    258, /* BMW_M5_12 */
    271, /* BMW_M5_95 */
    409, /* BMW_M6_13 */
    241, /* BMW_X5M_11 */
    182, /* BMW_Z4_11 */
    298, /* BOW_NemesisEXR_12 */
    183, /* BUG_EB110SS_92 */
    231, /* BUG_VeyronSS_11 */
    -1, /* BUI_GSX_70 */
    66, /* BUI_RegalGNX_87 */
    375, /* CAD_Escalade_12 */
    380, /* CAT_R500_13 */
    -1, /* CHE_7_SST_13 */
    282, /* CHE_BelAir_57 */
    126, /* CHE_CamaroIROCZ_90 */
    14, /* CHE_CamaroSS_69 */
    509, /* CHE_CamaroZ28_15 */
    232, /* CHE_CamaroZ28_70 */
    139, /* CHE_CamaroZ28_79 */
    -1, /* CHE_CamaroZL1_12 */
    21, /* CHE_Chevelle_70 */
    -1, /* CHE_CorvetteGSFF_63 */
    -1, /* CHE_CorvetteStingray_14 */
    24, /* CHE_CorvetteStingray_67 */
    504, /* CHE_CorvetteZ06_15 */
    142, /* CHE_CorvetteZR1_09 */
    26, /* CHE_CorvetteZR1_70 */
    401, /* CHE_CorvetteZR1_95 */
    339, /* CHE_Corvette_53 */
    149, /* CHE_Corvette_60 */
    216, /* CHE_ImpalaSS_64 */
    347, /* CHE_MonteCarlo_88 */
    473, /* CHE_SS_14 */
    202, /* CHR_Cuda426_71 */
    233, /* CHR_GTX_71 */
    -1, /* DOD_Challenger392_12 */
    -1, /* DOD_Challenger392_H2_12 */
    -1, /* DOD_ChallengerFast7_15 */
    113, /* DOD_ChallengerHemi_70 */
    138, /* DOD_ChargerDaytonaFF_69 */
    138, /* DOD_ChargerDaytona_69 */
    95, /* DOD_ChargerFF_68 */
    663, /* DOD_ChargerFast7_15 */
    569, /* DOD_ChargerFast7_70 */
    95, /* DOD_ChargerRT_69 */
    487, /* DOD_ChargerSRT8_12 */
    234, /* DOD_Dart_68 */
    480, /* DOD_RamRunner_13 */
    -1, /* DOD_ViperGTSACR_99 */
    453, /* DON_D8GTO_13 */
    348, /* FER_250GTLusso_63 */
    0, /* FER_250GTO_64 */
    -1, /* FER_250GT_60 */
    167, /* FER_250TestaRossa_57 */
    2, /* FER_330P4_67 */
    3, /* FER_355Berlinetta_94 */
    20, /* FER_360Challenge_03 */
    510, /* FER_458Speciale_15 */
    -1, /* FER_500TR_54 */
    5, /* FER_575_02 */
    137, /* FER_California_09 */
    32, /* FER_Dino246_69 */
    36, /* FER_Enzo_02 */
    342, /* FER_F12_13 */
    -1, /* FER_F142TF_10 */
    -1, /* FER_F142_10 */
    40, /* FER_F40_87 */
    122, /* FER_F430Scuderia_07 */
    41, /* FER_F50_95 */
    48, /* FER_GTO_84 */
    416, /* FER_LaFerrari_13 */
    162, /* FIA_131AbarthStradale_80 */
    160, /* FIA_500AbarthSS_10 */
    408, /* FIA_595SS_68 */
    332, /* FIA_8VSupersonic_53 */
    390, /* FIA_AbarthPuntoSS_13 */
    -1, /* FIA_PuntoEvoSport_10 */
    513, /* FOR_Bronco_75 */
    318, /* FOR_Capri_74 */
    616, /* FOR_EscortRS1600FF_70 */
    218, /* FOR_EscortRS1800_77 */
    198, /* FOR_EscortRSCosworth_92 */
    351, /* FOR_F100_56 */
    405, /* FOR_FiestaST_14 */
    405, /* FOR_FiestaST_H2_14 */
    145, /* FOR_Fiesta_09 */
    491, /* FOR_Fiesta_81 */
    410, /* FOR_FocusRS_03 */
    146, /* FOR_FocusRS_09 */
    267, /* FOR_FocusST_12 */
    46, /* FOR_GT40_66 */
    44, /* FOR_GT_05 */
    -1, /* FOR_Ka_11 */
    392, /* FOR_MustangBoss302_69 */
    61, /* FOR_MustangCobraR_00 */
    382, /* FOR_MustangGT500_13 */
    -1, /* FOR_MustangGT_15 */
    141, /* FOR_MustangKingCobra_78 */
    129, /* FOR_MustangSVTCobraR_93 */
    157, /* FOR_RS200Evolution_87 */
    210, /* FOR_RS500_87 */
    481, /* FOR_RangerT6_14 */
    625, /* FOR_SVTRaptorCheetos_11 */
    283, /* FOR_SVTRaptor_12 */
    -1, /* FOR_ShelbyRaptor_13 */
    288, /* FOR_TransitSSV_11 */
    108, /* FOR_Transit_11 */
    321, /* HEN_VenomGT_12 */
    -1, /* HON_CRXMugen_84 */
    28, /* HON_CRXsi_91 */
    22, /* HON_CivicR_04 */
    378, /* HON_CivicSi_86 */
    199, /* HON_CivicTypeR_97 */
    62, /* HON_NSXRTF_05 */
    63, /* HON_NSXR_92 */
    400, /* HON_S2000CR_09 */
    73, /* HON_S2000FF_01 */
    239, /* HUM_H1Alpha_06 */
    341, /* HYU_GenesisCoupe_13 */
    -1, /* HYU_Veloster_12 */
    217, /* JAG_DType_56 */
    38, /* JAG_Etype_61 */
    494, /* JAG_FTypeCoupe_15 */
    511, /* JAG_XFRS_15 */
    91, /* JAG_XJ220_93 */
    293, /* JAG_XK120_54 */
    -1, /* JAG_XKRS_12 */
    455, /* JEE_Cherokee_14 */
    523, /* JEE_Wagoneer_91 */
    426, /* JEE_WillysMB_45 */
    314, /* JEE_WranglerFast7_13 */
    314, /* JEE_Wrangler_12 */
    -1, /* KIA_Ceed_11 */
    265, /* KOE_Agera_11 */
    381, /* KTM_XBow_13 */
    27, /* LAM_Countach_88 */
    31, /* LAM_DiabloSV_97 */
    227, /* LAM_GallardoLP570_11 */
    496, /* LAM_HuracanTF_15 */
    496, /* LAM_Huracan_15 */
    353, /* LAM_Jalpa_88 */
    503, /* LAM_LM002_86 */
    170, /* LAM_LP6704SV_10 */
    266, /* LAM_LP7004_12 */
    112, /* LAM_MiuraP400_67 */
    374, /* LAM_Urus_12 */
    422, /* LAM_Veneno_13 */
    212, /* LAN_037Stradale_82 */
    385, /* LAN_DeltaS4_86 */
    29, /* LAN_Delta_92 */
    354, /* LAN_Fulvia_68 */
    84, /* LAN_Stratos_74 */
    324, /* LEX_GS350_13 */
    192, /* LEX_LFA_10 */
    502, /* LEX_RCF_15 */
    482, /* LOC_RallyFighter_14 */
    174, /* LOT_2Eleven_09 */
    15, /* LOT_Carlton_89 */
    294, /* LOT_Cortina_66 */
    334, /* LOT_Eleven_56 */
    37, /* LOT_Esprit_02 */
    315, /* LOT_ExigeS_12 */
    474, /* LR_Defender_97 */
    456, /* LR_RangeRover_14 */
    497, /* Lot_EvoraS_11 */
    284, /* MAS_300S_57 */
    427, /* MAS_GhibliFast7_14 */
    219, /* MAS_GranTurismoS_10 */
    59, /* MAS_MC12_04 */
    316, /* MAS_Tipo61_60 */
    355, /* MAZ_Cosmo_72 */
    501, /* MAZ_MX5_05 */
    399, /* MAZ_MX5_13 */
    561, /* MAZ_MX5_16 */
    184, /* MAZ_Mazdaspeed3_10 */
    -1, /* MAZ_Miata_10 */
    552, /* MAZ_Miata_90 */
    158, /* MAZ_Miata_94 */
    71, /* MAZ_RX7_97 */
    273, /* MAZ_RX8R3_11 */
    515, /* MCL_650S_15 */
    39, /* MCL_F1GT_97 */
    223, /* MCL_F1_93 */
    432, /* MCL_MP412C_11 */
    391, /* MCL_P1TF_13 */
    391, /* MCL_P1_13 */
    213, /* MER_190E_90 */
    335, /* MER_300SL_54 */
    147, /* MER_A200Turbo_09 */
    384, /* MER_A45AMG_13 */
    384, /* MER_A45AMG_H2_13 */
    12, /* MER_C32AMG_04 */
    301, /* MER_C63AMG_12 */
    411, /* MER_E63AMG_13 */
    376, /* MER_G65AMG_13 */
    148, /* MER_SL65AMG_09 */
    317, /* MER_SLK55AMG_12 */
    82, /* MER_SLR_05 */
    178, /* MER_SLSAMG_11 */
    483, /* MG_Metro6R4_86 */
    386, /* MIN_CooperS_65 */
    398, /* MIN_JCWGP_13 */
    484, /* MIN_XRaidCountryman_13 */
    33, /* MIT_EclipseFF_95 */
    254, /* MIT_GalantVR4_92 */
    54, /* MIT_LancerEvoVIGSR_99 */
    55, /* MIT_LancerEvoVIIIMR_04 */
    119, /* MIT_LancerEvoXGSR_08 */
    368, /* MRC_Coupe_49 */
    206, /* NIS_240SX_94 */
    153, /* NIS_370Z_10 */
    -1, /* NIS_510_70 */
    42, /* NIS_Fairlady432Z_69 */
    43, /* NIS_FairladyZFF_02 */
    43, /* NIS_FairladyZTF_03 */
    -1, /* NIS_FairladyZvSTwinTurbo_94 */
    556, /* NIS_GShock_370Z_10 */
    397, /* NIS_GTR_12 */
    525, /* NIS_IDxNISMO_15 */
    661, /* NIS_JukePringles_14 */
    475, /* NIS_Juke_14 */
    78, /* NIS_SilviaK_92 */
    79, /* NIS_SilviaSpecR_00 */
    130, /* NIS_Skyline2000GTR_71 */
    131, /* NIS_SkylineFF_99 */
    81, /* NIS_SkylineGTRVSpecII_02 */
    80, /* NIS_SkylineGTR_93 */
    189, /* NOB_M600_10 */
    236, /* OLD_442_69 */
    274, /* PAG_Huayra_12 */
    248, /* PAG_ZondaCinque_09 */
    64, /* PG_BUS_14 */
    396, /* PG_BoxTruck_14 */
    202, /* PLY_CudaFast7_70 */
    -1, /* PLY_RoadRunnerFast7_70 */
    201, /* PON_FirebirdTransAm_77 */
    222, /* PON_GTOJudge_69 */
    132, /* PON_TransAmGTA_87 */
    116, /* PON_TransAm_73 */
    327, /* POR_911GT2_12 */
    576, /* POR_911GT3RS_12 */
    572, /* POR_911TurboS_14 */
    9, /* POR_911Turbo_82 */
    -1, /* POR_914_70 */
    573, /* POR_918Spyder_14 */
    10, /* POR_944Turbo_89 */
    11, /* POR_959_87 */
    16, /* POR_CarreraGT_03 */
    328, /* POR_Cayenne_12 */
    574, /* POR_CaymanGTS_15 */
    575, /* POR_MecanTurbo_15 */
    110, /* REN_5Turbo_80 */
    325, /* REN_AlpineA110_73 */
    412, /* REN_ClioRS_13 */
    485, /* REN_ClioWilliams_93 */
    -1, /* REN_Clio_03 */
    179, /* REN_MeganeRS250_10 */
    310, /* RUF_CTR2_95 */
    -1, /* RUF_Rt12S_11 */
    -1, /* RUF_Yellowbird_87 */
    23, /* SHE_Cobra427_65 */
    168, /* SHE_CobraDaytona_65 */
    477, /* SUB_BRAT_81 */
    383, /* SUB_BRZ_13 */
    49, /* SUB_Impreza22b_98 */
    56, /* SUB_LegacyB4GT_05 */
    255, /* SUB_LegacyRS_90 */
    499, /* SUB_WRXSTI_15 */
    51, /* SUB_WRXSTi_05 */
    136, /* SUB_WRXSTi_08 */
    228, /* SUB_WRXSTi_11 */
    450, /* TES_ModelS_14 */
    -1, /* TOY_2000GT_69 */
    358, /* TOY_CelicaGT_74 */
    127, /* TOY_CelicaST205_94 */
    402, /* TOY_GT86_13 */
    -1, /* TOY_MR2GT_95 */
    83, /* TOY_Sprinter_85 */
    -1, /* TOY_SupraFF_95 */
    86, /* TOY_SupraFast7_98 */
    86, /* TOY_SupraRZ_98 */
    134, /* TOY_YarisS_08 */
    76, /* TVR_Sagaris_05 */
    424, /* ULT_GTR720_12 */
    297, /* VAU_Astra_12 */
    -1, /* VAU_CorsaVXR_09 */
    337, /* VIP_ViperTF_13 */
    337, /* VIP_Viper_13 */
    555, /* VOL_S60Polestar_15 */
    -1, /* VW_Baja_70 */
    -1, /* VW_Beetle_66 */
    -1, /* VW_BoraVR6_03 */
    -1, /* VW_Corrado_95 */
    -1, /* VW_Fox_11 */
    -1, /* VW_GTIVR6_98 */
    554, /* VW_GlobalRallyCross_Bug_15 */
    45, /* VW_GolfGTi16vMk2_92 */
    -1, /* VW_GolfR32_03 */
    -1, /* VW_GolfR_10 */
    156, /* VW_RabbitGTI_84 */
    -1, /* VW_Scirocco16v_88 */
    -1, /* VW_SciroccoR_11 */
    -1, /* VW_SciroccoS_81 */
    486, /* VW_Type2_63 */
};

/* every car name of Forza by its ID (the telemetry tool's table) */
const TsCarName ts_car_names[] = {
    {249, "1962 Ferrari 250 GTO"},
    {251, "1954 Mercedes-Benz 300 SL Coupé"},
    {252, "1967 Ferrari 330 P4"},
    {253, "1994 Ferrari F355 Berlinetta"},
    {255, "1991 Ferrari 512 TR"},
    {257, "2002 Ferrari 575M Maranello"},
    {260, "1973 Porsche 911 Carrera RS"},
    {261, "1995 Porsche 911 GT2"},
    {262, "2004 Porsche 911 GT3"},
    {265, "1982 Porsche 911 Turbo 3.3"},
    {268, "1989 Porsche 944 Turbo"},
    {269, "1987 Porsche 959"},
    {286, "2004 Mercedes-Benz C 32 AMG"},
    {287, "2002 Chevrolet Camaro 35th Anniversary SS"},
    {289, "1969 Chevrolet Camaro SS Coupe"},
    {291, "1990 Vauxhall Lotus Carlton"},
    {292, "2003 Porsche Carrera GT"},
    {294, "2002 Koenigsegg CC8S"},
    {295, "2003 Toyota Celica SS-I"},
    {296, "1998 TVR Cerbera Speed 12"},
    {297, "2003 Ferrari Challenge Stradale"},
    {299, "1970 Chevrolet Chevelle SS-454"},
    {302, "2004 Honda Civic Type-R"},
    {306, "1965 Shelby Cobra 427 S/C"},
    {312, "1967 Chevrolet Corvette Stingray 427"},
    {314, "2002 Chevrolet Corvette Z06"},
    {315, "1970 Chevrolet Corvette ZR-1"},
    {316, "1988 Lamborghini Countach LP5000 QV"},
    {320, "1991 Honda CR-X SIR"},
    {323, "1992 Lancia Delta HF Integrale EVO"},
    {324, "1999 Lamborghini Diablo GTR"},
    {325, "1997 Lamborghini Diablo SV"},
    {326, "1969 Ferrari Dino 246 GT"},
    {327, "1995 Mitsubishi Eclipse GSX"},
    {330, "1971 Lotus Elan Sprint"},
    {331, "2005 Lotus Elise 111S"},
    {333, "2002 Ferrari Enzo Ferrari"},
    {335, "2002 Lotus Esprit V8"},
    {336, "1961 Jaguar E-Type S1"},
    {338, "1997 McLaren F1 GT"},
    {340, "1987 Ferrari F40"},
    {342, "1995 Ferrari F50"},
    {343, "1969 Nissan Fairlady Z 432"},
    {344, "2003 Nissan Fairlady Z"},
    {348, "2005 Ford GT"},
    {353, "1992 Volkswagen Golf GTI 16V MK2"},
    {355, "1966 Ford GT40 MK II"},
    {357, "1997 Mitsubishi GTO"},
    {358, "1984 Ferrari GTO"},
    {363, "1998 Subaru Impreza 22B STI"},
    {364, "2004 Subaru Impreza WRX STi"},
    {365, "2005 Subaru Impreza WRX STI"},
    {368, "2001 Acura Integra Type-R"},
    {374, "2006 Mitsubishi Lancer Evolution IX MR"},
    {375, "1999 Mitsubishi Lancer Evolution VI GSR"},
    {378, "2004 Mitsubishi Lancer Evolution VIII MR"},
    {379, "2005 Subaru Legacy B4 2.0 GT"},
    {382, "1997 BMW M3"},
    {383, "2005 BMW M3"},
    {391, "2004 Maserati MC12"},
    {397, "2005 Vauxhall Monaro VXR"},
    {405, "2000 Ford SVT Cobra R"},
    {411, "2005 Honda NSX-R"},
    {412, "1992 Honda NSX-R"},
    {414, "2014 PG PG BUS"},
    {415, "2006 Audi #2 Audi Sport North America R8"},
    {417, "1987 Buick Regal GNX"},
    {419, "2006 Audi RS 4"},
    {420, "2003 Audi RS 6"},
    {422, "2002 Acura RSX Type-S"},
    {423, "1990 Mazda Savanna RX-7"},
    {424, "1997 Mazda RX-7"},
    {425, "2002 Mazda RX-7 Spirit R Type-A"},
    {427, "2003 Honda S2000"},
    {428, "2004 Audi S4"},
    {432, "2004 Saleen S7"},
    {433, "2005 TVR Sagaris"},
    {439, "1992 Nissan Silvia CLUB K's"},
    {440, "1994 Nissan Silvia K's"},
    {441, "2000 Nissan Silvia Spec-R"},
    {444, "1993 Nissan Skyline GT-R V-Spec"},
    {445, "2002 Nissan Skyline GT-R V-Spec II"},
    {447, "2005 Mercedes-Benz SLR"},
    {455, "1985 Toyota Sprinter Trueno GT Apex"},
    {458, "1974 Lancia Stratos HF Stradale"},
    {460, "1992 Toyota Supra 2.0 GT Twin Turbo"},
    {461, "1998 Toyota Supra RZ"},
    {462, "1998 Eagle Talon TSi Turbo"},
    {477, "2001 TVR Tuscan S"},
    {483, "1999 Dodge Viper GTS ACR"},
    {487, "2004 Vauxhall VX220 Turbo"},
    {489, "1993 Jaguar XJ220"},
    {496, "2004 Audi #5 Audi Sport Japan Team Goh R8"},
    {498, "2003 Bentley #7 Team Bentley Speed 8"},
    {505, "1999 BMW #15 BMW Motorsport V12 LMR"},
    {513, "1969 Dodge Charger R/T"},
    {524, "1998 Ferrari #12 Risi Competizione F333 SP"},
    {531, "1998 Porsche #26 Porsche AG 911 GT1-98"},
    {540, "1987 Porsche #17 Porsche 962C"},
    {550, "1993 #3 Peugeot Talbot Sport 905 EVO 1C"},
    {555, "1999 Toyota #3 Toyota Motorsports GT-ONE TS020"},
    {565, "2002 BMW M3-GTR"},
    {567, "1998 Nissan R390"},
    {568, "1998 Mercedes-Benz AMG Mercedes CLK GTR"},
    {569, "2005 Honda NSX-R GT"},
    {615, "2007 Peugeot 207 Super 2000"},
    {617, "2007 Ford Shelby GT500"},
    {625, "2007 Honda Civic Type-R"},
    {631, "2006 Ford Transit Diesel"},
    {633, "1983 Audi Sport quattro"},
    {634, "1980 Renault 5 Turbo"},
    {635, "2007 Renault Clio RS 197"},
    {637, "1967 Lamborghini Miura P400"},
    {639, "1970 Dodge Challenger R/T"},
    {641, "1998 Porsche 911 GT1 Strassenversion"},
    {642, "1991 BMW M3"},
    {1005, "1973 Pontiac Firebird Trans Am SD-455"},
    {1006, "2005 Ferrari FXX"},
    {1007, "2008 Koenigsegg CCGT"},
    {1009, "2008 Mitsubishi Lancer Evolution X GSR"},
    {1011, "2008 BMW M3"},
    {1020, "1996 Ferrari F50 GT"},
    {1022, "2007 Ferrari 430 Scuderia"},
    {1023, "1989 Ferrari F40 Competizione"},
    {1030, "2008 Porsche #7 Penske Racing RS Spyder Evo"},
    {1032, "2007 Alfa Romeo 8C Competizione"},
    {1033, "1990 Chevrolet Camaro IROC-Z"},
    {1034, "1994 Toyota Celica GT-Four ST205"},
    {1040, "1981 BMW M1"},
    {1041, "1993 Ford SVT Cobra R"},
    {1042, "1971 Nissan Skyline 2000GT-R"},
    {1043, "1997 Nissan Skyline GT-R V-Spec"},
    {1045, "1987 Pontiac Firebird Trans Am GTA"},
    {1046, "2008 Dodge Viper SRT10 ACR"},
    {1047, "2008 Toyota Yaris S"},
    {1059, "2008 BMW Z4 M Coupe"},
    {1060, "2008 Subaru Impreza WRX STI"},
    {1062, "2008 Ferrari California"},
    {1063, "1969 Dodge Charger Daytona HEMI"},
    {1064, "1979 Chevrolet Camaro Z28"},
    {1065, "2002 Pontiac Firebird Trans Am Ram Air"},
    {1066, "1978 Ford Mustang King Cobra"},
    {1069, "2009 Chevrolet Corvette ZR1"},
    {1071, "2009 Lexus IS F"},
    {1081, "2008 Aston Martin DBS"},
    {1082, "2009 Ford Fiesta Zetec S"},
    {1086, "2009 Ford Focus RS"},
    {1089, "2009 Mercedes-Benz A 200 Turbo Coupé"},
    {1090, "2009 Mercedes-Benz SL 65 AMG Black Series"},
    {1093, "1960 Chevrolet Corvette"},
    {1094, "2008 Volkswagen Touareg R50"},
    {1096, "1998 Ferrari #30 MOMO Doran Racing F333 SP"},
    {1098, "2009 MINI John Cooper Works"},
    {1103, "2010 Nissan 370Z"},
    {1104, "1970 Robby Gordon Datsun 510"},
    {1105, "1964 Aston Martin DB5"},
    {1107, "1984 Volkswagen Rabbit GTI"},
    {1108, "1985 Ford RS200 Evolution"},
    {1110, "1994 Mazda MX-5 Miata"},
    {1111, "2009 BMW #92 Rahal Letterman Racing M3 GT2"},
    {1115, "2010 Abarth 500 Esseesse"},
    {1117, "2010 Audi R8 Coupé 5.2 FSI quattro"},
    {1124, "1980 Abarth Fiat 131"},
    {1125, "2008 Lamborghini Reventón"},
    {1126, "2009 BMW M5"},
    {1131, "2009 Ferrari 458 Italia"},
    {1150, "1965 Alfa Romeo Giulia Sprint GTA Stradale"},
    {1154, "1957 Ferrari 250 Testa Rossa"},
    {1155, "1965 Shelby Cobra Daytona Coupe"},
    {1171, "2010 Ferrari 599XX"},
    {1173, "2010 Lamborghini Murciélago LP 670-4 SV"},
    {1175, "2010 Pagani Zonda R"},
    {1181, "2010 Aston Martin One-77"},
    {1184, "2009 Audi RS 6"},
    {1187, "2009 Lotus 2-Eleven"},
    {1190, "2010 Vauxhall Insignia VXR"},
    {1191, "2009 #9 Peugeot Sport Total 908"},
    {1197, "2010 Saleen S5S Raptor"},
    {1202, "2011 Mercedes-Benz SLS AMG"},
    {1204, "2010 Renault Megane RS 250"},
    {1215, "2000 PG NULL CAR"},
    {1216, "2011 Audi RS 3 Sportback"},
    {1218, "2011 BMW Z4 SDRIVE35IS"},
    {1219, "1992 Bugatti EB110 Super Sport"},
    {1221, "2010 Mazda Mazdaspeed 3"},
    {1245, "2010 Morgan Aero SuperSports"},
    {1246, "2010 Mosler MT900S"},
    {1247, "2011 Radical SR8 RX"},
    {1248, "2010 Rossion Q1"},
    {1253, "2010 Noble M600"},
    {1255, "2011 Cadillac CTS-V Coupe"},
    {1256, "2009 Jeep Grand Cherokee SRT8"},
    {1260, "2010 Lexus LFA"},
    {1264, "2010 Renault Clio RS"},
    {1267, "1971 AMC Javelin AMX"},
    {1268, "2002 BMW Z3 M Coupe"},
    {1269, "1973 BMW 2002 Turbo"},
    {1271, "1957 Ferrari 250 California"},
    {1272, "1992 Ford Escort RS Cosworth"},
    {1273, "1997 Honda Civic Type R"},
    {1275, "2006 Koenigsegg CCX"},
    {1276, "1977 Pontiac Firebird Trans Am"},
    {1277, "1971 Plymouth Cuda 426 HEMI"},
    {1278, "1973 Ford XB Falcon GT"},
    {1280, "1970 Mercury Cougar Eliminator"},
    {1281, "1955 Porsche 550 Spyder"},
    {1282, "1993 Nissan 240SX SE"},
    {1285, "1965 Pontiac GTO"},
    {1290, "1986 BMW M635CSi"},
    {1291, "1970 Chevrolet El Camino SS 454"},
    {1293, "1987 Ford Sierra Cosworth RS500"},
    {1294, "1991 GMC Syclone"},
    {1295, "1982 Lancia 037 Stradale"},
    {1296, "1990 Mercedes-Benz 190E 2.5-16 Evolution II"},
    {1297, "1988 Mitsubishi Starion ESI-R"},
    {1299, "1983 Volvo 242 Turbo Evolution"},
    {1300, "1964 Chevrolet Impala SS 409"},
    {1301, "1956 Jaguar D-Type"},
    {1302, "1977 Ford Escort RS1800"},
    {1304, "2010 Maserati Gran Turismo S"},
    {1306, "2005 Dodge SRT4 ACR"},
    {1307, "2009 Pontiac Solstice GXP"},
    {1309, "1969 Pontiac GTO Judge"},
    {1314, "1993 McLaren F1"},
    {1318, "1968 Ferrari 365 GTB/4"},
    {1319, "2010 Ferrari 599 GTO"},
    {1320, "1971 Ford Mustang Mach 1"},
    {1322, "2011 Lamborghini Gallardo LP570-4 Superleggera"},
    {1323, "2011 Subaru WRX STI"},
    {1326, "1977 Aston Martin V8 Vantage"},
    {1327, "2000 BMW Z8"},
    {1328, "2011 Bugatti Veyron Super Sport"},
    {1330, "1970 Chevrolet Camaro Z28"},
    {1331, "1971 Plymouth GTX 426 HEMI"},
    {1332, "1968 Dodge Dart HEMI Super Stock"},
    {1335, "1991 Mazda #55 Mazda 787B"},
    {1336, "1968 Oldsmobile Hurst/Olds 442"},
    {1337, "1969 Pontiac Firebird Trans Am"},
    {1338, "1968 Pontiac Firebird"},
    {1345, "2006 HUMMER H1 Alpha"},
    {1348, "2011 Peugeot 308 GTI"},
    {1350, "2011 BMW X5 M"},
    {1351, "1997 Lexus SC300"},
    {1352, "1970 Dodge Coronet Super Bee"},
    {1354, "1966 Chevrolet Nova SS"},
    {1355, "1965 Ford Mustang GT Coupe"},
    {1367, "2003 BMW M5"},
    {1368, "1988 BMW M5"},
    {1369, "2009 Pagani Zonda Cinque Roadster"},
    {1370, "1995 Audi RS 2 Avant"},
    {1372, "1931 Bentley 8-Liter"},
    {1376, "1999 Lotus Elise Series 1 Sport 190"},
    {1378, "1972 Mercedes-Benz 300 SEL 6.3"},
    {1379, "1996 Chevrolet Impala Super Sport"},
    {1381, "1992 Mitsubishi Galant VR-4"},
    {1382, "1990 Subaru Legacy RS"},
    {1385, "2011 BMW 1 Series M Coupe"},
    {1387, "1997 Volvo 850"},
    {1388, "2012 BMW M5"},
    {1389, "2011 Ferrari FF"},
    {1392, "2011 Lamborghini Sesto Elemento"},
    {1393, "1992 Alfa Romeo 155 Q4"},
    {1394, "1992 GMC Typhoon"},
    {1395, "1989 Toyota MR2 SC"},
    {1396, "2011 Holden HSV GTS"},
    {1397, "2011 Koenigsegg Agera"},
    {1398, "2012 Lamborghini Aventador LP700-4"},
    {1399, "2013 Ford Focus ST"},
    {1408, "2011 Holden #1 Toll Holden Racing Team Commodore VE"},
    {1412, "2011 Ford #5 Ford Performance Racing FG Falcon"},
    {1417, "2011 Audi RS5"},
    {1418, "1995 BMW M5"},
    {1420, "1967 Chevrolet Chevelle SS-396"},
    {1426, "2011 Mazda RX8R3"},
    {1427, "2012 Pagani Huayra"},
    {1429, "1969 Chevrolet Nova SS 396"},
    {1436, "2011 Audi #2 Audi Sport Team Joest R15++ TDI"},
    {1438, "2011 Chevrolet #4 Corvette Racing ZR1"},
    {1440, "2011 Ferrari #62 Risi Competizione F458 Italia"},
    {1445, "2011 #10 Peugeot Team Matmut 908"},
    {1451, "2012 Ascari KZ1R"},
    {1457, "1969 McLaren #4 McLaren Cars M8B"},
    {1459, "1957 Chevrolet Bel Air"},
    {1460, "2011 Ford F-150 SVT Raptor"},
    {1462, "1957 Maserati 300S"},
    {1463, "1977 AMC Pacer"},
    {1465, "1971 Ferrari #2 Ferrari Automobili 312 P"},
    {1474, "2012 Chrysler 300 SRT8"},
    {1477, "2011 Ford Transit SSV"},
    {1478, "1986 Audi #2 Audi Sport quattro S1"},
    {1480, "1985 Mazda RX-7 GSL-SE"},
    {1481, "1965 Austin-Healey 3000 MKIII"},
    {1482, "1973 AMC Gremlin"},
    {1485, "1954 Jaguar XK120"},
    {1486, "1966 Ford Lotus Cortina"},
    {1487, "1958 MGA Twin-Cam"},
    {1489, "1962 Triumph TR3B"},
    {1490, "2012 Vauxhall Astra"},
    {1494, "2012 Bowler Nemesis EXR"},
    {1498, "2011 McLaren #59 McLaren GT 12C GT3"},
    {1499, "2011 Mercedes-Benz #35 Black Falcon SLS AMG GT3"},
    {1500, "2012 Mercedes-Benz C 63 AMG"},
    {1501, "2012 Scion tC"},
    {1507, "1986 Alfa Romeo GTV-6"},
    {1508, "1959 BMW 507"},
    {1509, "1959 Cadillac Eldorado Biarritz Convertible"},
    {1510, "1995 Ford SVT Cobra R"},
    {1512, "1952 Hudson Hornet"},
    {1513, "1997 Maserati Ghibli Cup"},
    {1514, "1973 Mazda RX-3"},
    {1515, "1995 RUF CTR2"},
    {1517, "1992 Toyota Celica GT-Four RC ST185"},
    {1519, "1998 Aston Martin V8 Vantage V600"},
    {1521, "2013 BMW M Performance M3 Racing"},
    {1522, "2012 Jeep Wrangler Rubicon"},
    {1523, "2012 Lotus Exige S"},
    {1524, "1961 Maserati Tipo 61"},
    {1525, "2012 Mercedes-Benz SLK55AMG"},
    {1529, "1973 Ford Capri"},
    {1530, "1940 Ford De Luxe Coupe"},
    {1531, "1983 GMC Vandura G-1500"},
    {1532, "2012 Hennessey Venom GT"},
    {1533, "1977 Holden Torana A9X"},
    {1534, "1990 Jaguar XJ-S"},
    {1535, "2013 Lexus GS350 F Sport"},
    {1536, "1973 Renault Alpine A110 1600S"},
    {1537, "1974 Toyota Corolla SR5"},
    {1539, "2012 Porsche 911 GT2 RS"},
    {1542, "2012 Porsche Cayenne"},
    {1549, "1968 Alfa Romeo 33 Stradale"},
    {1550, "1960 Aston Martin DB4 GT Zagato"},
    {1553, "1966 Chaparral #66 Chaparral Cars 2E"},
    {1555, "1952 FIAT 8VSupersonic"},
    {1556, "1988 Jaguar #60 Castrol Jaguar Racing XJR-9"},
    {1558, "1956 Lotus Eleven"},
    {1559, "1955 Mercedes-Benz 300 SLR"},
    {1561, "1967 Volkswagen Karmann Ghia"},
    {1562, "2013 SRT Viper GTS"},
    {1563, "2011 Porsche #45 Flying Lizard 911 GT3 RSR"},
    {1564, "1953 Chevrolet Corvette"},
    {1568, "1974 Honda Civic RS"},
    {1569, "2013 Hyundai Genesis Coupe 3.8 Track"},
    {1570, "2012 Ferrari F12"},
    {1571, "1990 Alfa Romeo SZ Sprint Zagato"},
    {1572, "1970 AMC Rebel"},
    {1573, "1989 Audi #4 Audi 90 quattro IMSA GTO"},
    {1574, "1958 Austin-Healey Sprite MkI"},
    {1575, "1988 Chevrolet Monte Carlo"},
    {1578, "1962 Ferrari 250GTLusso"},
    {1579, "1975 FIAT X1/9"},
    {1580, "1973 Ford Escort RS1600"},
    {1581, "1956 Ford F100"},
    {1583, "2012 Lamborghini Aventador J"},
    {1584, "1988 Lamborghini Jalpa"},
    {1585, "1968 Lancia Fulvia"},
    {1587, "1972 Mazda Cosmo"},
    {1589, "1966 MGB GT"},
    {1591, "1984 Peugeot 205 Turbo 16"},
    {1592, "1974 Toyota Celica GT"},
    {1593, "1970 Triumph TR6 PI"},
    {1594, "1967 Volvo 123GT"},
    {1595, "1972 Volvo 1800E"},
    {1598, "2010 BMW M3 GTS"},
    {1599, "2012 Ferrari 599XX Evolution"},
    {1601, "2012 Lamborghini Gallardo LP570-4 Spyder Performante"},
    {1605, "2012 Shelby 1000"},
    {1606, "2013 SRT #91 SRT Motorsport GTS-R"},
    {1607, "2013 Audi RS 4 Avant"},
    {1613, "1949 Mercury Coupe"},
    {1614, "1971 Chevrolet Vega GT"},
    {1615, "1969 FIAT Dino 2.4 Coupe"},
    {1616, "1971 Ford Falcon XY GTHO Phase III"},
    {1619, "1967 Mercedes-Benz 280 SL"},
    {1624, "2006 HUMMER H1 Alpha Open Top"},
    {1625, "2014 Lamborghini Urus"},
    {1626, "2012 Cadillac Escalade"},
    {1627, "2013 Mercedes-Benz G 65 AMG"},
    {1636, "2012 Aston Martin Vanquish"},
    {1650, "1986 Honda Civic SI"},
    {1651, "2013 Ariel Atom"},
    {1652, "2013 Caterham R500"},
    {1653, "2013 KTM X-Bow R"},
    {1654, "2013 Ford Mustang GT500"},
    {1655, "2013 Subaru BRZ"},
    {1658, "2013 Mercedes-Benz A 45 AMG"},
    {1661, "1986 Lancia Delta S4"},
    {1662, "1965 MINI Cooper S"},
    {1663, "2012 Infiniti IPL G Coupe"},
    {1664, "2012 Land Rover Range Rover Supercharged"},
    {1665, "2011 Citroën DS3 Racing"},
    {1666, "2013 Abarth Punto Supersport"},
    {1667, "2013 McLaren P1"},
    {1668, "1969 Ford Mustang Boss 302"},
    {1670, "1988 McLaren #12 Honda McLaren MP4/4"},
    {1671, "1966 McLaren M2B"},
    {1672, "1976 McLaren #11 Team McLaren M23"},
    {1674, "2014 PG PG TRUCK"},
    {2002, "2012 Nissan GT-R Black Edition"},
    {2003, "2012 MINI John Cooper Works GP"},
    {2004, "2013 Mazda MX-5"},
    {2005, "2009 Honda S2000 CR"},
    {2006, "1995 Chevrolet Corvette ZR-1"},
    {2007, "2013 Toyota GT86"},
    {2009, "2013 Audi RS 7 Sportback"},
    {2010, "2013 Audi R8 Coupé V10 plus 5.2 FSI quattro"},
    {2011, "2014 Ford Fiesta ST"},
    {2014, "2012 Audi #1 Audi Team Joest R18 e-tron quattro"},
    {2015, "1976 Ferrari #1 Scuderia Ferrari 312 T2"},
    {2017, "1968 Abarth 595 esseesse"},
    {2018, "2013 BMW M6 Coupe"},
    {2019, "2003 Ford Focus RS"},
    {2021, "2013 Mercedes-Benz E 63 AMG"},
    {2022, "2013 Renault Clio RS 200"},
    {2024, "1967 Lotus Type 49"},
    {2032, "2013 Lotus E21"},
    {2033, "1967 Brabham BT24"},
    {2034, "2013 Ferrari LaFerrari"},
    {2036, "2013 Honda #9 Target Chip Ganassi Dallara DW12"},
    {2037, "2013 Honda #15 Rahal Letterman Lanigan Racing Dallara DW12"},
    {2038, "2014 Alfa Romeo 4C"},
    {2040, "2014 BAC Mono"},
    {2041, "2013 Bentley Continental GT Speed"},
    {2042, "2013 Lamborghini Veneno"},
    {2044, "2014 Rolls-Royce Wraith"},
    {2045, "2012 Ultima GTR"},
    {2046, "2013 Chevrolet #12 Team Penske Dallara DW12"},
    {2049, "1945 Jeep Willys MB"},
    {2051, "2014 Maserati Ghibli S"},
    {2055, "2013 SRT GTS Limited Collectors Edition (Viper)"},
    {2056, "2013 Ford Shelby GT500 Limited Collector Edition"},
    {2058, "2013 McLaren P1 Limited Collector Edition"},
    {2060, "2010 Audi Forza Motorsport R8 5.2 FSI quattro"},
    {2061, "2011 McLaren Forza Motorsport MP4-12C"},
    {2064, "2011 Lamborghini Forza Motorsport Gallardo LP570-4 Superleggera"},
    {2066, "1926 Bugatti Type 35 C"},
    {2068, "1939 Maserati 8CTF"},
    {2069, "1939 Mercedes-Benz W154"},
    {2070, "1952 Ferrari 375"},
    {2072, "1964 Watson #1 Sheraton-Thompson Special Roadster"},
    {2074, "1969 Ford Brawner Hawk III"},
    {2076, "1977 Ford Foyt #14 Gilmore Coyote"},
    {2078, "1990 Chevrolet #30 Douglas Shierson Racing Lola T90/00"},
    {2081, "2013 Ford Formula Ford EcoBoost 200"},
    {2082, "2013 Infiniti #77 Schmidt Peterson Motorsports Dallara IPS Indy Lights"},
    {2083, "2015 Mazda Formula Mazda"},
    {2084, "2013 Mazda MX-5 Cup"},
    {2086, "2013 Mazda #7 Andretti Autosport USF2000"},
    {2096, "1939 Audi Auto Union Type D"},
    {2097, "2014 Lexus IS 350 F Sport"},
    {2099, "1994 Nissan #75 Cunningham Racing 300ZX"},
    {2101, "2014 Tesla Model S"},
    {2103, "1979 BMW #6 BMW Motorsport M1 Procar"},
    {2104, "2013 Dodge Dart GT"},
    {2105, "2013 Donkervoort D8 GTO"},
    {2106, "2013 Ford Ford F-150 SVT Raptor"},
    {2108, "2014 Jeep Grand Cherokee SRT"},
    {2110, "2014 Land Rover Range Rover Supercharged"},
    {2111, "2014 Renault Spark SRT_01E"},
    {2113, "2013 Vauxhall Astra 1.6 Tech Line Top Gear Edition"},
    {2114, "2012 Aston Martin Vanquish Limited Collector Edition"},
    {2115, "2011 Audi RS 3 Sportback Limited Collector Edition"},
    {2116, "2010 Audi Forza Motorsport TT RS Coupe"},
    {2117, "2013 Ford Forza Motorsport Focus ST"},
    {2118, "2013 Holden #10 Holden Xbox Racing Team Commodore VF"},
    {2120, "2014 Honda Civic Si"},
    {2121, "1994 Honda Prelude Si"},
    {2122, "1934 Alfa Romeo P3"},
    {2125, "1981 Ford #2 Zakspeed Racing Capri Turbo"},
    {2126, "1990 Ferrari #1 Scuderia Ferrari 641"},
    {2129, "2013 Caparo T1"},
    {2131, "2014 Holden GTS"},
    {2132, "2015 Audi S3 Sedan"},
    {2133, "2015 BMW i8"},
    {2134, "2014 Chevrolet Super Sport"},
    {2135, "1997 Land Rover Defender 90"},
    {2136, "2014 Nissan Juke Nismo RS"},
    {2137, "2000 Plymouth Prowler"},
    {2140, "1980 Subaru Brat DL"},
    {2141, "1967 Sunbeam Tiger"},
    {2142, "2014 Volkswagen Golf R"},
    {2144, "2013 RAM Runner"},
    {2145, "2014 Ford Ranger T6 Rally Raid"},
    {2146, "2014 Local Motors Rally Fighter"},
    {2147, "1986 MG Metro 6R4"},
    {2148, "2014 MINI Monster Energy ALL4 Racing X-Raid"},
    {2149, "1993 Renault Clio Williams"},
    {2151, "1963 Volkswagen Type 2 De Luxe"},
    {2152, "2012 Dodge Xbox One Edition Charger SRT8"},
    {2153, "2012 Chevrolet Mountain Dew #88 Camaro ZL1"},
    {2154, "2014 BMW M4 Coupe"},
    {2156, "2014 BMW M235i"},
    {2158, "1981 Ford Fiesta XR2"},
    {2160, "1979 Opel Kadett C GT/E"},
    {2161, "1965 Alfa Romeo Giulia TZ2"},
    {2162, "2015 Jaguar F-Type R Coupé"},
    {2163, "2016 Honda Civic Type R"},
    {2164, "2014 Lamborghini Huracán LP 610-4"},
    {2165, "2011 Lotus Evora S"},
    {2166, "2014 Infiniti Q50 Eau Rouge"},
    {2168, "2015 Subaru WRX STI"},
    {2169, "2014 Infiniti Q50S"},
    {2171, "2005 Mazda Mazdaspeed MX-5"},
    {2175, "2015 Lexus RC F"},
    {2176, "1986 Lamborghini LM 002"},
    {2177, "2015 Chevrolet Corvette Z06"},
    {2178, "2001 Audi RS 4 Avant"},
    {2179, "2015 Audi S1"},
    {2181, "2013 Aston Martin V12 Vantage S"},
    {2182, "2015 Audi TTS Coupé"},
    {2183, "2015 Chevrolet Camaro Z/28"},
    {2184, "2013 Ferrari 458 Speciale"},
    {2185, "2015 Jaguar XFR-S"},
    {2186, "1953 Ferrari 500 Mondial"},
    {2187, "1975 Ford Bronco"},
    {2188, "2015 Koenigsegg One"},
    {2189, "2015 McLaren 650S Coupe"},
    {2190, "1992 Alfa Romeo Milano Quadrifoglio Verde"},
    {2193, "2000 BMW 323ti Sport"},
    {2194, "2014 Ferrari California T"},
    {2195, "1980 FIAT 124 Sport Spider"},
    {2200, "1967 Ford Falcon XR GT"},
    {2203, "1988 Holden VL Commodore Group A SV"},
    {2205, "1970 Honda S800"},
    {2206, "1991 Jeep Grand Wagoneer"},
    {2207, "1972 Lamborghini Jarama S"},
    {2213, "2015 Nissan IDX Nismo"},
    {2216, "1958 Plymouth Fury"},
    {2217, "1996 Subaru SVX"},
    {2221, "2014 Audi #45 Flying Lizard Motorsports R8 LMS ultra"},
    {2222, "2014 Audi #67 Rotek Racing S3 Saloon"},
    {2223, "2014 Bentley #7 M-Sport Bentley Continental GT3"},
    {2224, "2014 BMW #5 eBay Motors 125i M Sport"},
    {2225, "2014 BMW #55 BMW Team RLL Z4 GTE"},
    {2226, "2014 Chevrolet #3 Corvette Racing Corvette C7.R"},
    {2229, "2014 Dodge #93 SRT Motorsports Viper GTS-R"},
    {2230, "2014 Ferrari #62 Risi Competizione 458 Italia GTLM"},
    {2233, "2014 Honda #2 Castrol Honda Civic WTCC"},
    {2235, "2015 Jaguar XKR-S GT"},
    {2236, "2014 Jaguar #14 Emil Frey GT3 Jaguar XK"},
    {2237, "2014 Lamborghini #18 DragonSpeed Gallardo LP 570-4 Super Trofeo"},
    {2239, "2014 Maserati #35 M.Calamia Swiss Team MC Trofeo"},
    {2240, "2014 Mazda #70 SpeedSource Lola B12/80"},
    {2241, "2014 McLaren #60 Bhaitech 12C GT3"},
    {2242, "2015 Mercedes-AMG GT S"},
    {2243, "2014 Mercedes-Benz #33 WIX Racing A-Class"},
    {2244, "2014 Mercedes-Benz #84 HTP Motorsport SLS AMG GT3"},
    {2246, "2014 Toyota #12 Rebellion Racing R-One"},
    {2248, "2014 Toyota #80 Speedworks Motorsport Avensis"},
    {2251, "2014 Volvo #1 Volvo Polestar Racing S60 STCC"},
    {2252, "1992 Mitsubishi Forza Horizon Fiesta ST"},
    {2253, "2010 Mazda Forza Horizon Challenger SRT8 392"},
    {2254, "2010 Abarth Forza Horizon A 45 AMG"},
    {2255, "1990 Mazda MX-5 Miata"},
    {2256, "2010 Mazda MX-5 Super20"},
    {2257, "2014 Volkswagen Beetle GRC"},
    {2259, "2015 Volvo S60 Polestar"},
    {2261, "2010 Nissan G-Shodk 370Z"},
    {2262, "2016 Cadillac ATS-V"},
    {2263, "2015 Dodge Challenger SRT Hellcat"},
    {2265, "1967 Honda RA300"},
    {2266, "1976 Lotus #5 Team Lotus 77"},
    {2267, "2016 Mazda MX-5"},
    {2268, "1963 Ferrari 250LM"},
    {2269, "1969 Nissan #21 Nissan Racing R382"},
    {2270, "1973 Nissan Skyline GT-R"},
    {2271, "2014 Audi #2 Audi Team Joest R18 e-tron quattro"},
    {2272, "1969 Datsun 2000 Roadster"},
    {2273, "1966 Nissan Silvia"},
    {2275, "1967 Eagle-Weslake T1G"},
    {2280, "1970 Dodge Charger R/T Fast & Furious Edition"},
    {2284, "2012 Nissan GT-R Fast & Furious Edition"},
    {2286, "2011 Bugatti Veyron Super Sport Fast & Furious Edition"},
    {2289, "2014 Porsche 911 Turbo S"},
    {2290, "2014 Porsche 918 Spyder"},
    {2293, "2015 Porsche Cayman GTS"},
    {2295, "2015 Porsche Macan Turbo"},
    {2297, "2012 Porsche 911 GT3 RS 4.0 (997)"},
    {2299, "1957 Porsche 356A Speedster"},
    {2300, "1999 BMW #16 BMW Motorsport V12 LMR"},
    {2302, "2014 Toyota #8 Toyota Racing TS040 HYBRID"},
    {2305, "1980 Lancia #31 Lancia Corse Beta Montecarlo Turbo"},
    {2307, "2014 Lamborghini #14 GMG Racing LP 570-4 Super Trofeo"},
    {2308, "2014 Honda #5 Zengo Motorsport Civic WTCC"},
    {2309, "1981 Ford #55 Liqui Moly equipe Capri Turbo"},
    {2312, "1969 Lola #10 Simoniz Special T163"},
    {2315, "1982 Ferrari #72 N.A.R.T. 512 BB/LM"},
    {2317, "2014 Chevrolet #4 ROAL Motorsport RML Cruze TC1 WTCC"},
    {2327, "2015 #1 Holden Red Bull Racing Australia VF Commodore"},
    {2328, "1991 Mazda #18 Mazdaspeed 787B"},
    {2330, "2014 McLaren #98 ART Grand Prix 12C GT3"},
    {2331, "2015 Mercedes-Benz #9 Erebus Motorsport E63 AMG V8 Supercar"},
    {2333, "1990 Mercury #15 Whistler Radar Cougar XR-7"},
    {2334, "1991 Mazda #62 Mazda Motorsport RX-7"},
    {2336, "2014 BMW #56 BMW Team RLL Z4 GTE"},
    {2342, "2015 Formula E #2 Virgin Racing VIR 01E"},
    {2343, "2015 Formula E #6 Dragon Racing Spark SRT_01E"},
    {2344, "2015 Formula E #9 e.dams-Renault Spark SRT_01E"},
    {2345, "2015 Formula E #10 Trulli Spark SRT_01E"},
    {2347, "2015 Formula E #21 Mahindra M2Electro"},
    {2348, "2015 Formula E #23 Venturi 1"},
    {2349, "2015 Formula E #27 Andretti Formula E Spark SRT_01E"},
    {2350, "2015 Formula E #55 Amlin Aguri Spark SRT_01E"},
    {2352, "2017 Acura NSX"},
    {2357, "2017 Ford Focus RS"},
    {2363, "2017 Ford GT"},
    {2364, "2014 Toyota #20 United Autosports Avensis"},
    {2365, "2014 Toyota #11 Handy Motorsport Avensis"},
    {2366, "1975 BMW #93 Hervé Poulain 3.0 CSL"},
    {2367, "2014 Ferrari #51 AF Corse 458 Italia GTE"},
    {2368, "2015 Nissan #23 GT-R LM NISMO"},
    {2371, "2014 Ferrari FXXK"},
    {2372, "1932 Ford Coupe"},
    {2374, "1967 Volkswagen Type 3 1600 L"},
    {2377, "2015 Nissan #1 NISMO MOTUL AUTECH GT-R"},
    {2378, "2012 Aston Martin V12 Zagato"},
    {2379, "2015 Lamborghini #63 Squadra Corse Huracán LP620-2 Super Trofeo"},
    {2389, "1970 Ford Escort RS1600 Fast & Furious Edition"},
    {2393, "2014 Terradyne Gurkha LAPV F5 Fast & Furious Edition"},
    {2397, "2017 Ford F-150 Raptor"},
    {2400, "2016 Ford Shelby GT350R"},
    {2401, "1964 Ferrari F-158 F1"},
    {2402, "2014 Volvo #13 Volvo Polestar Racing S60 STCC"},
    {2405, "2000 Lotus 340R"},
    {2406, "1982 Ferrari #71 Ferrari France 512 BB/LM"},
    {2407, "2015 Ford #17 Xbox Racing Ford Falcon FG X"},
    {2408, "2014 Ford F-150 SVT Raptor Cheetos Edition"},
    {2409, "2015 Ford #02 Chip Ganassi Racing Riley MK XXVI Daytona Prototype"},
    {2412, "1957 BMW Isetta"},
    {2415, "1971 Jensen Interceptor SP"},
    {2416, "1971 Meyers Manx"},
    {2417, "1973 Holden HQ Monaro GTS 350"},
    {2420, "1984 Opel Manta 400"},
    {2421, "2016 Cadillac CTS-V Sedan"},
    {2422, "2014 Holden HSVGTSMaloo"},
    {2423, "1969 #6 Penske Sunoco T70 MkIIIB"},
    {2425, "2015 #97 Holden Tekno Autosports VF Commodore"},
    {2426, "1990 Renault Alpine GTALe Mans"},
    {2427, "2016 Vauxhall Corsa VXR"},
    {2428, "2016 W Motors Lykan Hyper Sport"},
    {2429, "1968 Opel GT"},
    {2430, "2016 Ariel Nomad"},
    {2431, "2015 BMW X6 M"},
    {2432, "1975 Citroën DS 23"},
    {2437, "2015 Infiniti Q60 Concept"},
    {2438, "2015 Nissan #23 Nissan Motorsport Altima"},
    {2439, "2015 Honda #5 Schmidt Peterson Motorsports IndyCar"},
    {2440, "2015 Chevrolet #67 CFH Racing IndyCar"},
    {2441, "2015 Honda #28 Andretti Autosport IndyCar"},
    {2442, "2015 Honda #27 Andretti Autosport IndyCar"},
    {2443, "2015 Honda #15 Rahal Letterman Lanigan Racing IndyCar"},
    {2444, "2015 Honda #14 AJ Foyt Enterprises IndyCar"},
    {2445, "2015 Chevrolet #9 Target Chip Ganassi Racing IndyCar"},
    {2448, "2015 Chevrolet #1 Team Penske IndyCar"},
    {2449, "2015 Audi Team Forza TTS Coupé"},
    {2450, "2014 BMW Team Forza M4 Coupe"},
    {2451, "2015 Dodge Team Forza Challenger SRT Hellcat"},
    {2452, "2015 Ford Team Forza Mustang GT"},
    {2453, "2016 Mazda Team Forza MX-5"},
    {2454, "2015 Subaru Team Forza WRX STI"},
    {2463, "2003 Nissan Team Forza Fairlady Z"},
    {2465, "2015 Lotus E23"},
    {2466, "2014 Nissan Juke Pringles Edition"},
    {2467, "2015 Ferrari 488 GTB"},
    {2468, "2015 Dodge Charger SRT Hellcat"},
    {2470, "2016 Aston Martin Vulcan"},
    {2471, "2016 Mercedes-AMG C 63 S Coupé"},
    {2472, "2015 McLaren 570S Coupé"},
    {2473, "2016 Audi R8 V10 Plus"},
    {2474, "2016 Zenvo ST1"},
    {2475, "2016 GTA Spano"},
    {2477, "2016 BMW M2 Coupé"},
    {2479, "2016 Lamborghini Aventador LP750-4 SV"},
    {2483, "1991 Nissan #23 Nissan R91CP"},
    {2484, "2015 Volvo #33 Wilson Security Racing GRM S60"},
    {2485, "2015 Chevrolet #10 Wayne Taylor Racing Corvette Daytona Prototype"},
    {2486, "2015 Radical RXC Turbo"},
    {2488, "1979 #33 Datsun Bob Sharp Racing 280ZX Turbo"},
    {2489, "2016 Abarth 695 Biposto"},
    {2490, "2015 Bentley EXP 10 Speed 6 Concept"},
    {2492, "2016 Jaguar F-TYPE Project 7"},
    {2493, "2016 Aston Martin Vantage GT12"},
    {2494, "2015 Land Rover Range Rover Sport SVR"},
    {2497, "1963 Opel Kadett A"},
    {2499, "2015 Honda #25 Andretti Autosport IndyCar"},
    {2500, "2006 Aston Martin #007 Aston Martin Racing DBR9"},
    {2502, "2019 Lamborghini SVJ"},
    {2504, "2017 Lamborghini Centenario LP 770-4"},
    {2505, "2018 Ferrari 812 Superfast"},
    {2506, "2020 Koenigsegg Jesko"},
    {2507, "2017 Koenigsegg Agera RS"},
    {2508, "2015 Koenigsegg One:1"},
    {2509, "2025 McLaren W1"},
    {2510, "2019 McLaren Speedtail"},
    {2511, "1976 Jeep CJ5 Renegade"},
    {2512, "2018 Apollo Intensa Emozione"},
    {2513, "2022 Apollo Project EVO"},
    {2514, "1992 Ford Falcon GT"},
    {2515, "2011 Penhall Cholla"},
    {2517, "2014 Ford #11 F150 Trophy Truck"},
    {2518, "2015 #97 Chevrolet Monster Energy Trophy Truck"},
    {2521, "2015 Polaris RZR1000"},
    {2523, "2016 Chevrolet Camaro Super Sport"},
    {2526, "2016 Koenigsegg Regera"},
    {2527, "2017 Aston Martin DB11"},
    {2528, "2016 Porsche 911 GT3 RS"},
    {2529, "2016 Porsche Cayman GT4"},
    {2534, "1993 Porsche 968 Turbo S"},
    {2535, "1993 Porsche 928 GTS"},
    {2537, "1960 Porsche 718 RS 60"},
    {2540, "2015 Ford Falcon XR8"},
    {2541, "2016 Lotus 3-Eleven"},
    {2542, "2017 Alfa Romeo Giulia Quadrifoglio"},
    {2543, "2016 Ford #66 Ford Racing GT Le Mans"},
    {2544, "2016 Dodge Viper ACR"},
    {2545, "2015 Dodge Challenger SRT Hellcat Battletoads Edition"},
    {2546, "2023 Porsche 911 GT3 RS (992)"},
    {2549, "2025 Ferrari F80"},
    {2551, "2014 Ford Pursuit Ute"},
    {2552, "2015 AC Class 10"},
    {2553, "1977 Rocket 69"},
    {2554, "2015 Porsche #19 Porsche Team 919 Hybrid"},
    {2556, "1948 Ferrari 166MM Barchetta"},
    {2558, "1970 International Scout 800A"},
    {2559, "1959 Jaguar Mk II 3.8"},
    {2560, "1972 Land Rover Series III"},
    {2562, "2014 Morgan 3 Wheeler"},
    {2563, "1972 Reliant Supervan III"},
    {2564, "1979 Sunbeam Lotus"},
    {2566, "1979 Toyota FJ40"},
    {2569, "2015 Ultima Evolution Coupe 1020"},
    {2570, "2015 Jaguar XES"},
    {2571, "2017 Jaguar F-PACE S"},
    {2574, "2015 343 Industries M12S Warthog CST"},
    {2575, "2011 Hot Wheels Bone Shaker"},
    {2576, "2005 Ford Hot Wheels Mustang"},
    {2577, "2015 Ferrari F12tdf"},
    {2578, "2017 Ford GT Nutri-Grain Edition"},
    {2580, "2015 Ford Falcon GT F 351"},
    {2581, "1972 Chrysler VH Valiant Charger R/T E49"},
    {2582, "1996 Holden GTSR"},
    {2584, "1985 Holden VK Commodore Group A"},
    {2585, "1972 Ford Falcon XA GT-HO"},
    {2586, "2015 Volvo V60 Polestar"},
    {2588, "1951 Holden FXSedan"},
    {2600, "2007 Lamborghini Murciélago LP640"},
    {2604, "2010 Gumpert Apollo S"},
    {2614, "1968 Ford Mustang GT 2+2 Fastback"},
    {2616, "2016 Lamborghini Centenario LP 770-4"},
    {2618, "2017 Nissan GT-R"},
    {2621, "2014 Ford Falcon Ute"},
    {2623, "1966 Ford F100 Trophy"},
    {2624, "2018 Bugatti Chiron"},
    {2625, "2016 Bentley Bentayga"},
    {2628, "2016 BMW M4GTS"},
    {2636, "1993 Toyota #1 Baja Truck"},
    {2647, "2016 Pagani Huayra BC"},
    {2648, "2016 Ford GYMKHANA 9 Focus RS RX"},
    {2649, "2010 Ford Crown Victoria"},
    {2654, "2017 Mercedes-AMG GT R"},
    {2657, "2016 #22 Holden Sharkbite HRT VF Commodore"},
    {2658, "2016 Ford #55 Supercheap Falcon FG X"},
    {2659, "1998 Nissan Silvia K's AERO"},
    {2660, "1975 Lancia Stratos HF Group 4"},
    {2661, "1985 Lancia Delta S4 Group B"},
    {2662, "2016 Nissan TITAN Warrior Concept"},
    {2663, "2016 RJ Anderson #37 Pro 2 Truck"},
    {2665, "2017 Bentley Continental Supersports"},
    {2670, "2014 BAC Mono Horizon Edition"},
    {2671, "1997 BMW M3 Horizon Edition"},
    {2672, "2014 BMW M4 Coupe Horizon Edition"},
    {2673, "1969 Chevrolet Camaro Super Sport Coupe Horizon Edition"},
    {2674, "1970 Chevrolet Chevelle Super Sport 454 Horizon Edition"},
    {2675, "2015 Chevrolet Corvette Z06 Horizon Edition"},
    {2676, "2015 Dodge Challenger SRT Hellcat Horizon Edition"},
    {2677, "1968 Dodge Dart HEMI Super Stock Horizon Edition"},
    {2678, "2013 Ram Runner Horizon Edition"},
    {2679, "2008 Dodge Viper SRT10 ACR Horizon Edition"},
    {2680, "1992 Ford Escort RS Cosworth Horizon Edition"},
    {2681, "2017 Ford F-150 Raptor Horizon Edition"},
    {2682, "2017 Ford Focus RS Horizon Edition"},
    {2683, "1969 Ford Mustang Boss 302 Horizon Edition"},
    {2684, "2017 Ford GT Horizon Edition"},
    {2685, "2014 Ford FPV Limited Edition Pursuit Ute Horizon Edition"},
    {2687, "1977 Holden Torana A9X Horizon Edition"},
    {2688, "2016 Jaguar F-TYPE Project 7 Horizon Edition"},
    {2689, "1993 Jaguar XJ220 Horizon Edition"},
    {2692, "1988 Lamborghini Countach LP5000 QV Horizon Edition"},
    {2693, "2014 Lamborghini Huracán LP 610-4 Horizon Edition"},
    {2696, "2013 Mercedes-Benz A 45 AMG Horizon Edition"},
    {2697, "2012 Mercedes-Benz C 63 AMG Coupé Black Series Horizon Edition"},
    {2698, "1986 MG Metro 6R4 Horizon Edition"},
    {2699, "1965 MINI Cooper S Horizon Edition"},
    {2700, "2012 MINI John Cooper Works GP Horizon Edition"},
    {2701, "2012 Nissan GT-R Black Edition Horizon Edition"},
    {2702, "2000 Nissan Silvia Spec-R Horizon Edition"},
    {2703, "2015 Polaris RZR XP 1000 EPS Horizon Edition"},
    {2704, "1980 Subaru BRAT GL Horizon Edition"},
    {2705, "2013 Subaru BRZ Horizon Edition"},
    {2706, "1998 Subaru Impreza 22B STi Horizon Edition"},
    {2707, "1998 Toyota Supra RZ Horizon Edition"},
    {2715, "2016 Subaru #199 WRX STI VT15r Rally Car"},
    {2716, "2016 Subaru #75 WRX STI VT15r Rally Car"},
    {2717, "2015 Polaris RZR1000 (RE)"},
    {2718, "2017 Ford F-150 Raptor Race Truck"},
    {2719, "2016 Audi R8 V10 Plus (PO)"},
    {2720, "2015 Dodge Challenger Hellcat (PO)"},
    {2721, "2015 Ferrari 488GTB (PO)"},
    {2722, "2016 Ford Shelby GT350R (PO)"},
    {2723, "2016 Jaguar FType Project 7 (PO)"},
    {2724, "2016 Mercedes-Benz C 63 AMGCoupe (PO)"},
    {2728, "1955 Chevrolet Bel Air"},
    {2729, "1972 Chevrolet 'Napalm Nova'"},
    {2730, "1978 Ford Escort RS1800"},
    {2731, "2015 GYMKHANA 8 Ford Fiesta ST RX43"},
    {2732, "1992 Mazda RX-7 Twerkstallion"},
    {2734, "1965 Ford 'Hoonicorn' Mustang"},
    {2736, "1991 Rauh-Welt Begriff Porsche 911 Turbo"},
    {2738, "1995 Nissan NISMO GT-R LM"},
    {2739, "2017 Chevrolet Camaro ZL1"},
    {2740, "2017 Abarth 124 Spider"},
    {2743, "2016 Toyota Land Cruiser Arctic Trucks AT37"},
    {2745, "2015 Honda Ridgeline Baja Trophy Truck"},
    {2746, "2017 Tata Racemo"},
    {2753, "2016 GTA Spano Duracell Edition"},
    {2755, "2018 Porsche 911 GT2 RS"},
    {2773, "2018 Porsche Cayenne Turbo"},
    {2792, "1966 Ford #2 GT40 Mk II Le Mans"},
    {2793, "1967 Ferrari #24 Ferrari Spa 330 P4"},
    {2825, "1997 Lotus Elise GT1"},
    {2839, "2018 Dodge Durango SRT"},
    {2841, "2018 Jeep Grand Cherokee Trackhawk"},
    {2844, "2017 Vuhl 05RR"},
    {2846, "2018 McLaren 720S Coupé"},
    {2847, "2017 Chevrolet Colorado ZR2"},
    {2861, "2018 Kia Stinger"},
    {2865, "2017 Maserati Levante S"},
    {2869, "1971 Porsche #23 917/20"},
    {2870, "2018 Honda Civic Type R"},
    {2872, "2019 Hyundai Veloster N"},
    {2874, "2018 Nissan Sentra NISMO"},
    {2908, "2012 Eagle Speedster"},
    {2909, "2018 Dodge Challenger SRT Demon"},
    {2910, "2017 Koenigsegg Agera RS"},
    {2911, "1958 Morris Minor 1000"},
    {2912, "1964 Austin FX4 Taxi"},
    {2915, "2007 Alfa Romeo 8C Competizione Forza Edition"},
    {2916, "2016 Alfa Romeo Giulia Quadrifoglio Forza Edition"},
    {2917, "2016 Aston Martin Vulcan Forza Edition"},
    {2920, "2013 Bentley Continental GT Speed Forza Edition"},
    {2921, "1988 BMW M5 Forza Edition"},
    {2922, "2013 BMW M6 Coupe Forza Edition"},
    {2925, "1969 Chevrolet Nova Super Sport 396 Forza Edition"},
    {2929, "1973 Ford Capri RS3100 Forza Edition"},
    {2934, "2011 Ford Transit SuperSportVan Forza Edition"},
    {2937, "2017 Ford #14 Rahal Letterman Lanigan Racing GRC Fiesta"},
    {2940, "2012 Lamborghini Aventador LP700-4 Forza Edition"},
    {2944, "1972 Land Rover Series III Forza Edition"},
    {2945, "2004 Maserati MC12 Forza Edition"},
    {2949, "2009 Mercedes-Benz SL 65 AMG Black Series Forza Edition"},
    {2952, "1995 Nissan NISMO GT-R LM Forza Edition"},
    {2953, "2016 Nissan TITAN Warrior Concept Forza Edition"},
    {2954, "2010 Pagani Zonda R Forza Edition"},
    {2955, "1984 Peugeot 205 Turbo 16 Forza Edition"},
    {2958, "1980 Renault 5 Turbo Forza Edition"},
    {2962, "2005 TVR Sagaris Forza Edition"},
    {2963, "1963 Volkswagen Type 2 De Luxe Forza Edition"},
    {2965, "2010 Renault Clio R.S. Forza Edition"},
    {2973, "2017 Alpine A110"},
    {2974, "2017 Ferrari 812 Superfast"},
    {2975, "2018 Alfa Romeo Stelvio Quadrifoglio"},
    {2976, "1931 Bentley 4-1/2 Liter Supercharged"},
    {2979, "1959 Ford Anglia 105E"},
    {2980, "1964 Ford GT40 MK I"},
    {2981, "1986 Ford Escort RS Turbo"},
    {2982, "1977 GYMKHANA 10 Ford F-150 'Hoonitruck'"},
    {2983, "2017 GYMKHANA 10 Ford Fiesta ST"},
    {2984, "1991 GYMKHANA 10 Ford Escort Cosworth Group A"},
    {2985, "1973 Land Rover Range Rover"},
    {2986, "2014 Mercedes-Benz Unimog U5023"},
    {2987, "1962 Peel P50"},
    {2988, "2018 McLaren Senna"},
    {2989, "1933 Napier-Railton"},
    {2991, "2016 Volvo Iron Knight"},
    {2992, "1964 Jaguar Lightweight E-Type"},
    {2993, "2018 TVR Griffith"},
    {2994, "1962 Triumph Spitfire"},
    {2995, "1983 Volkswagen Golf GTI"},
    {2996, "2015 #13 Ford Mustang"},
    {2997, "2016 #530 HSV Maloo GEN-F"},
    {2998, "1995 #118 Nissan 240SX"},
    {2999, "1996 #232 Nissan 240SX"},
    {3000, "1997 #777 Nissan 240SX"},
    {3003, "2006 #43 Dodge Viper SRT10"},
    {3005, "1965 Peel Trident"},
    {3006, "1965 GYMKHANA 10 Ford Hoonicorn Mustang"},
    {3007, "2017 Volkswagen #34 Volkswagen Andretti Rallycross Beetle"},
    {3009, "2008 Lamborghini Reventón Forza Edition"},
    {3012, "1972 Ford Falcon XA GT-HO Forza Edition"},
    {3021, "1966 Porsche 906 Carrera 6"},
    {3024, "1969 Aston Martin DBS"},
    {3026, "1929 Mercedes-Benz Super Sport Kurz Barker Roadster"},
    {3031, "1985 Porsche #185 959 Prodrive Rally Raid"},
    {3035, "2018 KTM X-Bow GT4"},
    {3036, "1959 Porsche 356 A 1600 Super"},
    {3037, "1989 #98 BMW 325i"},
    {3040, "1970 Chevrolet Chevelle Super Sport Barrett-Jackson Edition"},
    {3041, "1975 Ford Bronco Barrett-Jackson Edition"},
    {3042, "1932 Ford Roadster “Hula Girl”"},
    {3044, "1959 Plymouth Atomic Punk Bubbletop"},
    {3045, "1970 Plymouth Hemi Cuda Convertible Barrett-Jackson Edition"},
    {3046, "2018 Ford Mustang GT"},
    {3047, "1964 Aston Martin DB5"},
    {3048, "1987 Aston Martin V8"},
    {3050, "1999 BMW Z8"},
    {3051, "2017 Ford M-Sport Fiesta RS"},
    {3052, "1932 Ford Custom “Double Down”"},
    {3055, "2010 Jaguar C-X75"},
    {3060, "2015 Aston Martin DB10"},
    {3061, "1977 Lotus Esprit S1"},
    {3062, "1970 Ferrari 512 S"},
    {3063, "2018 Mercedes-Benz X-Class"},
    {3064, "2018 Mercedes-AMG GT 4-Door Coupé"},
    {3065, "1983 GMC Vandura G-1500 Stories"},
    {3066, "2011 Ford Transit SuperSportVan Stories"},
    {3068, "1964 Austin FX4 Taxi Stories"},
    {3069, "2016 Honda Civic Coupe GRC"},
    {3070, "1981 Citroën 2CV6"},
    {3071, "2018 BMW M5"},
    {3072, "2019 Porsche 911 GT3 RS"},
    {3074, "2019 Porsche Macan Turbo"},
    {3075, "1974 AMC Hornet X Hatchback"},
    {3079, "1963 Shelby Monaco King Cobra"},
    {3082, "2008 Maserati MC12 Versione Corsa"},
    {3084, "1966 Sunbeam Imp"},
    {3085, "2018 Ford Mustang GT DeBerti Design"},
    {3087, "2014 McLaren 650S Spider"},
    {3088, "2018 Chevrolet Silverado 1500 DeBerti Design Drift Truck"},
    {3091, "2018 Aston Martin Vantage"},
    {3093, "2018 Ford #25 Mustang RTR"},
    {3094, "2018 Morgan Aero GT"},
    {3096, "1938 MG TA Midget"},
    {3097, "1953 Jaguar C-Type"},
    {3098, "2017 Aston Martin DB11 Preorder Car"},
    {3099, "2017 Chevrolet Camaro ZL1 Preorder Car"},
    {3100, "2017 Ford Focus RS Preorder Car"},
    {3101, "2018 McLaren 720S Coupé Preorder Car"},
    {3102, "2017 Nissan GT-R Preorder Car"},
    {3103, "2016 Porsche 911 GT3 RS Preorder Car"},
    {3104, "2017 Mercedes-AMG GT R Preorder Car"},
    {3105, "2018 McLaren Senna Autumn Edition"},
    {3106, "2018 McLaren Senna Summer Edition"},
    {3108, "2018 Ford Mustang RTR Spec 5"},
    {3109, "2018 Ford F-150 Prerunner DeBerti Design Truck"},
    {3110, "2013 Jeep Wrangler Unlimited DeBerti Design"},
    {3111, "1951 Porsche #46 356 SL Gmünd Coupe"},
    {3114, "2018 BMW i8 Roadster"},
    {3115, "2016 GYMKHANA 10 Ford Focus RS RX"},
    {3116, "1953 Morris Minor Series II Traveler"},
    {3117, "2018 Porsche 718 Cayman GTS"},
    {3118, "2019 Chevrolet Corvette ZR1"},
    {3119, "1986 Ford RS200 Evolution"},
    {3120, "2019 Lamborghini Urus"},
    {3121, "2017 RAM Rebel TRX Concept"},
    {3122, "2017 Ferrari GTC4Lusso"},
    {3123, "2019 Porsche 911 Carrera S"},
    {3124, "1974 Ford Bronco"},
    {3125, "2017 Aston Martin Vanquish Zagato Coupé"},
    {3126, "1965 Ford Transit"},
    {3127, "1924 Austin Seven"},
    {3129, "2008 Renault Mégane R26.R"},
    {3130, "2017 Mercedes-Benz E 350 d 4MATIC All-Terrain “Project E-AT”"},
    {3131, "2018 MINI John Cooper Works Countryman ALL4"},
    {3133, "2018 MINI John Cooper Works Convertible"},
    {3134, "2018 Renault MEGANE R.S."},
    {3136, "2018 Land Rover Range Rover Velar First Edition"},
    {3140, "2019 Rimac Concept Two"},
    {3141, "2018 Apollo Intensa Emozione"},
    {3142, "1965 Mini-Traveller"},
    {3144, "1957 Chevrolet Bel Air Stories"},
    {3149, "2018 Chevrolet Camaro ZL1 1LE"},
    {3150, "1964 Porsche 356 C Cabriolet Emory Special"},
    {3151, "2018 Ford #88 Mustang RTR"},
    {3153, "2018 McLaren 600LT Coupé"},
    {3154, "2019 McLaren 720S Spider"},
    {3156, "2019 McLaren Speedtail"},
    {3159, "1979 Triumph TR7 Roadster"},
    {3160, "1995 Porsche 911 Carrera 2 by Gunther Werks"},
    {3164, "2018 Jaguar I-PACE"},
    {3167, "1970 Ford GT70"},
    {3168, "2019 Bugatti Divo"},
    {3170, "1994 Ford Supervan 3"},
    {3172, "1991 Bentley Turbo R"},
    {3173, "2019 BMW Z4 Roadster"},
    {3174, "2019 Ford Ranger Raptor"},
    {3176, "1987 Mercedes-Benz AMG Hammer Coupe"},
    {3180, "1991 Peugeot 205 Rallye"},
    {3182, "2016 Renault Clio R.S. 16 Concept"},
    {3184, "1977 Ford #5 Escort RS1800 MkII"},
    {3185, "2019 Aston Martin DBS Superleggera"},
    {3194, "2018 Italdesign Zerouno"},
    {3195, "2018 ATS GT"},
    {3196, "2019 Raesr Tachyon Speed"},
    {3207, "1987 Ferrari F40 Competizione"},
    {3208, "2019 McLaren Senna"},
    {3209, "2019 Bugatti Chiron"},
    {3210, "1967 Mini Cooper S Rally"},
    {3211, "2017 Aston Martin Vulcan AMR Pro"},
    {3212, "2019 Zenvo TSR-S"},
    {3217, "2018 Lamborghini Huracán Performante"},
    {3223, "2018 Volkswagen #94 Volkswagen Motorsport I.D. R Pikes Peak"},
    {3225, "2018 Ferrari Portofino"},
    {3227, "2019 Ferrari 488 Pista"},
    {3228, "1999 Ford Racing Puma"},
    {3232, "2013 #777 Chevrolet Corvette"},
    {3236, "1984 Rover SD1 Vitesse"},
    {3247, "2018 #64 Nissan 370Z"},
    {3248, "1990 Porsche 911 Reimagined by Singer - DLS"},
    {3249, "2007 #117 Ferrari 599 GTB Fiorano"},
    {3250, "2018 Mercedes-AMG E 63 S"},
    {3252, "1949 Ford F-5 Dually Custom Hot Rod"},
    {3253, "1974 Porsche 911 Turbo 3.0"},
    {3255, "2020 Jeep Gladiator Rubicon"},
    {3257, "1990 Nissan Pulsar GTI-R"},
    {3276, "2018 Saleen S1"},
    {3277, "2020 Ford Mustang Shelby GT500"},
    {3315, "2020 Koenigsegg Jesko"},
    {3332, "1960 Porsche 356 RSR from Emory Motorsport"},
    {3369, "2020 Chevrolet C8 Corvette Stingray"},
    {3397, "1972 Chevrolet LUV"},
    {3398, "1969 International-Harvester Loadstar CO-1600"},
    {3405, "2018 Hot Wheels 2JetZ"},
    {3407, "1957 Nash Metropolitan Custom"},
    {3408, "1957 Studebaker Golden Hawk 'Dream Roadster'"},
    {3432, "1977 Quadra Turbo-R V-Tech"},
    {3464, "1996 Ferrari F50 GT “Welcome Pack”"},
    {3465, "2012 Lamborghini Aventador LP700-4 “Welcome Pack”"},
    {3466, "2017 Ford GT “Welcome Pack”"},
    {3467, "1976 Jeep CJ5 Renegade “Welcome Pack”"},
    {3468, "1960 Porsche 718 RS 60 “Welcome Pack”"},
    {3470, "2016 GYMKHANA 9 Ford Focus RS RX “Welcome Pack”"},
    {3471, "2016 Subaru #199 WRX STI VT15r Rally Car “Welcome Pack”"},
    {3700, "1992 Mazda RX7"},
    {3884, "1982 Knight Industries 2000"},
    {4401, "2026 Red Bull RB22"},
    {9024, "2002 Williams FW24"},
    {9631, "2006 Aston Martin #007 Aston Martin Racing DBR9"},
    {9674, "2013 Chevrolet #1 Andretti Autosport Dallara DW12"},
    {760001, "2004 Ferrari F430"},
    {760002, "2007 Lamborghini Gallardo Superleggera"},
    {760003, "2012 Lexus LFA Nurburgring Package"},
};
const unsigned ts_car_name_count = sizeof(ts_car_names) / sizeof(ts_car_names[0]);
const char *ts_car_name_by_id(int id) {
    unsigned lo = 0, hi = ts_car_name_count;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (ts_car_names[mid].id < id) lo = mid + 1;
        else hi = mid;
    }
    return lo < ts_car_name_count && ts_car_names[lo].id == id ? ts_car_names[lo].name : NULL;
}
