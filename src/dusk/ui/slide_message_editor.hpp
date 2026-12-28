#pragma once

#include "document.hpp"

namespace dusk::ui {

// Position in percent of the free space around the bar, so it always stays fully on screen.
struct SlideMessagePosition {
    float x = 50.0f;
    float y = 3.0f;
};

SlideMessagePosition slide_message_position() noexcept;
void place_slide_message(Rml::Element* element, SlideMessagePosition position) noexcept;
void preview_slide_message() noexcept;

// Lets the player drag the rupee slide message to a custom spot.
class SlideMessageEditor final : public Document {
public:
    SlideMessageEditor();

    void update() override;
    bool focus() override;

protected:
    bool handle_nav_command(Rml::Event& event, NavCommand cmd) override;

private:
    void begin_drag(Rml::Vector2f pointer) noexcept;
    void continue_drag(Rml::Vector2f pointer) noexcept;
    void end_drag() noexcept;
    void move_to(SlideMessagePosition position) noexcept;
    void save();
    void cancel();

    Rml::Element* mMessage = nullptr;
    Rml::Element* mSaveButton = nullptr;
    SlideMessagePosition mPosition;
    SlideMessagePosition mDragStartPosition;
    Rml::Vector2f mDragStartPointer;
    bool mDragging = false;
};

}  // namespace dusk::ui
