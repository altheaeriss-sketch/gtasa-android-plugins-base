#include <mod/amlmod.h>
#include <mod/logger.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/game_sa/engine/Pad.h>
#include <plugin-sdk/game_sa/entity/PlayerPed.h>
#include <plugin-sdk/game_sa/entity/Vehicle.h>
#include <plugin-sdk/game_sa/other/HandlingData.h>

MYMOD(althea.driftrem, DriftRemTangan, 1.0, Althea)

// Angka drift dari handling.cfg (baris SULTAN/ELEGY)
constexpr float DRIFT_TRACTION = 0.49f;
constexpr float DRIFT_LOSS     = 0.75f;
constexpr float DRIFT_BIAS     = 0.64f;
constexpr float DRIFT_STEER    = 65.0f;
constexpr float DRIFT_COM_Z    = -0.9f;

static CVehicle *car = nullptr;
static tHandlingData *hand = nullptr;
static float oldTraction, oldLoss, oldBias, oldSteer, oldComZ;

static void Restore(CVehicle *current) {
    if (!hand)
        return;
    hand->m_fTractionMultiplier = oldTraction;
    hand->m_fTractionLoss = oldLoss;
    hand->m_fTractionBias = oldBias;
    hand->m_fSteeringLock = oldSteer;
    // Mobil lama cuma disentuh kalau masih dinaiki (pointernya pasti valid)
    if (current == car)
        car->m_vecCentreOfMass.z = oldComZ;
    hand = nullptr;
    car = nullptr;
}

static void Process() {
    CVehicle *veh = FindPlayerVehicle(-1, false);
    CPad *pad = CPad::GetPad(0);
    bool drift = veh && veh->IsAutomobile() && pad && veh->m_pHandlingData && pad->GetHandBrake();

    if (hand && (!drift || veh != car))
        Restore(veh);

    if (drift && !hand) {
        car = veh;
        hand = veh->m_pHandlingData;
        oldTraction = hand->m_fTractionMultiplier;
        oldLoss = hand->m_fTractionLoss;
        oldBias = hand->m_fTractionBias;
        oldSteer = hand->m_fSteeringLock;
        oldComZ = car->m_vecCentreOfMass.z;

        hand->m_fTractionMultiplier = DRIFT_TRACTION;
        hand->m_fTractionLoss = DRIFT_LOSS;
        hand->m_fTractionBias = DRIFT_BIAS;
        hand->m_fSteeringLock = DRIFT_STEER;
        car->m_vecCentreOfMass.z = DRIFT_COM_Z;
    }
}

ON_MOD_LOAD() {
    logger->SetTag("DriftRemTangan");
    Events::gameProcessEvent += Process;
}
