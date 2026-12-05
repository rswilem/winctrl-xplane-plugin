#ifndef ROTATE_MD11_PDC_PROFILE_H
#define ROTATE_MD11_PDC_PROFILE_H

#include "pdc-aircraft-profile.h"

#include <string>

// Rotate MD-11: the side's EIS control panel and baro and minimums controls on a PDC
class RotateMD11PDCProfile : public PDCAircraftProfile {
    private:
        // The fast detent also closes the slow contact, so both are tracked
        // separately (same reasoning as the Zibo profile, issue #109).
        struct KnobState {
                const PDCButtonDef *slow = nullptr;
                const PDCButtonDef *fast = nullptr;
                float fastReleaseTime = -1.0f;
                float nextStepTime = 0.0f;
        };

        // A bearing needle selector's positions
        enum class Needle {
            Off,
            VOR,
            ADF,
        };

        // "l" or "r", the side of the cockpit the PDC works, as named in the aircraft's commands
        const std::string side;
        // The side's element in the aircraft's per-side datarefs
        const int sideIndex;
        KnobState baroKnob;
        KnobState minimumsKnob;

        // The aircraft's command for this side, e.g. "Rotate/aircraft/controls_c/baro_set_l_up"
        std::string command(const std::string &name, const std::string &suffix = "") const;
        // The side's element of an int array dataref
        int sideValue(const char *dataref) const;
        // The side's ND range in nautical miles
        int sideRange() const;
        void selectNeedle(int needle, Needle position);
        void selectBaroUnits(int hectopascals);
        void selectRange(int nauticalMiles);
        void updateBacklight();
        void knobPressed(KnobState &knob, const PDCButtonDef *button, XPLMCommandPhase phase);

    public:
        RotateMD11PDCProfile(ProductPDC *product);

        static bool IsEligible();
        const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &buttonDefs() const override;

        void update() override;
        void buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) override;
};

#endif
