#include <string>
#include <vector>

#include <ironcast/ironcast.hpp>
#include <ironcast/opengl/backend.hpp>
#include <ironcast/table.hpp>

using namespace ironcast;

// A table of plain values. Columns are views: the vectors are members, so they outlive the table.
struct Planets: Widget {
    std::vector<std::string> names = {"Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune"};
    std::vector<double> distances = {0.39, 0.72, 1.0, 1.52, 5.2, 9.54, 19.2, 30.06};
    std::vector<int> moons = {0, 0, 1, 2, 95, 146, 28, 16};

    Table table = {{"Planet", "Distance (AU)", "Moons"}, this};

    Planets(const std::string& title): Widget(title) {
        table
        .set_column(0, std::span(names))
        .set_column(1, std::span(distances))
        .set_column(2, std::span(moons));
    }
};

int main(int argc, char** argv) {
    auto& app = Ironcast::app(argc, argv);
    app.set_backend_factory([](const WindowConfig& config) {
        return std::make_unique<opengl::Backend>(config);
    });
    app.add_window<Planets>(std::string("Table"));
    return app.exec();
}
