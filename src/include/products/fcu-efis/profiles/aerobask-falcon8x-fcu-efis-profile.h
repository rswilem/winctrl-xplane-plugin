#ifndef AEROBASK_FALCON8X_FCUEFIS_PROFILE_H
#define AEROBASK_FALCON8X_FCUEFIS_PROFILE_H

#include "fcu-efis-aircraft-profile.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class AerobaskFalcon8XFCUEfisProfile : public FCUEfisAircraftProfile {
    private:
        int headingPreselectDeg = 0;
        bool headingPreselectKnown = false;
        int altitudePreselectFt = 0;
        bool altitudePreselectKnown = false;
        std::optional<int> lastAltitudeDialFt;
        bool isBaroHpaLeft = false;
        bool isBaroHpaRight = false;

        static bool isHeadingModeEngaged();
        void bindHeadingStep(const char *command, int direction);
        void bindHeadingSync();
        void syncHeadingPreselect();
        static bool isAltitudeHoldEngaged();
        void bindAltitudeStep(const char *command, int direction);
        void syncAltitudePreselect();

    public:
        AerobaskFalcon8XFCUEfisProfile(ProductFCUEfis *product);

        static bool IsEligible();

        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, FCUEfisButtonDef> &buttonDefs() const override;
        void updateDisplayData(FCUDisplayData &displayData) override;
        void buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) override;

        bool hasEfisRight() const override {
            return true;
        }

        bool hasEfisLeft() const override {
            return true;
        }
};

#endif
