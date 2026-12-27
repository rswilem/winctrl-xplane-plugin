#include "fbwa380-fcu-efis-profile.h"

#include "dataref.h"
#include "product-fcu-efis.h"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <XPLMUtilities.h>
#include <XPLMProcessing.h>


// CONSTRUCTEUR DE LA CLASSE --------------------------------------------------------------------------------------------------------------
// Initialise l'état du FCUEfis WinCTRL :
// 	- allumage des lampes de fonds d'instruments et d'écrans
// 	- allumage des leds des boutons selon l'état des datarefs associées
FBWA380FCUEfisProfile::FBWA380FCUEfisProfile(ProductFCUEfis *product) : FCUEfisAircraftProfile(product) {

    // 1. RÉTROÉCLAIRAGE & ALIMENTATION AVIONIQUE
	 Dataref::getInstance()->monitorExistingDataref<float>(
		  "fbw/cockpit/lt/LIGHTING_Knob_Pedestal",
		  [product](float brightness) {
			   //bool hasPower = Dataref::getInstance()->getCached<bool>("sim/cockpit/electrical/avionics_on");
			   bool hasPower = Dataref::getInstance()->get<bool>("sim/cockpit/electrical/avionics_on"); // assurer réaction immédiate
			   uint8_t target = hasPower ? static_cast<uint8_t>(brightness * 255.0f) : 0;

			   product->setLedBrightness(FCUEfisLed::BACKLIGHT,       target);
			   product->setLedBrightness(FCUEfisLed::EXPED_BACKLIGHT, target);
			   product->setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, target);
			   product->setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, target);

			   uint8_t screenBrightness = hasPower ? 200 : 0;
			   product->setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT,       screenBrightness);
			   product->setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, screenBrightness);
			   product->setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, screenBrightness);

			   uint8_t ledBrightness = 255;
			   product->setLedBrightness(FCUEfisLed::OVERALL_GREEN,       hasPower ? ledBrightness : 0);
			   product->setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, hasPower ? ledBrightness : 0);
			   product->setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, hasPower ? ledBrightness : 0);

			   product->forceStateSync();
		  },
		  this
	 );

	 Dataref::getInstance()->monitorExistingDataref<bool>(
		  "sim/cockpit/electrical/avionics_on",
		  [product](bool hasPower) {
			   Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/cockpit/lt/LIGHTING_Knob_Pedestal");
		  },
		  this
	 );


    // 2. VOYANTS VERTS DU FCU (AP1, AP2, A/THR, LOC, APPR, EXPED)
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_AP_1_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::AP1_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_AP_2_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::AP2_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_ATHR_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::ATHR_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_LOC_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::LOC_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_APPR_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::APPR_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    // EXPED, qui n'existe pas sur l'A380, est réaffecté à TRUEMAG, la led EXPED est donc gérée comme telle
    Dataref::getInstance()->monitorExistingDataref<bool>(
        //"fbw/A32NX_FCU_EXPED_LIGHT_ON", // compte tenu de la réaffectation du bouton 'EXPED'
        "fbw/A32NX_FCU_AFS_DISPLAY_TRUE_MODE",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EXPED_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
	 // Cas particulier des LEDs des boutons FD des 2 Efis du WinCTRL
    // La gestion des 2 LEDs est assurée simultanément par 1 appel unique, l'A380 ayant un seul bouton FD au centre du FCU.
    Dataref::getInstance()->monitorExistingDataref<bool>(
		  "fbw/A32NX_FCU_FD_LIGHT_ON",
		  [this, product](bool on) {
				int val = (on || isTestMode()) ? 1 : 0;
				product->setLedBrightness(FCUEfisLed::EFISL_FD_GREEN, val);
				product->setLedBrightness(FCUEfisLed::EFISR_FD_GREEN, val);
		  },
		  this
	 );

    // 3. VOYANTS VERTS EFIS COMMANDANT (EFISL)
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_LS_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISL_LS_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_CSTR_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISL_CSTR_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_WPT_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISL_WPT_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_VORD_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISL_VORD_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_NDB_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISL_NDB_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_ARPT_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISL_ARPT_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );

    // 4. VOYANTS VERTS EFIS PREMIER OFFICIER (EFISR)
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_LS_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISR_LS_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_CSTR_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISR_CSTR_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_WPT_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISR_WPT_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_VORD_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISR_VORD_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_NDB_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISR_NDB_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_ARPT_LIGHT_ON",
        [this, product](bool on) { product->setLedBrightness(FCUEfisLed::EFISR_ARPT_GREEN, on || isTestMode() ? 1 : 0); },
        this
    );

    // 5. TEST ANNONCIATEURS (ANN LT TEST sur l'Overhead)
    // La dataref est "fbw/A380X_OVHD_INTLT_ANN" (généralement 0 = TEST, 1 = BRT, 2 = DIM)
    Dataref::getInstance()->monitorExistingDataref<int>(
        "fbw/A380X_OVHD_INTLT_ANN",
        [this, product](int annMode) {
            Dataref::getInstance()->executeChangedCallbacksForDataref("sim/cockpit/electrical/avionics_on");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_AP_1_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_AP_2_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_ATHR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_LOC_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_APPR_LIGHT_ON");
            //Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EXPED_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_AFS_DISPLAY_TRUE_MODE"); // new EXPED
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_FD_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_LS_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_LS_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_CSTR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_CSTR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_WPT_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_WPT_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_VORD_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_VORD_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_NDB_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_NDB_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_ARPT_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_ARPT_LIGHT_ON");
        },
        this
    );
} // !CONSTRUCTEUR DE CLASSE


// MÉTHODE 'IsEligible()' -----------------------------------------------------------------------------------------------------------------
// Permet de déterminer si le présent profil est applicable (càd si l'avion sélectionné est bien l'A380)
bool FBWA380FCUEfisProfile::IsEligible() {
	// La dénomination complète de l'avion est "A380 for X-Plane 12"
	std::string name = Dataref::getInstance()->get<std::string>("sim/aircraft/view/acf_ui_name");

	return name.starts_with("A380 for X-Plane 12");
}


// MÉTHODE 'displayDatarefs()' ------------------------------------------------------------------------------------------------------------
// Déclare auprès du gestionnaire de cache (Dataref::getInstance()) toutes les datarefs en lecture dont le plugin doit surveiller
// les changements pour rafraîchir les écrans LCD et les LEDs du matériel WinCTRL.
// (Les LEDs gérées dans le constructeur par monitorExistingDataref, qui se déclenche quand la valeur change, n'ont pas à figurer ici)
const std::vector<std::string> &FBWA380FCUEfisProfile::displayDatarefs() const {
	static const std::vector<std::string> datarefs = {
		
		// Avionique, Test annonciateurs et rétroéclairage
		"sim/cockpit/electrical/avionics_on",
		"fbw/A380X_OVHD_INTLT_ANN",
		"fbw/cockpit/lt/LIGHTING_Knob_Pedestal",
		
		// FCU - Modes managés (Points orange & Tirets)
		"fbw/A32NX_FCU_SPD_MANAGED_DOT",
		"fbw/A32NX_FCU_SPD_MANAGED_DASHES",
		"fbw/A32NX_FCU_HDG_MANAGED_DOT",
		"fbw/A32NX_FCU_HDG_MANAGED_DASHES",
		"fbw/A32NX_FCU_ALT_MANAGED",
		"fbw/A32NX_FCU_VS_MANAGED",
		"fbw/A32NX_TRK_FPA_MODE_ACTIVE",
		
		// FCU - Valeurs réelles et cibles affichées (SPD, HDG, ALT, V/S)
		"sim/cockpit/autopilot/airspeed",
		"sim/cockpit/autopilot/airspeed_is_mach",
		"fbw/A32NX_FCU_AFS_DISPLAY_SPD_MACH_VALUE",
		"fbw/A32NX_FCU_AFS_DISPLAY_HDG_TRK_VALUE",
		"sim/cockpit/autopilot/altitude",
		"fbw/A32NX_FCU_AFS_DISPLAY_ALT_VALUE",
		"fbw/A32NX_FCU_AFS_DISPLAY_VS_FPA_VALUE",
		
		// FCU - État des voyants LEDs des boutons (AP1, AP2, A/THR, LOC, APPR, EXPED)
		"fbw/A32NX_FCU_AP_1_LIGHT_ON",
		"fbw/A32NX_FCU_AP_2_LIGHT_ON",
		"fbw/A32NX_FCU_ATHR_LIGHT_ON",
		"fbw/A32NX_FCU_LOC_LIGHT_ON",
		"fbw/A32NX_FCU_APPR_LIGHT_ON",
		"fbw/A32NX_FCU_EXPED_LIGHT_ON",
		"fbw/A32NX_FCU_ALT_INCREMENT_1000"
		
		// EFIS - Baromètres (Commandant & Premier Officier)
		"fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_MODE",
		"fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_MODE",
		"fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_VALUE",
		"fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_VALUE",
		"fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG",
		"fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG",
		
		// EFIS - Sélecteurs ND Mode, ND Range et Navaids (VOR/ADF)
		"fbw/cockpit/KNOB_EFIS_CS_ROSE",
		"fbw/cockpit/KNOB_EFIS_FO_ROSE",
		"fbw/A380X_EFIS_L_ND_RANGE",
		"fbw/A380X_EFIS_R_ND_RANGE",
		"fbw/A32NX_FCU_EFIS_L_NAVAID_1_MODE",
		"fbw/A32NX_FCU_EFIS_L_NAVAID_2_MODE",
		"fbw/A32NX_FCU_EFIS_R_NAVAID_1_MODE",
		"fbw/A32NX_FCU_EFIS_R_NAVAID_2_MODE",
		"fbw/A32NX_FCU_EFIS_L_EFIS_MODE",
		"fbw/A32NX_FCU_EFIS_R_EFIS_MODE",
		
		// EFIS - Voyants des boutons-poussoirs (FD, LS, CSTR, WPT, VOR.D, NDB, ARPT)
		"fbw/A32NX_FCU_EFIS_L_LS_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_R_LS_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_L_CSTR_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_R_CSTR_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_L_WPT_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_R_WPT_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_L_VORD_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_R_VORD_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_L_NDB_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_R_NDB_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_L_ARPT_LIGHT_ON",
		"fbw/A32NX_FCU_EFIS_R_ARPT_LIGHT_ON"
	};
	
	return datarefs;
	
} // !displayDatarefs()


// MÉTHODE 'buttonDefs()' -----------------------------------------------------------------------------------------------------------------
// Associe chaque identifiant physique (ID) du boîtier WinCTRL à une action dans X-Plane, via une cde ou la modif d'une dataref
const std::unordered_map<uint16_t, FCUEfisButtonDef> &FBWA380FCUEfisProfile::buttonDefs() const {
	static const std::unordered_map<uint16_t, FCUEfisButtonDef> buttons = {
		
		// FCU Buttons
		{0, {"MACH",   "fbw/cockpit/PUSH_FCU_SPDMACH_click"}},
		{1, {"LOC",    "fbw/cockpit/PUSH_FCU_LOC_click"}},
		{2, {"TRK",    "fbw/cockpit/PUSH_FCU_HDGTRK_click"}},
		{3, {"AP1",    "fbw/cockpit/PUSH_FCU_AP1_click"}},
		{4, {"AP2",    "fbw/cockpit/PUSH_FCU_AP2_click"}},
		{5, {"A/THR",  "fbw/cockpit/PUSH_FCU_ATHR_click"}},
		{6, {"EXPED",  "fbw/cockpit/PUSH_FCU_TRUEMAG_click"}},	// Réaffectation du bouton à TRUE/MAG
		{7, {"METRIC", "fbw/cockpit/PUSH_FCU_METER_click"}},
		{8, {"APPR",   "fbw/cockpit/PUSH_FCU_APPR_click"}},
		
		// Rotary encoders - SPD
		{9,  {"SPD DEC",  "fbw/cockpit/KNOB_FCU_SPEED_down"}},
		{10, {"SPD INC",  "fbw/cockpit/KNOB_FCU_SPEED_up"}},
		{11, {"SPD PUSH", "fbw/cockpit/KNOB_FCU_SPEED_push"}},
		{12, {"SPD PULL", "fbw/cockpit/KNOB_FCU_SPEED_pull"}},
		
		// Rotary encoders - HDG
		{13, {"HDG DEC",  "fbw/cockpit/KNOB_FCU_HDG_down"}},
		{14, {"HDG INC",  "fbw/cockpit/KNOB_FCU_HDG_up"}},
		{15, {"HDG PUSH", "fbw/cockpit/KNOB_FCU_HDG_push"}},
		{16, {"HDG PULL", "fbw/cockpit/KNOB_FCU_HDG_pull"}},
		
		// Rotary encoders - ALT
		{17, {"ALT DEC",  "fbw/cockpit/KNOB_FCU_ALT_down"}},
		{18, {"ALT INC",  "fbw/cockpit/KNOB_FCU_ALT_up"}},
		{19, {"ALT PUSH", "fbw/cockpit/KNOB_FCU_ALT_push"}},
		{20, {"ALT PULL", "fbw/cockpit/KNOB_FCU_ALT_pull"}},
		
		// Rotary encoders - VS
		{21, {"VS DEC",  "fbw/cockpit/KNOB_FCU_UPDN_down"}},
		{22, {"VS INC",  "fbw/cockpit/KNOB_FCU_UPDN_up"}},
		{23, {"VS PUSH", "fbw/cockpit/KNOB_FCU_UPDN_push"}},
		{24, {"VS PULL", "fbw/cockpit/KNOB_FCU_UPDN_pull"}},
		
		// Inverseur ALT 100/1000
		{25, {"ALT 100",  "fbw/A32NX_FCU_ALT_INCREMENT_1000", FCUEfisDatarefType::SET_VALUE, 0.0}},
		{26, {"ALT 1000", "fbw/A32NX_FCU_ALT_INCREMENT_1000", FCUEfisDatarefType::SET_VALUE, 1.0}},
		
		// Button FD - (L'A380 a un seul bouton FD situé au centre du FCU, et non un sur chacun des Efis)
		{32, {"L_FD", "fbw/cockpit/PUSH_FCU_FD_click"}},
		
		// Button LS Efis CS
		{33, {"L_LS", "fbw/cockpit/PUSH_EFIS_CS_LS_click"}},
		
		// ND Options
		{34, {"L_CSTR",  "fbw/cockpit/PUSH_EFIS_CS_CSTR_click"}},
		{35, {"L_WPT",   "fbw/cockpit/PUSH_EFIS_CS_WPT_click"}},
		{36, {"L_VOR.D", "fbw/cockpit/PUSH_EFIS_CS_VORD_click"}},
		{37, {"L_NDB",   "fbw/cockpit/PUSH_EFIS_CS_NDB_click"}},
		{38, {"L_ARPT",  "fbw/cockpit/PUSH_EFIS_CS_ARPT_click"}},
		
		// BARO
		{39, {"L_STD PUSH",  "fbw/event/A32NX_FCU_EFIS_L_BARO_PUSH"}},
		{40, {"L_STD PULL",  "fbw/event/A32NX_FCU_EFIS_L_BARO_PULL"}},
		{41, {"L_PRESS DEC", "fbw/event/A32NX_FCU_EFIS_L_BARO_DEC"}},
		{42, {"L_PRESS INC", "fbw/event/A32NX_FCU_EFIS_L_BARO_INC"}},
		{43, {"L_inHg",      "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 1.0}},
		{44, {"L_hPa",       "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 0.0}},
		
		// ND Mode selector
		// La chaîne "dataref_d_etat,cmd_bas,cmd_haut" séparée par des virgules est interprétée par le plugin en 1 dataref et 2 cdes :
		// 1. Le plugin lit la valeur actuelle de dataref_d_etat (ex. fbw/A380X_EFIS_L_EFIS_MODE).
		// 2. Il la compare à la valeur cible (ex. 0.50 pour L_MODE NAV).
		// 3. Si elle est inférieure, il exécute cmd_haut en boucle jusqu'à atteindre 3.0 ; si elle est supérieure, il exécute cmd_bas.
		// Cette syntaxe est également utilisée pour 'ND Range' (L et R)
		{45, {"L_MODE LS",   "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{46, {"L_MODE VOR",  "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		{47, {"L_MODE NAV",  "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
		{48, {"L_MODE ARC",  "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
		{49, {"L_MODE PLAN", "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
		
		
		// ND Range selector
		{50, {"L_RANGE 10",  "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{51, {"L_RANGE 20",  "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		{52, {"L_RANGE 40",  "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
		{53, {"L_RANGE 80",  "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
		{54, {"L_RANGE 160", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
		{55, {"L_RANGE 320", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 6.0}},

		// VOR/ADF selectors
		{56, {"L_1 VOR", "custom_vor_switch:L_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{57, {"L_1 OFF", "custom_vor_switch:L_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
		{58, {"L_1 ADF", "custom_vor_switch:L_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		{59, {"L_2 VOR", "custom_vor_switch:L_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{60, {"L_2 OFF", "custom_vor_switch:L_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
		{61, {"L_2 ADF", "custom_vor_switch:L_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		
		// L'A380 dispose d'un seul bouton FD situé au centre du FCU, et plus d'un sur chacun des Efis
		{64, {"R_FD", "fbw/cockpit/PUSH_FCU_FD_click"}},
		
		// Bouton LS Efis FO
		{65, {"R_LS", "fbw/cockpit/PUSH_EFIS_FO_LS_click"}},
		
		// ND Options
		{66, {"R_CSTR",  "fbw/cockpit/PUSH_EFIS_FO_CSTR_click"}},
		{67, {"R_WPT",   "fbw/cockpit/PUSH_EFIS_FO_WPT_click"}},
		{68, {"R_VOR.D", "fbw/cockpit/PUSH_EFIS_FO_VORD_click"}},
		{69, {"R_NDB",   "fbw/cockpit/PUSH_EFIS_FO_NDB_click"}},
		{70, {"R_ARPT",  "fbw/cockpit/PUSH_EFIS_FO_ARPT_click"}},
		
		// BARO
		{71, {"R_STD PUSH",  "fbw/event/A32NX_FCU_EFIS_R_BARO_PUSH"}},
		{72, {"R_STD PULL",  "fbw/event/A32NX_FCU_EFIS_R_BARO_PULL"}},
		{73, {"R_PRESS DEC", "fbw/event/A32NX_FCU_EFIS_R_BARO_DEC"}},
		{74, {"R_PRESS INC", "fbw/event/A32NX_FCU_EFIS_R_BARO_INC"}},
		{75, {"R_inHg",      "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 1.0}},
		{76, {"R_hPa",       "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 0.0}},
		
		// ND Mode selector
		{77, {"R_MODE LS",   "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{78, {"R_MODE VOR",  "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		{79, {"R_MODE NAV",  "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
		{80, {"R_MODE ARC",  "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
		{81, {"R_MODE PLAN", "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
		
		// ND Range selector
		{82, {"L_RANGE 10",  "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{83, {"L_RANGE 20",  "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		{84, {"L_RANGE 40",  "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
		{85, {"L_RANGE 80",  "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
		{86, {"L_RANGE 160", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
		{87, {"L_RANGE 320", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 6.0}},
		
		// VOR/ADF selectors
		{88, {"R_1 VOR", "custom_vor_switch:R_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{89, {"R_1 OFF", "custom_vor_switch:R_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
		{90, {"R_1 ADF", "custom_vor_switch:R_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		{91, {"R_2 VOR", "custom_vor_switch:R_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
		{92, {"R_2 OFF", "custom_vor_switch:R_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
		{93, {"R_2 ADF", "custom_vor_switch:R_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
		
	};
	return buttons;
} // !buttonDefs()


// MÉTHODE 'updateDisplayData()' ----------------------------------------------------------------------------------------------------------
// Gére la mise à jour de l'affichage du FCUEfis
void FBWA380FCUEfisProfile::updateDisplayData(FCUDisplayData &data) {
	auto datarefManager = Dataref::getInstance();
	
	// 1. Alimentation générale avionique (validée précédemment) et test annonciateurs
	bool fcuAvail = datarefManager->getCached<bool>("sim/cockpit/electrical/avionics_on");
	data.displayEnabled = fcuAvail;
	data.displayTest = isTestMode();
	
	// 2. Points lumineux orange (Managed mode)
	data.spdManaged = datarefManager->getCached<bool>("fbw/A32NX_FCU_SPD_MANAGED_DOT");
	data.hdgManaged = datarefManager->getCached<bool>("fbw/A32NX_FCU_HDG_MANAGED_DOT");
	data.altManaged = datarefManager->getCached<bool>("fbw/A32NX_FCU_ALT_MANAGED");
	
	// 3. SPD - Fenêtre Vitesse
	data.spdMach = datarefManager->getCached<bool>("sim/cockpit/autopilot/airspeed_is_mach");
	float speed = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_SPD_MACH_VALUE");
	bool spdDashed = datarefManager->getCached<bool>("fbw/A32NX_FCU_SPD_MANAGED_DASHES");
	
	if (speed > 0 && !spdDashed) {
		std::stringstream ss;
		if (data.spdMach) {
			int machHundredths = static_cast<int>(std::round(speed * 100));
			ss << std::setfill('0') << std::setw(3) << machHundredths;
		} else {
			ss << std::setfill('0') << std::setw(3) << static_cast<int>(speed);
		}
		data.speed = ss.str();
	} else {
		data.speed = "---";
	}
	
	// 4. HDG/TRK - Fenêtre Cap / Route
	float heading = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_HDG_TRK_VALUE");
	bool hdgDashed = datarefManager->getCached<bool>("fbw/A32NX_FCU_HDG_MANAGED_DASHES");
	
	if (heading >= 0 && !hdgDashed) {
		int hdgDisplay = static_cast<int>(std::round(heading)) % 360;
		std::stringstream ss;
		ss << std::setfill('0') << std::setw(3) << hdgDisplay;
		data.heading = ss.str();
	} else {
		data.heading = "---";
	}
	
	// 5. ALT - Fenêtre Altitude
	float altitude = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_ALT_VALUE");
	if (altitude >= 0) {
		int altInt = static_cast<int>(std::round(altitude));
		std::stringstream ss;
		ss << std::setfill('0') << std::setw(5) << altInt;
		data.altitude = ss.str();
	} else {
		data.altitude = "-----";
	}
	
	// 6. V/S - Fenêtre Vitesse Verticale / Pente (V/S - FPA)
	float vs = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_VS_FPA_VALUE");
	bool vsDashed = datarefManager->getCached<bool>("fbw/A32NX_FCU_VS_MANAGED");
	
	// Mode HDG-V/S vs TRK-FPA
	data.headingTrk = datarefManager->getCached<bool>("fbw/A32NX_TRK_FPA_MODE_ACTIVE");
	data.headingHdg = !data.headingTrk;
	data.vsMode = !data.headingTrk;
	data.fpaMode = data.headingTrk;
	
	if (vsDashed) {
		data.verticalSpeed = "-----";
		data.vsSign = false;
		data.fpaComma = data.fpaMode;
	} else if (data.fpaMode) {
		// Sur FBW, en mode FPA, vérifier si la dataref vvi_dial_fpm est exprimée en centaines (ex: 600 pour 0.6) ou en dixièmes
		float fpa = (std::abs(vs) > 20.0f) ? (vs / 1000.0f) : vs;
		float absFpa = std::abs(fpa);
		int fpaTenths = static_cast<int>(std::round(absFpa * 10));
		
		std::stringstream ss;
		ss << std::setfill('0') << std::setw(2) << fpaTenths << "  ";
		data.verticalSpeed = ss.str();
		
		data.fpaComma = true;
		data.vsSign = (fpa >= 0);
	} else {
		std::stringstream ss;
		int vsInt = static_cast<int>(std::round(vs));
		int absVs = std::abs(vsInt);
		
		if (absVs % 100 == 0) {
			ss << std::setfill('0') << std::setw(2) << (absVs / 100) << "##";
		} else {
			ss << std::setfill('0') << std::setw(4) << absVs;
		}
		data.verticalSpeed = ss.str();
		
		data.vsSign = (vs >= 0);
		data.fpaComma = false;
	}
	
	data.vsIndication = data.vsMode;
	data.fpaIndication = data.fpaMode;
	data.vsVerticalLine = data.vsMode && (data.verticalSpeed != "-----");
	data.headingLat = true;
	
	
	// 7. BARO - Afficheurs EFIS (Commandant & Premier Officier)
	for (int i = 0; i < 2; i++) {
		bool isCaptain = (i == 0);
		
		int baroMode   = datarefManager->getCached<int>(isCaptain ? "fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_MODE" : "fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_MODE");
		bool isStd     = (baroMode == 0); // À inverser (== 1) si STD/QNH est inversé
		bool isBaroInHg = datarefManager->getCached<bool>(isCaptain ? "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG" : "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG");
		float baroVal  = datarefManager->getCached<float>(isCaptain ? "fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_VALUE" : "fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_VALUE");
		
		EfisDisplayValue value = {
			.displayEnabled = fcuAvail,
			.displayTest    = isTestMode(),
			.baro           = "",
			.unitIsInHg     = isBaroInHg,
			.isStd          = isStd,
		};
		
		if (!isStd && baroVal > 0) {
			std::stringstream ss;
			if (isBaroInHg) {
				// Ex: 29.92 -> "2992" (le point décimal de l'écran LCD WinCTRL est activé par unitIsInHg = true)
				int inHgHundredths = static_cast<int>(std::round(baroVal * 100.0f));
				ss << std::setfill('0') << std::setw(4) << inHgHundredths;
			} else {
				// Ex: 1013.2 -> "1013" (arrondi à l'entier le plus proche, sans décimale)
				int hPaInt = static_cast<int>(std::round(baroVal));
				ss << std::setfill('0') << std::setw(4) << hPaInt;
			}
			value.baro = ss.str();
		}
		
		if (isCaptain) {
			data.efisLeft = value;
		} else {
			data.efisRight = value;
		}
	}
	
} // !updateDisplayData


// FONCTION callback 'NavaidSyncFlightLoopCallback()' -------------------------------------------------------------------------------------
// Appelée dans 'buttonPressed()' elle permet de mettre en concordance l'affichage VOR/ADF cockpit avec la position des inverseurs WinCTRL

struct NavaidSyncTarget {
	std::string stateDataref;
	std::string clickCmd;
	int targetMode = -1;
};

static std::map<std::string, NavaidSyncTarget> g_navaidTargets;
static XPLMFlightLoopID g_navaidFlightLoop = nullptr;

static float NavaidSyncFlightLoopCallback(float inElapsedSinceLastCall,
														float inElapsedTimeSinceLastFlightLoop,
														int inCounter,
														void *inRefcon) {
	bool stillPending = false;

	for (auto &pair : g_navaidTargets) {
		auto &item = pair.second;
		if (item.targetMode < 0) continue;

		XPLMDataRef dr = XPLMFindDataRef(item.stateDataref.c_str());
		if (!dr) continue;

		int currentMode = (XPLMGetDataRefTypes(dr) & xplmType_Float)
			? static_cast<int>(std::round(XPLMGetDataf(dr)))
			: XPLMGetDatai(dr);

		if (currentMode != item.targetMode) {
			XPLMCommandRef cmd = XPLMFindCommand(item.clickCmd.c_str());
			if (cmd) {
				XPLMCommandOnce(cmd);
			}
			stillPending = true; // On revérifiera à la frame suivante si un 2e clic est nécessaire
		} else {
			item.targetMode = -1; // Position exacte atteinte !
		}
	}

	return stillPending ? -3.0f : 0.0f; // Attend 3 frames entre chaque clic pour laisser l'avion mettre à jour sa dataref

} // !NavaidSyncFlightLoopCallback()


// MÉTHODE 'buttonPressed' ----------------------------------------------------------------------------------------------------------------
// Intercepte chaque événement physique provenant du boîtier USB WinCTRL
void FBWA380FCUEfisProfile::buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) {
	
	if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
		return;
	}
	
	auto datarefManager = Dataref::getInstance();
	
	// Bloc spécifique aux VOR/ADF (synchronisation en boucle fermée frame par frame)
	if (phase == xplm_CommandBegin && button->dataref.rfind("custom_vor_switch:", 0) == 0) {
		std::string target = button->dataref.substr(std::string("custom_vor_switch:").size());
		int targetMode = static_cast<int>(button->value); // 0=OFF, 1=VOR, 2=ADF

		char sideChar = target[0];
		char numChar  = target[2];

		std::string stateDataref = std::string("fbw/A32NX_FCU_EFIS_") + sideChar + "_NAVAID_" + numChar + "_MODE";
		std::string sidePrefix   = (sideChar == 'L') ? "CS" : "FO";
		std::string btnName      = (numChar == '1')  ? "VOR" : "ADF";
		std::string clickCmd     = "fbw/cockpit/PUSH_EFIS_" + sidePrefix + "_" + btnName + "_click";

		g_navaidTargets[target] = {stateDataref, clickCmd, targetMode};

		if (!g_navaidFlightLoop) {
			XPLMCreateFlightLoop_t params = {
				sizeof(XPLMCreateFlightLoop_t),
				xplm_FlightLoop_Phase_AfterFlightModel,
				NavaidSyncFlightLoopCallback, // Passage de l'adresse de la fonction à X-Plane pour qu'il l'appelle avec ses propres 4 param
				nullptr
			};
			g_navaidFlightLoop = XPLMCreateFlightLoop(&params);
		}
		XPLMScheduleFlightLoop(g_navaidFlightLoop, -1.0f, 1);
		return;
	} // Fin de bloc VOR/ADF


	if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::SET_VALUE) {
		datarefManager->set<float>(button->dataref.c_str(), button->value);
	} else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::TOGGLE_VALUE) {
		int currentValue = datarefManager->get<int>(button->dataref.c_str());
		int newValue = currentValue ? 0 : 1;
		datarefManager->set<int>(button->dataref.c_str(), newValue);
	} else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::SET_VALUE_USING_COMMANDS) {
		std::stringstream ss(button->dataref);
		std::string item;
		std::vector<std::string> parts;
		while (std::getline(ss, item, ',')) {
			parts.push_back(item);
		}
		
		if (parts.size() >= 3) {
			auto posRef = parts[0];
			auto leftCmd = parts[1];
			auto rightCmd = parts[2];
			
			int current = datarefManager->get<int>(posRef.c_str());
			int target = static_cast<int>(button->value);
			
			if (current < target) {
				for (int i = current; i < target; i++) {
					datarefManager->executeCommand(rightCmd.c_str());
				}
			} else if (current > target) {
				for (int i = current; i > target; i--) {
					datarefManager->executeCommand(leftCmd.c_str());
				}
			}
		}
	} else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::EXECUTE_CMD_ONCE) {
		datarefManager->executeCommand(button->dataref.c_str());
	}
	
} // !buttonPressed


// MÉTHODE 'isTestMode()' -----------------------------------------------------------------------------------------------------------------
// Teste la position du switch 'Indicator Lights', à 3 positions :
// 	- 2	DIM  (Bas)	  Éclairage atténué des voyants (mode nuit)
// 	- 1	BRT  (Centre) Éclairage normal et lumineux  (mode jour)
// 	- 0	TEST (Haut)	  Allumage forcé de toutes les lumières de test
bool FBWA380FCUEfisProfile::isTestMode() {
	// Retourne 'vrai' si le commutateur est sur 'test'
	return Dataref::getInstance()->get<int>("fbw/A380X_OVHD_INTLT_ANN") == 0;
}
