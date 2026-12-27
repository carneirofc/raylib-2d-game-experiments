#pragma once
#include "rpg/Adventure.hpp"
#include "rpg/Catalog.hpp"
#include <cstddef>
#include <optional>
#include <string>

namespace sc {

struct SaveGame {
    std::size_t level = 0;
    Adventure   adventure;
};

bool saveWrite(const SaveGame& save, const Catalog& catalog, const std::string& path);

std::optional<SaveGame> saveRead(const Catalog& catalog, const std::string& path);

} // namespace sc
