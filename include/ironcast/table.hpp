#pragma once

#include <span>
#include <string>
#include <variant>
#include <vector>

#include "ironcast/widget.hpp"

namespace ironcast {
    // A grid of plain values (numbers or strings, like a CSV) with a header row. Each column is a view of the
    // caller's data, which has to outlive the table. Yoga places and sizes the table (full parent width by
    // default, height from the rows).
    class Table : public Widget {
    public:
        // The standard types rather than int32_t etc., so every integer type matches one of them on every
        // platform (int64_t is long on Linux, long long on Windows).
        using Data = std::variant<
            std::span<const std::string>,
            std::span<const float>,
            std::span<const double>,
            std::span<const short>,
            std::span<const unsigned short>,
            std::span<const int>,
            std::span<const unsigned>,
            std::span<const long>,
            std::span<const unsigned long>,
            std::span<const long long>,
            std::span<const unsigned long long>
        >;

    private:
        struct Column {
            std::string header;
            Data data;
        };

        std::vector<Column> columns_;
        bool showHeaders_ = true;
        ImGuiTableFlags flags_ = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;

    public:
        // One column per header.
        Table(std::vector<std::string> headers, Widget* parent = nullptr);
        // columns columns and no header row.
        Table(size_t columns, Widget* parent = nullptr);

        // Column index shows data. The span is kept, not the data: after the data reallocates (e.g. a vector
        // grows), set the column again.
        Table& set_column(size_t index, Data data);

        [[nodiscard]] size_t columns() const;
        // The longest column's length; shorter columns are empty below their end.
        [[nodiscard]] size_t rows() const;

        // With ImGuiTableFlags_ScrollY the table scrolls inside its own box: give it a height (height() or
        // flex), otherwise it shows only the header and the first row.
        Table& set_flags(ImGuiTableFlags flags);
        [[nodiscard]] ImGuiTableFlags flags() const;

        bool show() override;
        ImVec2 measure(float width, YGMeasureMode widthMode, float height, YGMeasureMode heightMode) override;
    };
}
