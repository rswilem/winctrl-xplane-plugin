#ifndef FELIS_742_FMC_PROFILE_H
#define FELIS_742_FMC_PROFILE_H

#include "fmc-aircraft-profile.h"

#include <string>
#include <chrono>
#include <optional>

class Felis742FMCProfile : public FMCAircraftProfile {
    private:
        // The Felis has two CDUs; the first officer's drives the second one
        bool usesSecondCDU() const;
        bool fuelProgressActive = false;
        std::chrono::steady_clock::time_point fuelSampleTime{};
        double fuelKg = -1, flowKgSec = -1;
        std::string previousTo, lastRecordedWaypoint;
        std::optional<int> previousMinutes;
        std::optional<double> lastRecordedFuel;

    public:
        Felis742FMCProfile(ProductFMC *product);

        static bool IsEligible();

        const std::vector<std::string> &displayDatarefs() const override;
        const std::vector<FMCButtonDef> &buttonDefs() const override;
        const std::unordered_map<FMCKey, const FMCButtonDef *> &buttonKeyMap() const override;
        const std::map<char, FMCTextColor> &colorMap() const override;
        void mapCharacter(std::vector<uint8_t> *buffer, uint8_t character, bool isFontSmall) override;
        bool needsPeriodicDisplayRefresh() const override;
        void updatePage(std::vector<std::vector<char>> &page) override;
        void buttonPressed(const FMCButtonDef *button, XPLMCommandPhase phase) override;
};

#endif
