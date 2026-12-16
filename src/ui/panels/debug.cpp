// src/ui/panels/debug.cpp
#include "pch.h"
#include "ui/panels/debug.h"
#include "core/monitor.h"
#include "graphics/renderer.h"

using MONITOR = CubeDemo::System::MONITOR;

namespace CubeDemo::UI {
// 渲染调试面板
void DebugPanel::Render(Camera* camera) {
   const ImGuiWindowFlags window_flags = 
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoNav;
    
    ImGui::SetNextWindowPos(US::S(10.0f, 10.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f); // 半透明背景
    
    if (ImGui::Begin(L("panel.debug").c_str(), nullptr, window_flags)) {

        System::CPUInfo cpuInfo = MONITOR::GetCPUInfo();

        // FPS显示
        ImGui::Text("FPS: %d", TIME::FPS());
        // GPU信息显示
        ImGui::Text("GPU: %s", glGetString(GL_RENDERER));

        // CPU信息显示
        ImGui::Text("CPU: %s, %.2f GHz", cpuInfo.brand.c_str(), cpuInfo.clockSpeed);

        // 摄像机坐标
        const auto& pos = camera->Position;
        ImGui::Text(L("panel.position").c_str(), pos.x, pos.y, pos.z);
        
        // 内存使用
        float memory_usage = MONITOR::GetMemoryUsageMB();
        if(memory_usage >= 0) {
            ImGui::Text(L("panel.memory").c_str(), memory_usage);
        }
    }
    ImGui::End();
}
}
