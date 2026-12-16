// src/ui/edit/preset_table.cpp
#include "pch.h"
#include "ui/edit/preset_table.h"

namespace CubeDemo::UI {
void PresetTable::Render(Camera* camera) {
    ImGui::Spacing();
    ImGui::Spacing();
    ImGui::Text(L("preset.title").c_str());
}
}  // namespace CubeDemo::UI
