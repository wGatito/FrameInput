#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <thread>

using namespace geode::prelude;

namespace {
    bool enabled = false;
    bool earlyPolling = false;
    thread_local bool polling = false;
    std::thread::id mainThread;
}

$on_mod(Loaded) {
    auto mod = Mod::get();

    mainThread = std::this_thread::get_id();

    enabled = mod->getSettingValue<bool>("enabled");
    earlyPolling = mod->getSettingValue<bool>("early-polling");

    listenForSettingChanges<bool>(
        "enabled", [](bool value) {
            enabled = value;
        }
    );

    listenForSettingChanges<bool>(
        "early-polling", [](bool value) {
            earlyPolling = value;
        }
    );
}

class $modify(FrameInputEvents, CCEGLView) {
    void pollEvents() {
        bool previous = polling;
        polling = true;

        CCEGLView::pollEvents();

        polling = previous;
    }
};

class $modify(FrameInputDirector, CCDirector) {
    void drawScene() {
        if (std::this_thread::get_id() == mainThread &&
            enabled && earlyPolling &&
            !polling && PlayLayer::get()) {

            auto view = CCEGLView::get();

            if (view && view->getWindow() &&
                view->getGameplayActive()) {

                polling = true;
                view->pollEvents();
                polling = false;
            }
        }

        CCDirector::drawScene();
    }
};
