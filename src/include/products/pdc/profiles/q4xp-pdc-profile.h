#ifndef Q4XP_PDC_PROFILE_H
#define Q4XP_PDC_PROFILE_H

#include "pdc-aircraft-profile.h"

#include <string>

class Q4XPPDCProfile : public PDCAircraftProfile {
    private:
        struct KnobState {
                const PDCButtonDef *slow = nullptr;
                const PDCButtonDef *fast = nullptr;
                float lastCommandTime = 0.0f;
                float fastReleaseTime = -1.0f;
                float fastRepeatInterval = 0.1f;
        };

        KnobState baroKnob;
        KnobState minimumsKnob;
        int lastRangePosition = -1;

        void knobPressed(KnobState &knob, const PDCButtonDef *button, XPLMCommandPhase phase);
        void stepRange(const PDCButtonDef *button);

    public:
        Q4XPPDCProfile(ProductPDC *product);

        static bool IsEligible();
        const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &buttonDefs() const override;

        void update() override;
        void buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) override;
};

#endif
