#ifndef AEROBASK_FALCON8X_PDC_PROFILE_H
#define AEROBASK_FALCON8X_PDC_PROFILE_H

#include "pdc-aircraft-profile.h"

class AerobaskFalcon8XPDCProfile : public PDCAircraftProfile {
    public:
        AerobaskFalcon8XPDCProfile(ProductPDC *product);

        static bool IsEligible();
        const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &buttonDefs() const override;

        void update() override;
        void buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) override;
};

#endif
