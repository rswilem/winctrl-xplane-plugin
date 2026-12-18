#ifndef MAGKNIGHT787_FCU_EFIS_PROFILE_H
#define MAGKNIGHT787_FCU_EFIS_PROFILE_H

#include "fcu-efis-aircraft-profile.h"

#include <string>
#include <unordered_map>
#include <vector>

class Magknight787FCUEfisProfile : public FCUEfisAircraftProfile {
    private:
        std::vector<std::string> datarefs;
        int aircraftBaroStdTypes[2] = {0, 0};
        int aircraftBaroUnitTypes[2] = {0, 0};
        bool baroIsHpa[2] = {false, false};

        bool isPowered();
        int readAircraftSlot(const char *ref, int types, int side, bool cached);
        void writeAircraftSlot(const char *ref, int types, int side, int value);
        bool baroUnitIsHpa(int side);
        bool baroIsStd(int side);
        void toggleStd(int side);
        void setBaroUnit(int side, bool hpa);
        void adjustBaro(int side, bool increase);
        void selectRange(const char *dataref, int rangeNm);
        void toggleStations(bool copilot);

    public:
        Magknight787FCUEfisProfile(ProductFCUEfis *product);

        static bool IsEligible();

        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, FCUEfisButtonDef> &buttonDefs() const override;
        void updateDisplayData(FCUDisplayData &data) override;

        bool hasEfisLeft() const override {
            return true;
        }

        bool hasEfisRight() const override {
            return true;
        }

        void buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) override;
};

#endif
