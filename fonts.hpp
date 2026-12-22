#pragma once

#include <filesystem>
#include <string_view>
#include <windows.h>

#include "imgui.h"

inline ImFont* fonteDoPainel(std::string_view nome, const wchar_t* arquivo) {
    auto& atlas = *ImGui::GetIO().Fonts;
    for (auto* fonte : atlas.Fonts) {
        if (std::string_view(fonte->GetDebugName()).find(nome) != std::string_view::npos) return fonte;
    }

    // Use the Windows copy of Segoe UI when the loader only has the game's fonts.
    if (atlas.Locked) return nullptr;
    wchar_t windows[MAX_PATH]{};
    const auto tamanho = GetWindowsDirectoryW(windows, MAX_PATH);
    if (!tamanho || tamanho >= MAX_PATH) return nullptr;
    const auto caminho = std::filesystem::path(windows) / L"Fonts" / arquivo;
    std::error_code erro;
    if (!std::filesystem::is_regular_file(caminho, erro)) return nullptr;
    const auto utf8 = caminho.u8string();
    return atlas.AddFontFromFileTTF(reinterpret_cast<const char*>(utf8.c_str()), 18.0f);
}
