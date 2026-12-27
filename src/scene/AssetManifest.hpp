#pragma once
#include "gfx/AnimationBank.hpp"
#include "gfx/TextureCache.hpp"
#include "systems/Control.hpp" // RoleTable

namespace sc {

// Loads every sheet listed in a sprite manifest into the bank. Sheets flagged
// "generateIfMissing" get a placeholder PNG+JSON written first so the demo runs
// unconfigured. Needs a GPU context.
bool manifestLoadSheets(AnimationBank& bank, TextureCache& textures, const char* manifestPath);

// Resolves the manifest's named "roles" into the RoleTable (animation ids + body
// size). A role without "run"/"jump" reuses its "idle"; a role whose sheet isn't
// loaded draws as a box, so this also works headless with an empty bank.
bool manifestLoadRoles(const AnimationBank& bank, const char* manifestPath, RoleTable& roles);

} // namespace sc
