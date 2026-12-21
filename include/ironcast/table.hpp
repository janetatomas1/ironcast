#pragma once

#include <string>
#include <variant>
#include <vector>

#include "ironcast/widget.hpp"

namespace ironcast {
    using Column = std::variant<
        std::span<std::string>,
        std::span<float>,
        std::span<double>,
        std::span<int32_t>,
        std::span<int64_t>,
        std::span<uint32_t>,
        std::span<uint64_t>
    >;

    // A grid of cells with a header row. Yoga places and sizes the table (full parent width by default).
    class Table : public Widget {
        std::vector<std::string> headers_;
        std::vector<Column> columns_;
        bool showHeaders_ = true;

    public:
        // One column per header.
        Table(std::vector<std::string> headers, Widget* parent = nullptr);
        // columns columns and no header row.
        Table(size_t columns, Widget* parent = nullptr);

        bool show() override;
        ImVec2 measure(float width, YGMeasureMode widthMode, float height, YGMeasureMode heightMode) override;
    };
}
