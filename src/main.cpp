#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

static Mod* getCBFMod() {
    return Loader::get()->getLoadedMod("syzzi.click_between_frames");
}

static bool isShipOnlyActive() {
    return Mod::get()->getSettingValue<bool>("for-ship-only");
}

// true = CBF active (soft-toggle = false)
// false = CBF disabled (soft-toggle = true)
static void setCBFState(bool enableCBF) {
    if (!isShipOnlyActive()) return;

    if (auto cbf = getCBFMod()) {
        cbf->setSettingValue<bool>("soft-toggle", !enableCBF);
    }
}

static void syncWithCurrentPlayers(PlayLayer* playLayer) {
    if (!playLayer || !isShipOnlyActive()) return;

    bool inShip = false;
    if (playLayer->m_player1 && playLayer->m_player1->m_isShip) {
        inShip = true;
    }
    if (playLayer->m_player2 && playLayer->m_player2->m_isShip) {
        inShip = true;
    }

    setCBFState(inShip);
}

$on_mod(Loaded) {
    // Always default "For Ship Only?" to ON upon launch
    Mod::get()->setSettingValue<bool>("for-ship-only", true);
    setCBFState(false);

    // If toggled off mid-session, turn CBF back on normally
    listenForSettingChanges<bool>("for-ship-only", [](bool enabled) {
        if (auto cbf = getCBFMod()) {
            if (!enabled) {
                cbf->setSettingValue<bool>("soft-toggle", false);
            } else if (auto pl = PlayLayer::get()) {
                syncWithCurrentPlayers(pl);
            } else {
                cbf->setSettingValue<bool>("soft-toggle", true);
            }
        }
    });
}

class $modify(ShipCBFPlayer, PlayerObject) {
    void toggleFlyMode(bool enable, bool noEffects) {
        PlayerObject::toggleFlyMode(enable, noEffects);

        if (auto pl = PlayLayer::get()) {
            if (this == pl->m_player1 || this == pl->m_player2) {
                syncWithCurrentPlayers(pl);
            }
        }
    }
};

class $modify(ShipCBFPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        syncWithCurrentPlayers(this);
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        syncWithCurrentPlayers(this);
    }

    void onQuit() {
        setCBFState(false);
        PlayLayer::onQuit();
    }
};