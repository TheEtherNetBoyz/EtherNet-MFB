#include "graphics_tuner.hpp"

#include "button.hpp"

#include "dusk/config.hpp"
#include "dusk/logging.h"
#include "dusk/settings.h"
#include "m_Do/m_Do_audio.h"

#include <dolphin/gx/GXAurora.h>
#include <fmt/format.h>

#include <algorithm>
#include <string>
#include <type_traits>

namespace dusk::ui {
namespace {

const Rml::String kDocumentSource = R"RML(
<rml>
<head>
    <link type="text/rcss" href="res/rml/theme.rcss" />
    <link type="text/rcss" href="res/rml/tuner.rcss" />
</head>
<body>
    <tuner-root id="root">
        <graphics-tuner>
            <tuner-header>
                <tuner-title id="title" />
                <carousel-container id="carousel-container" />
            </tuner-header>
            <tuner-description id="description" />
            <tuner-divider />
            <tuner-footer id="footer" />
        </graphics-tuner>
    </tuner-root>
</body>
</rml>
)RML";

Rml::String format_internal_resolution(int value) {
    u32 width = 0;
    u32 height = 0;
    AuroraGetRenderSize(&width, &height);
    if (value <= 0) {
        return fmt::format("Auto ({}×{})", width, height);
    }
    return fmt::format("{}× ({}×{})", value, width, height);
}

Rml::String format_resampler(int value) {
    switch (static_cast<Resampler>(value)) {
    case Resampler::Bilinear:
        return "Bilinear";
    case Resampler::Area:
        return "Area";
    default:
        return "";
    }
}

Rml::String format_post_process_mode(int value) {
    switch (static_cast<BloomMode>(value)) {
    case BloomMode::Off:
        return "Off";
    case BloomMode::Classic:
        return "Classic";
    case BloomMode::Dusk:
        return "Dusklight";
    case BloomMode::Legacy:
        return "Legacy";
    default:
        return "";
    }
}

Rml::String format_times(int value) { return fmt::format("{}×", value); }

Rml::String format_percent(int value) { return fmt::format("{}%", value); }

Rml::String format_bool(int value) { return value ? "On" : "Off"; }

Rml::String format_rupee_slide_pickup_animation(int value) {
    switch (static_cast<RupeeSlidePickupAnimation>(value)) {
    case RupeeSlidePickupAnimation::Vanilla: return "Vanilla rupee hold";
    case RupeeSlidePickupAnimation::Idle: return "Idle";
    case RupeeSlidePickupAnimation::AttentionLeft: return "Attention left";
    case RupeeSlidePickupAnimation::AttentionRight: return "Attention right";
    case RupeeSlidePickupAnimation::AlternateGetItem: return "Alternate get-item hold";
    case RupeeSlidePickupAnimation::SixSeven: return "6-7 gesture";
    case RupeeSlidePickupAnimation::AlternateIdle: return "Alternate idle";
    case RupeeSlidePickupAnimation::Tired: return "Tired stance";
    case RupeeSlidePickupAnimation::Crouch: return "Crouch";
    case RupeeSlidePickupAnimation::GuardLeft: return "Guard left";
    case RupeeSlidePickupAnimation::GuardRight: return "Guard right";
    case RupeeSlidePickupAnimation::SmallGuard: return "Small guard";
    case RupeeSlidePickupAnimation::TiredGuard: return "Tired guard";
    case RupeeSlidePickupAnimation::DefensiveCrouch: return "Defensive crouch";
    case RupeeSlidePickupAnimation::PushPullReady: return "Push/pull ready";
    case RupeeSlidePickupAnimation::Crawl: return "Crawl";
    case RupeeSlidePickupAnimation::ServiceWait: return "Service wait";
    case RupeeSlidePickupAnimation::Carry: return "Carry pose";
    case RupeeSlidePickupAnimation::Talk: return "Talk";
    case RupeeSlidePickupAnimation::Holdout: return "Holdout";
    case RupeeSlidePickupAnimation::Sit: return "Sit";
    case RupeeSlidePickupAnimation::Walk: return "Walk";
    case RupeeSlidePickupAnimation::Run: return "Run";
    case RupeeSlidePickupAnimation::StepTurn: return "Step turn";
    case RupeeSlidePickupAnimation::FrontRoll: return "Front roll";
    case RupeeSlidePickupAnimation::Backflip: return "Backflip";
    case RupeeSlidePickupAnimation::Jump: return "Jump";
    case RupeeSlidePickupAnimation::JumpLand: return "Jump land";
    case RupeeSlidePickupAnimation::ShieldAttack: return "Shield attack";
    case RupeeSlidePickupAnimation::GuardBreak: return "Guard break";
    case RupeeSlidePickupAnimation::Push: return "Push";
    case RupeeSlidePickupAnimation::Pull: return "Pull";
    case RupeeSlidePickupAnimation::Throw: return "Throw";
    case RupeeSlidePickupAnimation::HeavyThrow: return "Heavy throw";
    case RupeeSlidePickupAnimation::LargePickup: return "Large pickup";
    case RupeeSlidePickupAnimation::BoomerangCatch: return "Boomerang catch";
    case RupeeSlidePickupAnimation::SlideForward: return "Slide forward";
    case RupeeSlidePickupAnimation::SlideBackward: return "Slide backward";
    case RupeeSlidePickupAnimation::GetItemStart: return "Get-item start";
    case RupeeSlidePickupAnimation::TurnBack: return "Turn back";
    case RupeeSlidePickupAnimation::PickUp: return "Pick up";
    case RupeeSlidePickupAnimation::RollJump: return "Roll jump";
    case RupeeSlidePickupAnimation::WaitWind: return "Wind idle";
    case RupeeSlidePickupAnimation::BottleDrink: return "Bottle drink";
    case RupeeSlidePickupAnimation::BottlePour: return "Bottle pour";
    case RupeeSlidePickupAnimation::GrassWhistle: return "Grass whistle";
    case RupeeSlidePickupAnimation::HawkWait: return "Hawk wait";
    case RupeeSlidePickupAnimation::CowStroke: return "Goat stroke";
    case RupeeSlidePickupAnimation::Fall: return "Fall";
    case RupeeSlidePickupAnimation::HeavyBoots: return "Heavy boots";
    case RupeeSlidePickupAnimation::SumoWait: return "Sumo stance";
    case RupeeSlidePickupAnimation::SumoWin: return "Sumo win";
    case RupeeSlidePickupAnimation::SumoShiko: return "Sumo shiko";
    case RupeeSlidePickupAnimation::IronBallWait: return "Ball and chain idle";
    case RupeeSlidePickupAnimation::CopyRodSwing: return "Dominion Rod swing";
    case RupeeSlidePickupAnimation::AlternateWait: return "Alternate wait";
    case RupeeSlidePickupAnimation::GroundStun: return "Electric stun";
    case RupeeSlidePickupAnimation::KeyCatch: return "Key catch";
    case RupeeSlidePickupAnimation::InsectWait: return "Insect wait";
    case RupeeSlidePickupAnimation::TradeItemWait: return "Trade-item wait";
    case RupeeSlidePickupAnimation::DemoKamae: return "Demo stance";
    case RupeeSlidePickupAnimation::Dive: return "Dive";
    case RupeeSlidePickupAnimation::Surprised: return "Surprised";
    case RupeeSlidePickupAnimation::LookDown: return "Look down";
    case RupeeSlidePickupAnimation::SwimWait: return "Swim idle";
    case RupeeSlidePickupAnimation::SideJumpLeft: return "Side jump left";
    case RupeeSlidePickupAnimation::SideJumpRight: return "Side jump right";
    case RupeeSlidePickupAnimation::BackJump: return "Back jump";
    case RupeeSlidePickupAnimation::RollCrash: return "Roll crash";
    case RupeeSlidePickupAnimation::CrouchStart: return "Crouch start";
    case RupeeSlidePickupAnimation::JumpStart: return "Jump start";
    case RupeeSlidePickupAnimation::CrawlStart: return "Crawl start";
    case RupeeSlidePickupAnimation::PushLight: return "Light push";
    case RupeeSlidePickupAnimation::PullLight: return "Light pull";
    case RupeeSlidePickupAnimation::SideRollLeft: return "Side roll left";
    case RupeeSlidePickupAnimation::SideRollRight: return "Side roll right";
    case RupeeSlidePickupAnimation::BottleOpen: return "Bottle open";
    case RupeeSlidePickupAnimation::LanternSwing: return "Lantern swing";
    case RupeeSlidePickupAnimation::GrassWhistleStart: return "Grass whistle start";
    case RupeeSlidePickupAnimation::HawkCatch: return "Hawk catch";
    case RupeeSlidePickupAnimation::Entrance: return "Entrance";
    case RupeeSlidePickupAnimation::Appearance: return "Appearance";
    default: return "Unknown";
    }
}

template <typename T>
int read_cvar(const ConfigVar<T>& var) {
    if constexpr (std::is_same_v<T, float>) {
        return static_cast<int>(var.getValue() * 100.0f + 0.5f);
    } else {
        return static_cast<int>(var.getValue());
    }
}

template <typename T>
void write_cvar(ConfigVar<T>& var, int value) {
    if constexpr (std::is_same_v<T, float>) {
        var.setValue(static_cast<float>(value) / 100.0f);
    } else if constexpr (std::is_same_v<T, bool>) {
        var.setValue(static_cast<bool>(value));
    } else {
        var.setValue(static_cast<T>(value));
    }
}

template <auto Var, typename Min, typename Max, typename Def>
const GraphicsSetting& bind(Min min, Max max, Def def, int step, Rml::String (*label)(int),
    bool watchSize = false) {
    static const GraphicsSetting desc{
        .min = static_cast<int>(min),
        .max = static_cast<int>(max),
        .defaultValue = static_cast<int>(def),
        .step = step,
        .watchesRenderSize = watchSize,
        .read = []() -> int { return read_cvar(Var()); },
        .write = [](int value) { write_cvar(Var(), value); },
        .label = label,
        .cvarName = []() -> const char* { return Var().getName(); },
        .isModified = []() -> bool { return Var().getValue() != Var().getDefaultValue(); },
    };
    return desc;
}

Rml::Element* create_stepped_carousel_root(Rml::Element* parent) {
    auto* doc = parent->GetOwnerDocument();
    auto root = doc->CreateElement("stepped-carousel");
    root->SetAttribute("tabindex", "0");
    return parent->AppendChild(std::move(root));
}

Rml::Element* create_stepped_carousel_arrow(
    Rml::Element* parent, const Rml::String& className, const Rml::String& label) {
    auto* button = append(parent, "button");
    button->SetClass("stepped-carousel-arrow", true);
    button->SetClass(className, true);
    append_text(button, label);
    return button;
}

void update_carousel_arrow_color(Rml::Element* arrow, bool dim) {
    const Rml::Colourb& color = Rml::Colourb(255, 255, 255, dim ? 128 : 255);
    arrow->SetProperty(Rml::PropertyId::Color, Rml::Property(color, Rml::Unit::COLOUR));
}

}  // namespace

const GraphicsSetting& GraphicsSetting::of(GraphicsOption option) {
    switch (option) {
    case GraphicsOption::InternalResolution:
        return bind<[]() -> auto& { return getSettings().game.internalResolutionScale; }>(
            0, 12, 0, 1, format_internal_resolution, true);
    case GraphicsOption::ShadowResolution:
        return bind<[]() -> auto& { return getSettings().game.shadowResolutionMultiplier; }>(
            1, 8, 1, 1, format_times);
    case GraphicsOption::Resampler:
        return bind<[]() -> auto& { return getSettings().game.resampler; }>(
            Resampler::Bilinear, Resampler::Area, Resampler::Bilinear, 1, format_resampler);
    case GraphicsOption::BloomMode:
        return bind<[]() -> auto& { return getSettings().game.bloomMode; }>(
            BloomMode::Off, BloomMode::Legacy, BloomMode::Classic, 1, format_post_process_mode);
    case GraphicsOption::BloomMultiplier:
        return bind<[]() -> auto& { return getSettings().game.bloomMultiplier; }>(
            0, 100, 100, 10, format_percent);
    case GraphicsOption::DepthOfFieldMode:
        return bind<[]() -> auto& { return getSettings().game.depthOfFieldMode; }>(
            DepthOfFieldMode::Off, DepthOfFieldMode::Dusk, DepthOfFieldMode::Classic, 1,
            format_post_process_mode);
    case GraphicsOption::TextureReplacements:
        return bind<[]() -> auto& { return getSettings().game.enableTextureReplacements; }>(
            0, 1, 0, 1, format_bool);
    }
    DuskLog.error("{} is an invalid GraphicsOption", static_cast<int>(option));
    abort();
}

SteppedCarousel::SteppedCarousel(Rml::Element* parent, Props props)
    : Component(create_stepped_carousel_root(parent)), mProps(std::move(props)) {
    mPrevElem = create_stepped_carousel_arrow(mRoot, "prev", "\uE5CB");
    mValueElem = append(mRoot, "stepped-carousel-value");
    mNextElem = create_stepped_carousel_arrow(mRoot, "next", "\uE5CC");

    listen(mPrevElem, Rml::EventId::Click,
        [this](Rml::Event&) { handle_nav_command(NavCommand::Left); });
    listen(mNextElem, Rml::EventId::Click,
        [this](Rml::Event&) { handle_nav_command(NavCommand::Right); });
    listen(mRoot, Rml::EventId::Keydown, [this](Rml::Event& event) {
        const auto cmd = map_nav_event(event);
        if (cmd != NavCommand::None && handle_nav_command(cmd)) {
            event.StopPropagation();
        }
    });
}

bool SteppedCarousel::focus() {
    return Component::focus();
}

void SteppedCarousel::update() {}

void SteppedCarousel::refresh() {
    if (mValueElem == nullptr) {
        return;
    }
    const int value = std::clamp(mProps.getValue ? mProps.getValue() : 0, mProps.min, mProps.max);
    if (mProps.formatValue) {
        set_text_content(mValueElem, mProps.formatValue(value));
    } else {
        set_text_content(mValueElem, std::to_string(value));
    }

    update_carousel_arrow_color(mPrevElem, value == mProps.min);
    update_carousel_arrow_color(mNextElem, value == mProps.max);
}

bool SteppedCarousel::handle_nav_command(NavCommand cmd) {
    if (cmd == NavCommand::Left) {
        const int value = mProps.getValue ? mProps.getValue() : 0;
        apply(std::clamp(value - mProps.step, mProps.min, mProps.max));
        return true;
    }
    if (cmd == NavCommand::Right) {
        const int value = mProps.getValue ? mProps.getValue() : 0;
        apply(std::clamp(value + mProps.step, mProps.min, mProps.max));
        return true;
    }
    return false;
}

void SteppedCarousel::apply(int value) {
    const int nextValue = std::clamp(value, mProps.min, mProps.max);
    const int currentValue =
        std::clamp(mProps.getValue ? mProps.getValue() : 0, mProps.min, mProps.max);
    if (nextValue == currentValue) {
        return;
    }
    mDoAud_seStartMenu(kSoundItemChange);
    if (mProps.onChange) {
        mProps.onChange(nextValue);
    }
}

GraphicsTuner::GraphicsTuner(GraphicsTunerProps props)
    : GraphicsTuner(std::move(props.title), std::move(props.helpText),
          GraphicsSetting::of(props.option), DocumentScope::GraphicsTuner) {}

GraphicsTuner::GraphicsTuner(Rml::String tunerTitle, Rml::String helpText,
    GraphicsSetting setting, DocumentScope scope)
    : Document(kDocumentSource, false, scope), mSetting(setting) {
    if (mDocument == nullptr) {
        return;
    }

    if (auto* title = mDocument->GetElementById("title")) {
        append_text(title, tunerTitle);
    }
    if (auto* description = mDocument->GetElementById("description")) {
        append_text(description, helpText);
    }
    if (auto* carouselParent = mDocument->GetElementById("carousel-container")) {
        mCarousel = &add_component<SteppedCarousel>(carouselParent,
            SteppedCarousel::Props{
                .min = mSetting.min,
                .max = mSetting.max,
                .step = mSetting.step,
                .getValue = [this] { return mSetting.read(); },
                .onChange = [this](int value) { mSetting.set(value); },
                .formatValue = [this](int value) { return mSetting.label(value); },
            });
    }

    if (auto* footer = mDocument->GetElementById("footer")) {
        auto& returnButton = add_component<Button>(footer, "\xE2\x86\x90 Return", "footer-button")
                                 .on_pressed([this] { pop(); });
        returnButton.root()->SetClass("return", true);
        auto& resetButton =
            add_component<Button>(footer, "Reset to default", "footer-button").on_pressed([this] {
                mDoAud_seStartMenu(kSoundItemChange);
                reset_default();
            });
        resetButton.root()->SetClass("reset", true);
    }

    if (mCarousel != nullptr) {
        if (const char* name = mSetting.cvarName()) {
            mSubscription = config::subscribe(name,
                [this](config::ConfigVarBase&, const void*) { mCarousel->refresh(); });
        }
        mCarousel->refresh();
        if (mSetting.watchesRenderSize) {
            AuroraGetRenderSize(&mLastRenderWidth, &mLastRenderHeight);
        }
    }

    // Hide document after transition completion
    mRoot = mDocument->GetElementById("root");
    listen(mRoot, Rml::EventId::Transitionend, [this](Rml::Event& event) {
        if (event.GetTargetElement() == mRoot && !mRoot->HasAttribute("open") &&
            Document::visible())
        {
            Document::hide(mPendingClose);
        }
    });
}

GraphicsTuner::~GraphicsTuner() {
    if (mSubscription != 0) {
        config::unsubscribe(mSubscription);
    }
}

void GraphicsTuner::show() {
    Document::show();
    mRoot->SetAttribute("open", "");
    mDoAud_seStartMenu(kSoundWindowOpen);
}

void GraphicsTuner::hide(bool close) {
    config::save();
    mRoot->RemoveAttribute("open");
    if (close) {
        mPendingClose = true;
        mDoAud_seStartMenu(kSoundWindowClose);
    }
}

void GraphicsTuner::update() {
    if (mSetting.watchesRenderSize && mCarousel != nullptr) {
        u32 width = 0;
        u32 height = 0;
        AuroraGetRenderSize(&width, &height);
        if (width != mLastRenderWidth || height != mLastRenderHeight) {
            mLastRenderWidth = width;
            mLastRenderHeight = height;
            mCarousel->refresh();
        }
    }
    for (const auto& component : mComponents) {
        component->update();
    }
    Document::update();
}

bool GraphicsTuner::focus() {
    for (const auto& component : mComponents) {
        if (component->focus()) {
            return true;
        }
    }
    return false;
}

bool GraphicsTuner::visible() const {
    return mRoot->HasAttribute("open");
}

bool GraphicsTuner::handle_nav_command(Rml::Event& event, NavCommand cmd) {
    if (cmd == NavCommand::Cancel) {
        pop();
        return true;
    }

    if (mCarousel && mCarousel->handle_nav_command(cmd)) {
        return true;
    }

    return Document::handle_nav_command(event, cmd);
}

void GraphicsTuner::reset_default() {
    mSetting.set(mSetting.defaultValue);
}

RupeeSlideAnimationTuner::RupeeSlideAnimationTuner()
    : GraphicsTuner("Pickup Slide Animation",
          "Changes Link's holding pose during the pickup slide only. Vanilla preserves the "
          "original rupee-holding animation.",
          GraphicsSetting{
              .min = static_cast<int>(RupeeSlidePickupAnimation::Vanilla),
              .max = static_cast<int>(RupeeSlidePickupAnimation::Appearance),
              .defaultValue = static_cast<int>(RupeeSlidePickupAnimation::Vanilla),
              .step = 1,
              .watchesRenderSize = false,
              .read = []() -> int {
                  return static_cast<int>(
                      getSettings().game.rupeeSlidePickupAnimation.getValue());
              },
              .write = [](int value) {
                  getSettings().game.rupeeSlidePickupAnimation.setValue(
                      static_cast<RupeeSlidePickupAnimation>(value));
              },
              .label = format_rupee_slide_pickup_animation,
              .cvarName = []() -> const char* {
                  return getSettings().game.rupeeSlidePickupAnimation.getName();
              },
              .isModified = []() -> bool {
                  const auto& setting = getSettings().game.rupeeSlidePickupAnimation;
                  return setting.getValue() != setting.getDefaultValue();
              },
          },
          DocumentScope::RupeeSlideAnimationTuner) {}

}  // namespace dusk::ui
