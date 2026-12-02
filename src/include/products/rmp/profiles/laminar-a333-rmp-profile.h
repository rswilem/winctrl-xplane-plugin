#ifndef LAMINAR_A333_RMP_PROFILE_H
#define LAMINAR_A333_RMP_PROFILE_H

#include "rmp-aircraft-profile.h"

#include <string>
#include <vector>

class LaminarA333RMPProfile : public RMPAircraftProfile {
    private:
        std::vector<std::string> _displayDatarefs;
        std::string panelSide;
        std::string powerDataref;

        std::string commandRef(const char *name) const;
        std::string statusRef(const char *name) const;
        std::string annunRef(const char *name) const;
        bool isPowered() const;
        void updateBacklight();

    public:
        LaminarA333RMPProfile(ProductRMP *product);

        static bool IsEligible();

        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, RMPButtonDef> &buttonDefs() const override;

        void buttonPressed(const RMPButtonDef *button, XPLMCommandPhase phase) override;

        void updateDisplays() override;
};

#endif
