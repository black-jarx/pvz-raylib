#include "map.hpp"

#include <raylib.h>

namespace map_comp {

Map::Map(int width, int height)
    : width_(width), height_(height), grid_(static_cast<size_t>(height), std::vector<int>(static_cast<size_t>(width), c::MAP_EMPTY)) {}

bool Map::isValid(int mapX, int mapY) const {
    return !(mapX < 0 || mapX >= width_ || mapY < 0 || mapY >= height_);
}

bool Map::isMovable(int mapX, int mapY) const {
    return grid_[static_cast<size_t>(mapY)][static_cast<size_t>(mapX)] == c::MAP_EMPTY;
}

static int floorDiv(int a, int b) {
    int q = a / b;
    int r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) --q;
    return q;
}

std::pair<int, int> Map::getMapIndex(int x, int y) const {
    x -= c::MAP_OFFSET_X;
    y -= c::MAP_OFFSET_Y;
    return { floorDiv(x, c::GRID_X_SIZE), floorDiv(y, c::GRID_Y_SIZE) };
}

std::pair<int, int> Map::getMapGridPos(int mapX, int mapY) const {
    return {
        mapX * c::GRID_X_SIZE + c::GRID_X_SIZE / 2 + c::MAP_OFFSET_X,
        mapY * c::GRID_Y_SIZE + (c::GRID_Y_SIZE / 5) * 3 + c::MAP_OFFSET_Y
    };
}

void Map::setMapGridType(int mapX, int mapY, int type) {
    if (isValid(mapX, mapY)) {
        grid_[static_cast<size_t>(mapY)][static_cast<size_t>(mapX)] = type;
    }
}

std::pair<int, int> Map::getRandomMapIndex() const {
    return { GetRandomValue(0, width_ - 1), GetRandomValue(0, height_ - 1) };
}

std::optional<std::pair<int, int>> Map::showPlant(int x, int y) const {
    auto [mapX, mapY] = getMapIndex(x, y);
    if (isValid(mapX, mapY) && isMovable(mapX, mapY)) {
        return getMapGridPos(mapX, mapY);
    }
    return std::nullopt;
}

} // namespace map_comp
