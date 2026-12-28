#include "rupee_editor.hpp"

#include "Z2AudioLib/Z2SeMgr.h"
#include "dusk/config.hpp"
#include "dusk/settings.h"
#include "dusk/speedrun.h"
#include "m_Do/m_Do_audio.h"

#include <fmt/format.h>

#include <algorithm>
#include <array>
#include <cstdlib>

namespace dusk::ui {
namespace {

const Rml::String kDocumentSource = R"RML(
<rml>
<head>
    <link type="text/rcss" href="res/rml/theme.rcss" />
    <link type="text/rcss" href="res/rml/rupee_editor.rcss" />
</head>
<body>
    <rupee-panel id="panel">
        <rupee-tabs>
            <button id="tab-0">Main Rupee</button>
            <button id="tab-1">Second Rupee</button>
        </rupee-tabs>
        <rupee-page id="page-0" />
        <rupee-page id="page-1" />
        <button id="hands">6-7 Preset: One in Each Hand</button>
        <rupee-hint>Changes show while Link holds up the rupee.</rupee-hint>
        <rupee-footer>
            <button id="reset">Reset</button>
            <button id="done" class="primary">Done</button>
        </rupee-footer>
    </rupee-panel>
</body>
</rml>
)RML";

struct ColorChoice {
    const char* name;
    const char* color;
};

constexpr std::array kColors = {
    ColorChoice{"Same as pickup", nullptr},
    ColorChoice{"Green", "#3fcf55"},
    ColorChoice{"Blue", "#4a86ff"},
    ColorChoice{"Yellow", "#f2d43a"},
    ColorChoice{"Red", "#e5403c"},
    ColorChoice{"Purple", "#a857e6"},
    ColorChoice{"Orange", "#f58a2c"},
    ColorChoice{"Silver", "#d5dbe2"},
};

constexpr std::array kPlaces = {
    "Normal spot",
    "Left hand",
    "Right hand",
    "Above head",
    "Stays in place",
};

constexpr int kOffsetLimit = 500;

Rml::String direction_text(int value, const char* negative, const char* positive) {
    if (value == 0) {
        return "0";
    }
    return fmt::format("{} {}", value < 0 ? negative : positive, std::abs(value));
}

template <typename T>
void step_enum(ConfigVar<T>& var, int direction, int count) {
    const int value = static_cast<int>(var.getValue());
    var.setValue(static_cast<T>((value + direction + count) % count));
}

}  // namespace

RupeeEditor::RupeeEditor()
    : Document(kDocumentSource, false, DocumentScope::RupeeSlideRupeeSettings) {
    if (mDocument == nullptr) {
        return;
    }
    mPanel = mDocument->GetElementById("panel");
    mHandsButton = mDocument->GetElementById("hands");
    mResetButton = mDocument->GetElementById("reset");
    mDoneButton = mDocument->GetElementById("done");
    listen(mHandsButton, Rml::EventId::Click, [this](Rml::Event&) { place_in_hands(); });
    listen(mResetButton, Rml::EventId::Click, [this](Rml::Event&) { reset_tab(); });
    listen(mDoneButton, Rml::EventId::Click, [this](Rml::Event&) { close(); });

    for (int i = 0; i < 2; ++i) {
        mTabs[i].button = mDocument->GetElementById(fmt::format("tab-{}", i));
        mTabs[i].page = mDocument->GetElementById(fmt::format("page-{}", i));
        build_tab(i);
        listen(mTabs[i].button, Rml::EventId::Click, [this, i](Rml::Event&) { select_tab(i); });
    }
    select_tab(0);
}

void RupeeEditor::build_tab(int index) {
    auto& tab = mTabs[index];
    auto& game = getSettings().game;
    const bool second = index == 1;

    const auto addRow = [&](const char* label, Row row) {
        const size_t rowIndex = tab.rows.size();
        row.root = append(tab.page, "rupee-row");
        append_text(append(row.root, "rupee-label"), label);
        auto* previous = append(row.root, "rupee-arrow");
        append_text(previous, "\uE5CB");
        auto* box = append(row.root, "rupee-value");
        if (row.color) {
            row.swatch = append(box, "rupee-swatch");
        }
        row.value = append(box, "rupee-text");
        auto* next = append(row.root, "rupee-arrow");
        append_text(next, "\uE5CC");
        listen(previous, Rml::EventId::Click,
            [this, rowIndex](Rml::Event&) { change_row(rowIndex, -1); });
        listen(
            next, Rml::EventId::Click, [this, rowIndex](Rml::Event&) { change_row(rowIndex, 1); });
        listen(row.root, Rml::EventId::Click,
            [this, rowIndex](Rml::Event&) { focus_item(static_cast<int>(rowIndex)); });
        tab.rows.push_back(std::move(row));
    };

    auto& place =
        second ? game.rupeeSlideRupeeDuplicateAttachment : game.rupeeSlideRupeeAttachment;
    auto& enabled =
        second ? game.rupeeSlideRupeeDuplicateEnabled : game.rupeeSlideRupeeTransformEnabled;
    tab.inLeftHand = [&place] {
        return place.getValue() == RupeeSlideRupeeAttachment::LeftHand;
    };
    tab.enabled = [&enabled] { return enabled.getValue(); };
    addRow(second ? "Show" : "Customize",
        {
            .isToggle = true,
            .confirmCycles = true,
            .change = [&enabled](int) { enabled.setValue(!enabled.getValue()); },
            .text = [&enabled]() -> Rml::String { return enabled.getValue() ? "On" : "Off"; },
        });

    auto& model = second ? game.rupeeSlideRupeeDuplicateModel : game.rupeeSlideRupeeModel;
    addRow("Color",
        {
            .confirmCycles = true,
            .change = [&model](int d) { step_enum(model, d, static_cast<int>(kColors.size())); },
            .reset = [&model] { model.setValue(model.getDefaultValue()); },
            .text = [&model]() -> Rml::String {
                return kColors[static_cast<size_t>(model.getValue())].name;
            },
            .color = [&model] { return kColors[static_cast<size_t>(model.getValue())].color; },
        });

    addRow("Place",
        {
            .confirmCycles = true,
            .change = [&place](int d) { step_enum(place, d, static_cast<int>(kPlaces.size())); },
            .reset = [&place] { place.setValue(place.getDefaultValue()); },
            .text = [&place]() -> Rml::String {
                return kPlaces[static_cast<size_t>(place.getValue())];
            },
        });

    const auto addOffset = [&](const char* label, ConfigVar<int>& var, const char* negative,
                               const char* positive) {
        addRow(label, {
                          .change =
                              [&var](int d) {
                                  var.setValue(std::clamp(
                                      var.getValue() + d, -kOffsetLimit, kOffsetLimit));
                              },
                          .reset = [&var] { var.setValue(var.getDefaultValue()); },
                          .text = [&var, negative, positive] {
                              return direction_text(var.getValue(), negative, positive);
                          },
                      });
    };
    // Link faces the camera during the pickup, so his left is the right side of the screen.
    addOffset("Left / Right",
        second ? game.rupeeSlideRupeeDuplicateOffsetX : game.rupeeSlideRupeeOffsetX, "Left",
        "Right");
    addOffset("Up / Down",
        second ? game.rupeeSlideRupeeDuplicateOffsetY : game.rupeeSlideRupeeOffsetY, "Down", "Up");
    addOffset("Near / Far",
        second ? game.rupeeSlideRupeeDuplicateOffsetZ : game.rupeeSlideRupeeOffsetZ, "Far",
        "Near");

    addRow("Size",
        {
            .change =
                [&var = second ? game.rupeeSlideRupeeDuplicateScale : game.rupeeSlideRupeeScale](
                    int d) { var.setValue(std::clamp(var.getValue() + d * 5, 10, 500)); },
            .reset =
                [&var = second ? game.rupeeSlideRupeeDuplicateScale : game.rupeeSlideRupeeScale] {
                    var.setValue(var.getDefaultValue());
                },
            .text =
                [&var = second ? game.rupeeSlideRupeeDuplicateScale : game.rupeeSlideRupeeScale] {
                    return fmt::format("{}%", var.getValue());
                },
        });

    const auto addRotation = [&](const char* label, ConfigVar<int>& var) {
        addRow(label, {
                          .change =
                              [&var](int d) { var.setValue((var.getValue() + d * 5 + 360) % 360); },
                          .reset = [&var] { var.setValue(var.getDefaultValue()); },
                          .text = [&var] { return fmt::format("{}\u00B0", var.getValue()); },
                      });
    };
    addRotation("Tilt",
        second ? game.rupeeSlideRupeeDuplicateRotationX : game.rupeeSlideRupeeRotationX);
    addRotation("Turn",
        second ? game.rupeeSlideRupeeDuplicateRotationY : game.rupeeSlideRupeeRotationY);
    addRotation("Roll",
        second ? game.rupeeSlideRupeeDuplicateRotationZ : game.rupeeSlideRupeeRotationZ);
}

bool RupeeEditor::row_disabled(const Row& row) const {
    return speedrun::isActive() || (!row.isToggle && !mTabs[mActiveTab].enabled());
}

void RupeeEditor::change_row(size_t index, int direction) {
    auto& row = mTabs[mActiveTab].rows[index];
    if (row_disabled(row)) {
        return;
    }
    row.change(direction);
    mDoAud_seStartMenu(kSoundItemChange);
}

void RupeeEditor::reset_tab() {
    if (speedrun::isActive()) {
        return;
    }
    for (auto& row : mTabs[mActiveTab].rows) {
        if (row.reset) {
            row.reset();
        }
    }
    mDoAud_seStartMenu(kSoundItemChange);
}

// Puts one rupee in each of Link's palms for the 6-7 gesture. Colors, sizes and angles are kept.
void RupeeEditor::place_in_hands() {
    if (speedrun::isActive()) {
        return;
    }
    auto& game = getSettings().game;
    game.rupeeSlideRupeeTransformEnabled.setValue(true);
    game.rupeeSlideRupeeAttachment.setValue(RupeeSlideRupeeAttachment::RightHand);
    game.rupeeSlideRupeeDuplicateEnabled.setValue(true);
    game.rupeeSlideRupeeDuplicateAttachment.setValue(RupeeSlideRupeeAttachment::LeftHand);
    for (auto* offset : {&game.rupeeSlideRupeeOffsetX, &game.rupeeSlideRupeeOffsetY,
             &game.rupeeSlideRupeeOffsetZ, &game.rupeeSlideRupeeDuplicateOffsetX,
             &game.rupeeSlideRupeeDuplicateOffsetY, &game.rupeeSlideRupeeDuplicateOffsetZ})
    {
        offset->setValue(0);
    }
    game.rupeeSlidePickupAnimation.setValue(RupeeSlidePickupAnimation::SixSeven);
    mDoAud_seStartMenu(kSoundItemChange);
}

void RupeeEditor::select_tab(int index) {
    mActiveTab = index;
    for (int i = 0; i < 2; ++i) {
        mTabs[i].button->SetClass("active", i == index);
        mTabs[i].page->SetClass("active", i == index);
    }
    focus_item(0);
}

void RupeeEditor::update() {
    if (mDocument != nullptr) {
        // Link faces the camera, so keep the panel off the side his left hand is on.
        mPanel->SetClass("left", mTabs[mActiveTab].inLeftHand());
        for (auto& row : mTabs[mActiveTab].rows) {
            const auto text = row.text();
            if (text != row.shownText) {
                row.shownText = text;
                set_text_content(row.value, text);
                if (row.swatch != nullptr) {
                    const char* color = row.color();
                    row.swatch->SetClass("hidden", color == nullptr);
                    if (color != nullptr) {
                        row.swatch->SetProperty("background-color", color);
                    }
                }
            }
            row.root->SetClass("disabled", row_disabled(row));
        }
    }
    Document::update();
}

// Items are the rows from top to bottom, followed by the preset, Reset and Done.
int RupeeEditor::focused_item() const {
    auto* context = mDocument->GetContext();
    const auto* focused = context != nullptr ? context->GetFocusElement() : nullptr;
    const auto& rows = mTabs[mActiveTab].rows;
    for (; focused != nullptr; focused = focused->GetParentNode()) {
        for (size_t i = 0; i < rows.size(); ++i) {
            if (rows[i].root == focused) {
                return static_cast<int>(i);
            }
        }
        if (focused == mHandsButton) {
            return static_cast<int>(rows.size());
        }
        if (focused == mResetButton) {
            return static_cast<int>(rows.size()) + 1;
        }
        if (focused == mDoneButton) {
            return static_cast<int>(rows.size()) + 2;
        }
    }
    return -1;
}

void RupeeEditor::focus_item(int index) {
    const auto& rows = mTabs[mActiveTab].rows;
    const int rowCount = static_cast<int>(rows.size());
    auto* element = index < rowCount        ? rows[index].root
                    : index == rowCount     ? mHandsButton
                    : index == rowCount + 1 ? mResetButton
                                            : mDoneButton;
    element->Focus(true);
}

bool RupeeEditor::focus() {
    if (mDocument == nullptr) {
        return false;
    }
    focus_item(0);
    return true;
}

bool RupeeEditor::handle_nav_command(Rml::Event& event, NavCommand cmd) {
    if (mDocument == nullptr) {
        return Document::handle_nav_command(event, cmd);
    }
    const int rowCount = static_cast<int>(mTabs[mActiveTab].rows.size());
    const int item = focused_item();
    const int footer = rowCount + 1;
    const bool onRow = item >= 0 && item < rowCount;
    switch (cmd) {
    case NavCommand::Up:
    case NavCommand::Down: {
        // Reset and Done share the last line.
        const int next = item < 0                  ? 0
                         : cmd == NavCommand::Down ? (item >= footer ? 0 : item + 1)
                         : item > footer           ? rowCount
                         : item == 0               ? footer + 1
                                                   : item - 1;
        focus_item(next);
        mDoAud_seStartMenu(kSoundItemFocus);
        return true;
    }
    case NavCommand::Left:
    case NavCommand::Right:
        if (onRow) {
            change_row(static_cast<size_t>(item), cmd == NavCommand::Right ? 1 : -1);
        } else if (item >= footer) {
            focus_item(cmd == NavCommand::Right ? footer + 1 : footer);
            mDoAud_seStartMenu(kSoundItemFocus);
        }
        return true;
    case NavCommand::Next:
    case NavCommand::Previous:
        select_tab(1 - mActiveTab);
        mDoAud_seStartMenu(kSoundItemFocus);
        return true;
    case NavCommand::Confirm:
        if (onRow) {
            if (mTabs[mActiveTab].rows[static_cast<size_t>(item)].confirmCycles) {
                change_row(static_cast<size_t>(item), 1);
            }
        } else if (item == rowCount) {
            place_in_hands();
        } else if (item == footer) {
            reset_tab();
        } else if (item == footer + 1) {
            close();
        }
        return true;
    case NavCommand::Cancel:
        close();
        return true;
    default:
        return Document::handle_nav_command(event, cmd);
    }
}

void RupeeEditor::close() {
    mDoAud_seStartMenu(kSoundWindowClose);
    pop();
}

void RupeeEditor::hide(bool close) {
    config::save();
    Document::hide(close);
}

}  // namespace dusk::ui
