#include <algorithm>
#include <string>

#include <fmt/compile.h>

#include "ironcast/assert.hpp"
#include "ironcast/table.hpp"

using namespace ironcast::literals;

namespace ironcast {
    void Table::cell(const Data& data, size_t row) {
        std::visit([row]<class T>(std::span<const T> column) {
            if (row >= column.size()) {
                return;
            }
            if constexpr (std::is_same_v<T, std::string>) {
                const std::string& text = column[row];
                ImGui::TextUnformatted(text.data(), text.data() + text.size());
            } else {
                // Shortest round-trip text, as std::to_chars, on every standard library.
                char buffer[32];
                const auto end = fmt::format_to_n(buffer, sizeof(buffer), FMT_COMPILE("{}"), column[row]).out;
                // Numbers right-aligned, so the digits line up.
                const float offset = ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(buffer, end).x;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, offset));
                ImGui::TextUnformatted(buffer, end);
            }
        }, data);
    }

    Table::Table(std::vector<std::string> headers, Widget* parent): Widget("", parent) {
        IRONCAST_DEBUG_ASSERT(!headers.empty(), "Table needs at least one column");
        for (auto& header : headers) {
            columns_.push_back({std::move(header), {}});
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
        if (ImGui::BeginTable(title_id().c_str(), columns_.size(), flags_)) {

            for (auto& column : columns_) {
                ImGui::TableSetupColumn(column.header.c_str());
            }
            ImGui::TableHeadersRow();

            for (size_t row=0;row < rows();row++) {
                ImGui::TableNextRow();

                for (auto& column : columns_) {
                    ImGui::TableNextColumn();
                    cell(column.data, row);
                }
            }

            ImGui::EndTable();
            return true;
        }

        return false;
    }

    ImVec2 Table::measure(float width, YGMeasureMode widthMode, float height, YGMeasureMode heightMode) {
        // Mirrors ImGui: the header and every row are one text line plus CellPadding.y above and below.
        // Borders are drawn over the row edges and take no space.
        const float row = ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;

        // Sized from its content, a scrolling table would show every row and never scroll; it takes its height
        // from height() or flex. Without one, it shows the header and the first row.
        const size_t shown = (flags_ & ImGuiTableFlags_ScrollY) ? std::min<size_t>(rows(), 1) : rows();

        // No column has a width of its own: the table takes the width Yoga gives it.
        return ImVec2{
            fit_measure(0.0f, width, widthMode),
            fit_measure(static_cast<float>(shown + 1) * row, height, heightMode)
        };
    }
}
