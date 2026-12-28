#include "slide_message_editor.hpp"

#include "touch_controls_common.hpp"

#include "Z2AudioLib/Z2SeMgr.h"
#include "dusk/config.hpp"
#include "dusk/settings.h"
#include "m_Do/m_Do_audio.h"

#include <aurora/rmlui.hpp>

#include <algorithm>

namespace dusk::ui {
namespace {

constexpr float kNudgePercent = 1.0f;

const Rml::String kDocumentSource = R"RML(
<rml>
<head>
    <link type="text/rcss" href="res/rml/theme.rcss" />
    <link type="text/rcss" href="res/rml/slide_message.rcss" />
    <link type="text/rcss" href="res/rml/slide_message_editor.rcss" />
</head>
<body id="root">
    <editor-panel>
        <editor-hint>Drag the message where you want it, or use the D-pad.</editor-hint>
        <editor-buttons>
            <button id="editor-save" class="primary">Save</button>
            <button id="editor-cancel">Cancel</button>
        </editor-buttons>
    </editor-panel>
    <slide-message id="slide-message" open="">
        <slide-message-dot />
        <slide-message-text>Slide messages show here.</slide-message-text>
    </slide-message>
</body>
</rml>
)RML";

Rml::Vector2f free_space(Rml::Element* element) noexcept {
    auto* context = element != nullptr ? element->GetContext() : nullptr;
    if (context == nullptr) {
        return {0.0f, 0.0f};
    }
    const auto screen = context->GetDimensions();
    return {
        std::max(0.0f, static_cast<float>(screen.x) - element->GetOffsetWidth()),
        std::max(0.0f, static_cast<float>(screen.y) - element->GetOffsetHeight()),
    };
}

}  // namespace

SlideMessagePosition slide_message_position() noexcept {
    const auto& game = getSettings().game;
    switch (game.rupeeSlideMessagePosition.getValue()) {
    case RupeeSlideMessagePosition::TopLeft:
        return {2.0f, 3.0f};
    case RupeeSlideMessagePosition::TopRight:
        return {98.0f, 3.0f};
    case RupeeSlideMessagePosition::BottomLeft:
        return {2.0f, 97.0f};
    case RupeeSlideMessagePosition::BottomCenter:
        return {50.0f, 97.0f};
    case RupeeSlideMessagePosition::BottomRight:
        return {98.0f, 97.0f};
    case RupeeSlideMessagePosition::Custom:
        return {game.rupeeSlideMessageX.getValue(), game.rupeeSlideMessageY.getValue()};
    case RupeeSlideMessagePosition::Normal:
        break;
    }
    return {50.0f, 3.0f};
}

void place_slide_message(Rml::Element* element, SlideMessagePosition position) noexcept {
    if (element == nullptr) {
        return;
    }
    const auto space = free_space(element);
    element->SetProperty(Rml::PropertyId::Left,
        Rml::Property(space.x * std::clamp(position.x, 0.0f, 100.0f) / 100.0f, Rml::Unit::PX));
    element->SetProperty(Rml::PropertyId::Top,
        Rml::Property(space.y * std::clamp(position.y, 0.0f, 100.0f) / 100.0f, Rml::Unit::PX));
}

void preview_slide_message() noexcept {
    show_slide_message("Slide messages show here.");
}

SlideMessageEditor::SlideMessageEditor()
    : Document(kDocumentSource), mPosition(slide_message_position()) {
    if (mDocument == nullptr) {
        return;
    }
    // Only show the bar being dragged, not a leftover preview.
    hide_slide_message();

    mMessage = mDocument->GetElementById("slide-message");
    mSaveButton = mDocument->GetElementById("editor-save");
    auto* cancelButton = mDocument->GetElementById("editor-cancel");

    listen(mMessage, Rml::EventId::Mousedown, [this](Rml::Event& event) {
        if (event.GetParameter("button", -1) == 0) {
            begin_drag(mouse_event_position(event));
        }
    });
    listen(mMessage, aurora::rmlui::TouchStartEvent,
        [this](Rml::Event& event) { begin_drag(touch_event_position(event)); });
    listen(Rml::EventId::Mousemove,
        [this](Rml::Event& event) { continue_drag(mouse_event_position(event)); });
    listen(aurora::rmlui::TouchMoveEvent,
        [this](Rml::Event& event) { continue_drag(touch_event_position(event)); });
    listen(Rml::EventId::Mouseup, [this](Rml::Event&) {
        end_drag();
        // Clicking the bar or the background takes focus off Save, so give it back.
        focus();
    });
    listen(aurora::rmlui::TouchEndEvent, [this](Rml::Event&) { end_drag(); });
    listen(aurora::rmlui::TouchCancelEvent, [this](Rml::Event&) { end_drag(); });

    const auto bindButton = [this](Rml::Element* button, void (SlideMessageEditor::*action)()) {
        listen(button, Rml::EventId::Click, [this, action](Rml::Event& event) {
            event.StopPropagation();
            (this->*action)();
        });
        listen(button, Rml::EventId::Keydown, [this, action](Rml::Event& event) {
            if (map_nav_event(event) == NavCommand::Confirm) {
                event.StopPropagation();
                (this->*action)();
            }
        });
    };
    bindButton(mSaveButton, &SlideMessageEditor::save);
    bindButton(cancelButton, &SlideMessageEditor::cancel);
}

void SlideMessageEditor::update() {
    place_slide_message(mMessage, mPosition);
    Document::update();
}

bool SlideMessageEditor::focus() {
    return mSaveButton != nullptr && mSaveButton->Focus(true);
}

bool SlideMessageEditor::handle_nav_command(Rml::Event& event, NavCommand cmd) {
    auto position = mPosition;
    switch (cmd) {
    case NavCommand::Left:
        position.x -= kNudgePercent;
        break;
    case NavCommand::Right:
        position.x += kNudgePercent;
        break;
    case NavCommand::Up:
        position.y -= kNudgePercent;
        break;
    case NavCommand::Down:
        position.y += kNudgePercent;
        break;
    case NavCommand::Cancel:
    case NavCommand::Menu:
        cancel();
        return true;
    default:
        return Document::handle_nav_command(event, cmd);
    }
    move_to(position);
    return true;
}

void SlideMessageEditor::begin_drag(Rml::Vector2f pointer) noexcept {
    mDragging = true;
    mDragStartPointer = pointer;
    mDragStartPosition = mPosition;
    if (mMessage != nullptr) {
        mMessage->SetClass("dragging", true);
    }
}

void SlideMessageEditor::continue_drag(Rml::Vector2f pointer) noexcept {
    if (!mDragging) {
        return;
    }
    const auto space = free_space(mMessage);
    const auto delta = pointer - mDragStartPointer;
    auto position = mDragStartPosition;
    if (space.x > 0.0f) {
        position.x += delta.x / space.x * 100.0f;
    }
    if (space.y > 0.0f) {
        position.y += delta.y / space.y * 100.0f;
    }
    move_to(position);
}

void SlideMessageEditor::end_drag() noexcept {
    mDragging = false;
    if (mMessage != nullptr) {
        mMessage->SetClass("dragging", false);
    }
}

void SlideMessageEditor::move_to(SlideMessagePosition position) noexcept {
    mPosition.x = std::clamp(position.x, 0.0f, 100.0f);
    mPosition.y = std::clamp(position.y, 0.0f, 100.0f);
}

void SlideMessageEditor::save() {
    auto& game = getSettings().game;
    game.rupeeSlideMessageX.setValue(mPosition.x);
    game.rupeeSlideMessageY.setValue(mPosition.y);
    game.rupeeSlideMessagePosition.setValue(RupeeSlideMessagePosition::Custom);
    config::save();
    mDoAud_seStartMenu(kSoundItemChange);
    pop();
    preview_slide_message();
}

void SlideMessageEditor::cancel() {
    mDoAud_seStartMenu(kSoundWindowClose);
    pop();
}

}  // namespace dusk::ui
