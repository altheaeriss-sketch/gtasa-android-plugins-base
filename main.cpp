#include <mod/amlmod.h>
#include <mod/logger.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/game_sa/engine/Pad.h>
#include <plugin-sdk/game_sa/entity/PlayerPed.h>
#include <plugin-sdk/game_sa/entity/Vehicle.h>
#include <plugin-sdk/game_sa/other/HandlingData.h>

MYMOD(althea.driftrem, DriftRemTangan, 1.0, Althea)

// Angka drift dari handling.cfg (baris SULTAN/ELEGY)
constexpr float DRIFT_TRACTION = 0.56f;
constexpr float DRIFT_LOSS     = 0.70f;
constexpr float DRIFT_BIAS     = 0.66f;
constexpr float DRIFT_STEER    = 52.0f;
constexpr float DRIFT_COM_Z    = -0.9f;

// Dorongan putar biar langsung ngebuang belakang
constexpr float KICK_MIN_SPEED = 0.15f;  // kira-kira 27 km/jam
constexpr float KICK_POWER     = 0.0018f; // makin besar makin cepat muter
constexpr float KICK_MAX_TURN  = 0.024f; // batas putaran biar nggak gasing

static CVehicle *car = nullptr;
static tHandlingData *hand = nullptr;
static float oldTraction, oldLoss, oldBias, oldSteer, oldComZ;

// Rem tangan asli dibaca lewat hook, lalu disembunyikan dari game
static bool holding = false;

DECL_HOOK(i16, PadHandBrake, CPad *self) {
    i16 value = PadHandBrake(self);
    if (self != CPad::GetPad(0))
        return value;
    CVehicle *veh = FindPlayerVehicle(-1, false);
    holding = value && veh && veh->IsAutomobile();
    return holding ? 0 : value; // 0 = mobil tidak ngerem
}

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
    if (pad)
        pad->GetHandBrake(); // perbarui status tombol
    else
        holding = false;
    bool drift = holding && veh && veh->IsAutomobile() && veh->m_pHandlingData;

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

    if (drift) {
        float x = veh->m_vecMoveSpeed.x, y = veh->m_vecMoveSpeed.y;
        float steer = veh->m_fSteerAngle;
        float dir = steer > 0.05f ? 1.0f : (steer < -0.05f ? -1.0f : 0.0f);
        if (x * x + y * y > KICK_MIN_SPEED * KICK_MIN_SPEED && veh->m_vecTurnSpeed.z * dir < KICK_MAX_TURN)
            veh->m_vecTurnSpeed.z += KICK_POWER * dir;
    }
}

ON_MOD_LOAD() {
    logger->SetTag("DriftRemTangan");
    void *game = aml->GetLibHandle("libGTASA.so");
    HOOKSYM(PadHandBrake, game, "_ZN4CPad12GetHandBrakeEv");
    Events::gameProcessEvent += Process;
}
