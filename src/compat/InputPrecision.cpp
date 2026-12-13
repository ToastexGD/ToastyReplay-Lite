#include "InputPrecision.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/GameManager.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

using namespace geode::prelude;

static constexpr auto CbfModId = "syzzi.click_between_frames";
static constexpr auto CbfDisableSetting = "soft-toggle";
static constexpr auto CompatibilitySetting = "disable-input-precision";
static constexpr auto StepsFlag = "restore-click-between-steps";
static constexpr auto FramesFlag = "restore-click-between-frames";

static bool s_active = false;
static bool s_restoreSteps = false;
static bool s_restoreFrames = false;

static void setClickBetweenSteps(bool value) {
    auto manager = GameManager::get();
    if (!manager) {
        return;
    }
    manager->setGameVariable(GameVar::ClickBetweenSteps, value);
    if (auto layer = PlayLayer::get()) {
        layer->m_clickBetweenSteps = value;
    }
}

static void setClickBetweenFramesOff(bool value) {
    if (auto cbf = Loader::get()->getLoadedMod(CbfModId)) {
        cbf->setSettingValue<bool>(CbfDisableSetting, value);
    }
}

static void rememberSession() {
    Mod::get()->setSavedValue<bool>(StepsFlag, s_restoreSteps);
    Mod::get()->setSavedValue<bool>(FramesFlag, s_restoreFrames);
    if (auto saved = Mod::get()->saveData(); !saved) {
        log::warn("could not save the input precision flags: {}", saved.unwrapErr());
    }
}

static void forgetSession() {
    Mod::get()->setSavedValue<bool>(StepsFlag, false);
    Mod::get()->setSavedValue<bool>(FramesFlag, false);
}

namespace toasty::compat {
    void beginSession() {
        if (s_active || !Mod::get()->getSettingValue<bool>(CompatibilitySetting)) {
            return;
        }
        s_active = true;

        auto manager = GameManager::get();
        s_restoreSteps = manager && manager->getGameVariable(GameVar::ClickBetweenSteps);
        if (s_restoreSteps) {
            setClickBetweenSteps(false);
        }

        s_restoreFrames = false;
        if (auto cbf = Loader::get()->getLoadedMod(CbfModId);
            cbf && !cbf->getSettingValue<bool>(CbfDisableSetting)) {
            cbf->setSettingValue<bool>(CbfDisableSetting, true);
            s_restoreFrames = true;
        }

        rememberSession();
    }

    void syncSession() {
        if (!s_active) {
            return;
        }
        auto manager = GameManager::get();
        auto layer = PlayLayer::get();
        if ((manager && manager->getGameVariable(GameVar::ClickBetweenSteps)) ||
            (layer && layer->m_clickBetweenSteps)) {
            setClickBetweenSteps(false);
        }
        if (auto cbf = Loader::get()->getLoadedMod(CbfModId);
            cbf && !cbf->getSettingValue<bool>(CbfDisableSetting)) {
            cbf->setSettingValue<bool>(CbfDisableSetting, true);
        }
    }

    void endSession() {
        if (!s_active) {
            return;
        }
        s_active = false;

        if (s_restoreSteps) {
            setClickBetweenSteps(true);
            s_restoreSteps = false;
        }

        if (s_restoreFrames) {
            setClickBetweenFramesOff(false);
            s_restoreFrames = false;
        }

        forgetSession();
    }
}

$on_game(Loaded) {
    if (Mod::get()->getSavedValue<bool>(StepsFlag, false)) {
        setClickBetweenSteps(true);
    }
    if (Mod::get()->getSavedValue<bool>(FramesFlag, false)) {
        setClickBetweenFramesOff(false);
    }
    forgetSession();
}
