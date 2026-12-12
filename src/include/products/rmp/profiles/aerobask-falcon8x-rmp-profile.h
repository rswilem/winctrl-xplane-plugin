#ifndef AEROBASK_FALCON8X_RMP_PROFILE_H
#define AEROBASK_FALCON8X_RMP_PROFILE_H

#include "rmp-aircraft-profile.h"

#include <string>
#include <vector>

class AerobaskFalcon8XRMPProfile : public RMPAircraftProfile {
    private:
        int selectedCom = 1; // 1 = VHF1, 2 = VHF2

        void selectCom(int com);

    public:
        AerobaskFalcon8XRMPProfile(ProductRMP *product);

        static bool IsEligible();
        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, RMPButtonDef> &buttonDefs() const override;

        void buttonPressed(const RMPButtonDef *button, XPLMCommandPhase phase) override;

        void updateDisplays() override;
};

#endif
