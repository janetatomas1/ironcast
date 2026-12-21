#include <string>

#include "ironcast/assert.hpp"
#include "ironcast/table.hpp"

using namespace ironcast::literals;

namespace ironcast {
    Table::Table(std::vector<std::string> headers, Widget* parent): Widget("", parent), headers_(std::move(headers)) {
        IRONCAST_DEBUG_ASSERT(!headers_.empty(), "Table needs at least one column");
        layout().enable_measure();
        width(100_pcts);
    }

    Table::Table(size_t columns, Widget* parent): Widget("", parent), showHeaders_(false) {
        IRONCAST_DEBUG_ASSERT(columns > 0, "Table needs at least one column");
        // ImGui still wants a name per column; "##" ones are ids only.
        for (size_t i = 0; i < columns; ++i) {
            headers_.push_back("##" + std::to_string(i));
        }
        layout().enable_measure();
        width(100_pcts);
    }

    bool Table::show() {
        // render() moved the cursor here and ImGui wants an item after that.
        ImGui::Dummy(size());
        return false;
    }

    ImVec2 Table::measure(float width, YGMeasureMode widthMode, float height, YGMeasureMode heightMode) {
        return ImVec2{fit_measure(0.0f, width, widthMode), fit_measure(0.0f, height, heightMode)};
    }
}
