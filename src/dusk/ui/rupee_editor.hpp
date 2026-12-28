#pragma once

#include "document.hpp"

#include <functional>
#include <vector>

namespace dusk::ui {

// Side panel for adjusting the pickup rupee and its duplicate while Link stays visible.
class RupeeEditor final : public Document {
public:
    RupeeEditor();

    void hide(bool close) override;
    void update() override;
    bool focus() override;

protected:
    bool handle_nav_command(Rml::Event& event, NavCommand cmd) override;

private:
    struct Row {
        Rml::Element* root = nullptr;
        Rml::Element* swatch = nullptr;
        Rml::Element* value = nullptr;
        bool isToggle = false;
        bool confirmCycles = false;
        std::function<void(int)> change;
        std::function<void()> reset;
        std::function<Rml::String()> text;
        std::function<const char*()> color;
        Rml::String shownText;
    };
    struct Tab {
        Rml::Element* button = nullptr;
        Rml::Element* page = nullptr;
        std::vector<Row> rows;
        std::function<bool()> enabled;
        std::function<bool()> inLeftHand;
    };

    void build_tab(int index);
    void select_tab(int index);
    void change_row(size_t index, int direction);
    void reset_tab();
    void place_in_hands();
    void close();
    bool row_disabled(const Row& row) const;
    int focused_item() const;
    void focus_item(int index);

    Tab mTabs[2];
    int mActiveTab = 0;
    Rml::Element* mPanel = nullptr;
    Rml::Element* mHandsButton = nullptr;
    Rml::Element* mResetButton = nullptr;
    Rml::Element* mDoneButton = nullptr;
};

}  // namespace dusk::ui
