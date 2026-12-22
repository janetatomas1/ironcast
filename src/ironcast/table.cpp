#include <string>

#include "ironcast/assert.hpp"
#include "ironcast/table.hpp"

using namespace ironcast::literals;

namespace ironcast {
    Table::Table(std::vector<std::string> headers, Widget* parent): Widget("", parent) {
        IRONCAST_DEBUG_ASSERT(!headers.empty(), "Table needs at least one column");
        for (auto& header : headers) {
            columns_.push_back({std::move(header), {}});
        }
        layout().enable_measure();
        width(100_pcts);
    }

    Table::Table(size_t columns, Widget* parent): Widget("", parent), showHeaders_(false) {
        IRONCAST_DEBUG_ASSERT(columns > 0, "Table needs at least one column");
        // ImGui still wants a name per column; "##" ones are ids only.
        for (size_t i = 0; i < columns; ++i) {
            columns_.push_back({"##" + std::to_string(i), {}});
        }
        layout().enable_measure();
        width(100_pcts);
    }

    Table& Table::set_column(size_t index, Data data) {
        IRONCAST_DEBUG_ASSERT(index < columns(), "Table::set_column index out of range", index, columns());
        columns_[index].data = data;
        layout().mark_dirty();
        return *this;
    }

    size_t Table::columns() const {
        return columns_.size();
    }

    size_t Table::rows() const {
        size_t rows = 0;
        for (const auto& column : columns_) {
            rows = std::max(rows, std::visit([](auto data) { return data.size(); }, column.data));
        }
        return rows;
    }

    Table& Table::set_flags(ImGuiTableFlags flags) {
        flags_ = flags;
        layout().mark_dirty();
        return *this;
    }

    ImGuiTableFlags Table::flags() const {
        return flags_;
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
