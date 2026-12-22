#pragma once

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include "imgui.h"

inline ImVec2 lerDimensoesDaLinha(std::string_view linha) {
    if (linha.find("overlay: swap chain ") == linha.npos) return {};
    const auto buffers = linha.find(" buffers, format ");
    if (buffers == linha.npos) return {};
    const auto separador = linha.rfind(", ", buffers);
    if (separador == linha.npos || separador == 0) return {};
    const auto inicio = linha.rfind(", ", separador - 1);
    if (inicio == linha.npos) return {};
    const auto dimensoes = std::string(linha.substr(inicio + 2, separador - inicio - 2));
    int largura, altura;
    char extra;
    if (std::sscanf(dimensoes.c_str(), "%dx%d%c", &largura, &altura, &extra) != 2 ||
        largura < 320 || altura < 180 || largura > 16384 || altura > 16384) return {};
    return {static_cast<float>(largura), static_cast<float>(altura)};
}

inline ImVec2 lerDimensoesDaImagem(const std::filesystem::path& log) {
    // ModSDK 1.7 logs the overlay swap chain size, which can differ from the VODKA window.
    std::ifstream arquivo(log);
    ImVec2 ultimasDimensoes{};
    for (std::string linha; std::getline(arquivo, linha);) {
        const auto dimensoes = lerDimensoesDaLinha(linha);
        if (dimensoes.x > 0) ultimasDimensoes = dimensoes;
    }
    return ultimasDimensoes;
}

inline ImVec2 escalaDaImagem(ImVec2 janela, ImVec2 imagem) {
    if (janela.x <= 0 || janela.y <= 0 || imagem.x <= 0 || imagem.y <= 0) return {1, 1};
    return {imagem.x / janela.x, imagem.y / janela.y};
}

inline void ajustarDesenho(ImDrawList& desenho, ImVec2 escala) {
    // Keep widget coordinates in window space for clicks and dragging. Scale the rendered geometry.
    for (auto& vertice : desenho.VtxBuffer) {
        vertice.pos.x *= escala.x;
        vertice.pos.y *= escala.y;
    }
    for (auto& comando : desenho.CmdBuffer) {
        comando.ClipRect.x *= escala.x;
        comando.ClipRect.y *= escala.y;
        comando.ClipRect.z *= escala.x;
        comando.ClipRect.w *= escala.y;
    }
}
