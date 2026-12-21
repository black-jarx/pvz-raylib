#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "constants.hpp"

namespace map_comp {

class Map {
public:
    Map(int width, int height);

    bool isValid(int mapX, int mapY) const;
    bool isMovable(int mapX, int mapY) const;
    std::pair<int, int> getMapIndex(int x, int y) const;
    std::pair<int, int> getMapGridPos(int mapX, int mapY) const;
    void setMapGridType(int mapX, int mapY, int type);
    std::pair<int, int> getRandomMapIndex() const;
    std::optional<std::pair<int, int>> showPlant(int x, int y) const;

    int width() const { return width_; }
    int height() const { return height_; }

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<std::vector<int>> grid_;
};

} // namespace map_comp
