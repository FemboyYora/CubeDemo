// include/ui/settings/generic.h
#pragma once

namespace CubeDemo::UI {
class SettingPanel;

class GenericSettings {
    friend class SettingPanel;
    static void Render();
};
} // namespace CubeDemo::UI
