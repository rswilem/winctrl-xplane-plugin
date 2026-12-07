#ifndef ROTATE_MD11_RMP_PROFILE_H
#define ROTATE_MD11_RMP_PROFILE_H

#include "rmp-aircraft-profile.h"

#include <string>
#include <vector>

// Rotate MD-11: one of its three radio control panels on an RMP
class RotateMD11RMPProfile : public RMPAircraftProfile {
    private:
        // The aircraft's names for the radios a panel selects, in the order of its select buttons
        static constexpr const char *kRadios[] = {"vhf1", "vhf2", "vhf3", "hf1", "hf2"};

        // "Rotate/aircraft/controls/radio_1_" and so on, the start of the panel's datarefs
        const std::string panel;
        std::vector<std::string> datarefs;
        std::unordered_map<uint16_t, RMPButtonDef> buttons;

        // The radio the panel has selected, as named in kRadios, or empty when none is
        std::string selectedRadio() const;
        void updateBacklight();
        void updateLeds();

    public:
        RotateMD11RMPProfile(ProductRMP *product);

        static bool IsEligible();
        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, RMPButtonDef> &buttonDefs() const override;

        void buttonPressed(const RMPButtonDef *button, XPLMCommandPhase phase) override;

        void updateDisplays() override;
};

#endif
