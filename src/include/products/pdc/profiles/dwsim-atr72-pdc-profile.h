#ifndef DWSIM_ATR72_PDC_PROFILE_H
#define DWSIM_ATR72_PDC_PROFILE_H

#include "pdc-aircraft-profile.h"

#include <string>

class DWSimATR72PDCProfile : public PDCAircraftProfile {
    private:
        const PDCButtonDef *baroSlow = nullptr;
        const PDCButtonDef *baroFast = nullptr;
        float baroLastCommandTime = 0.0f;
        float baroFastReleaseTime = -1.0f;

        void baroPressed(const PDCButtonDef *button, XPLMCommandPhase phase);

    public:
        DWSimATR72PDCProfile(ProductPDC *product);

        static bool IsEligible();
        const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &buttonDefs() const override;

        void update() override;
        void buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) override;
};

#endif
