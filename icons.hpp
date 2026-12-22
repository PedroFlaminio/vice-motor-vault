#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include "imgui.h"
#include "language.hpp"
#include "images.hpp"

namespace icones {
enum class Tipo { Estrela, Fechar, Direcional };

inline void desenhar(ImDrawList& tela, Tipo tipo, ImVec2 c, float r, ImU32 cor, bool cheio = false) {
    const auto p = [&](float x, float y) { return ImVec2{c.x + x * r, c.y + y * r}; };
    const float traco = r * 0.22f;
    switch (tipo) {
    case Tipo::Estrela: {
        std::array<ImVec2, 10> pontos{};
        for (size_t i = 0; i < pontos.size(); ++i) {
            const float a = static_cast<float>(i) * std::numbers::pi_v<float> / 5 - std::numbers::pi_v<float> / 2;
            const float distancia = i % 2 == 0 ? 1.0f : 0.46f;
            pontos[i] = p(std::cos(a) * distancia, std::sin(a) * distancia);
        }
        if (cheio) tela.AddConcavePolyFilled(pontos.data(), static_cast<int>(pontos.size()), cor);
        else tela.AddPolyline(pontos.data(), static_cast<int>(pontos.size()), cor, traco, ImDrawFlags_Closed);
        break;
    }
    case Tipo::Fechar:
        tela.AddLine(p(-0.58f, -0.58f), p(0.58f, 0.58f), cor, traco);
        tela.AddLine(p(0.58f, -0.58f), p(-0.58f, 0.58f), cor, traco);
        break;
    case Tipo::Direcional:
        tela.AddRectFilled(p(-1, -0.33f), p(1, 0.33f), cor, r * 0.12f);
        tela.AddRectFilled(p(-0.33f, -1), p(0.33f, 1), cor, r * 0.12f);
        break;
    }
}

inline bool botao(const ImagensDoCatalogo& imagens, const char* id, Tipo tipo, ArteInterface arte,
                  const char* legenda, ImVec2 tamanho, ImU32 cor, bool cheio = false, float escala = 1.0f) {
    const bool clicou = ImGui::Button(id, tamanho);
    if (ImGui::IsItemVisible()) {
        const auto a = ImGui::GetItemRectMin();
        const auto b = ImGui::GetItemRectMax();
        const ImVec2 centro{(a.x + b.x) / 2, (a.y + b.y) / 2};
        const float raio = (std::min)(tamanho.x, tamanho.y) * 0.45f * escala;
        auto& tela = *ImGui::GetWindowDrawList();
        if (!imagens.desenharInterface(tela, arte, {centro.x - raio, centro.y - raio},
                {centro.x + raio, centro.y + raio}, ImGui::GetColorU32({1, 1, 1, 1}))) {
            desenhar(tela, tipo, centro, raio * 0.65f, cor, cheio);
        }
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", legenda);
    return clicou;
}

inline const char* nome(Idioma idioma) {
    return idioma == Idioma::Portugues ? "Português" : "English";
}

inline float larguraBandeira(Idioma idioma, float altura) {
    return altura + ImGui::CalcTextSize(nome(idioma)).x + 12.0f;
}

struct Bandeira {
    bool clicou;
    ImVec2 inicio;
    ImVec2 fim;
};

inline Bandeira bandeira(Idioma idioma, float altura) {
    const bool brasil = idioma == Idioma::Portugues;
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4{0, 0, 0, 0});
    const bool clicou = ImGui::InvisibleButton(brasil ? "##pt-BR" : "##en-US",
        {larguraBandeira(idioma, altura), altura}, ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    auto* tela = ImGui::GetWindowDrawList();
    const auto a = ImGui::GetItemRectMin();
    const auto b = ImGui::GetItemRectMax();
    tela->AddRectFilled(a, b, ImGui::GetColorU32(ImGuiCol_FrameBg), 5.0f);
    const auto p = [&](float x, float y) {
        return ImVec2{a.x + 6 + x * altura * 0.8f, a.y + (0.23f + y * 0.54f) * altura};
    };
    if (brasil) {
        tela->AddRectFilled(p(0, 0), p(1, 1), IM_COL32(0, 146, 62, 255));
        const std::array losango{p(0.08f, 0.5f), p(0.5f, 0.1f), p(0.92f, 0.5f), p(0.5f, 0.9f)};
        tela->AddConvexPolyFilled(losango.data(), 4, IM_COL32(255, 224, 47, 255));
        const float raio = altura * 0.13f;
        tela->AddCircleFilled(p(0.5f, 0.5f), raio, IM_COL32(18, 46, 126, 255));
        tela->AddLine(p(0.39f, 0.45f), p(0.61f, 0.54f), IM_COL32_WHITE, altura * 0.055f);
    } else {
        tela->AddRectFilled(p(0, 0), p(1, 1), IM_COL32_WHITE);
        for (int faixa = 0; faixa < 13; faixa += 2) {
            tela->AddRectFilled(p(0, faixa / 13.0f), p(1, (faixa + 1) / 13.0f), IM_COL32(180, 29, 55, 255));
        }
        tela->AddRectFilled(p(0, 0), p(0.44f, 7 / 13.0f), IM_COL32(34, 55, 110, 255));
        for (int linha = 0; linha < 3; ++linha) {
            for (int coluna = 0; coluna < 4; ++coluna) {
                tela->AddCircleFilled(p(0.07f + coluna * 0.10f, 0.10f + linha * 0.15f), altura * 0.022f, IM_COL32_WHITE);
            }
        }
    }
    tela->AddText({a.x + altura + 3, a.y + (altura - ImGui::GetTextLineHeight()) * 0.5f},
        ImGui::GetColorU32(ImGuiCol_Text), nome(idioma));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride)) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::SetTooltip("%s", brasil ? "Português (Brasil) · RB / R1" : "English (US) · LB / L1");
    }
    return {clicou, a, b};
}

inline float alturaLegenda(float linha) { return linha + 7.0f; }

inline void legenda(const ImagensDoCatalogo& imagens, const char* tecla, const char* alternativa,
                    const char* rotulo = nullptr, ArteInterface arte = ArteInterface::Total,
                    float alturaMinimaDaLinha = 0.0f) {
    const float linha = ImGui::GetTextLineHeight();
    const float altura = alturaLegenda(linha);
    const float alturaDaLinha = (std::max)(altura, alturaMinimaDaLinha);
    const float ajusteY = (alturaDaLinha - altura) * 0.5f;
    auto* tela = ImGui::GetWindowDrawList();
    const auto tinta = ImGui::GetColorU32(ImGuiCol_Text);
    const auto selo = [&](const char* texto, ArteInterface imagem = ArteInterface::Total) {
        const bool temArte = imagem != ArteInterface::Total &&
            imagens.temImagem(inicioDaInterface + static_cast<int>(imagem));
        const float largura = *texto && !temArte ? (std::max)(altura, ImGui::CalcTextSize(texto).x + 10) : altura;
        const auto cursor = ImGui::GetCursorScreenPos();
        const ImVec2 a{cursor.x, cursor.y + ajusteY};
        const ImVec2 b{a.x + largura, a.y + altura};
        tela->AddRectFilled(a, b, ImGui::GetColorU32(ImGuiCol_FrameBg), 5.0f);
        tela->AddRect(a, b, ImGui::GetColorU32(ImGuiCol_Border), 5.0f);
        const float margem = altura * 0.13f;
        if (temArte && imagens.desenharInterface(*tela, imagem, {a.x + margem, a.y + margem},
                {b.x - margem, b.y - margem})) {
            ImGui::Dummy({largura, alturaDaLinha});
            return;
        }
        if (*texto) {
            tela->AddText({a.x + (largura - ImGui::CalcTextSize(texto).x) / 2, a.y + (altura - linha) / 2},
                tinta, texto);
        } else {
            desenhar(*tela, Tipo::Direcional, {a.x + largura / 2, a.y + altura / 2}, altura * 0.29f, tinta);
        }
        ImGui::Dummy({largura, alturaDaLinha});
    };

    ImGui::BeginGroup();
    selo(tecla);
    if (alternativa) {
        ImGui::SameLine(0, 3);
        selo(alternativa, arte);
    }
    if (rotulo) {
        ImGui::SameLine(0, 6);
        const auto a = ImGui::GetCursorScreenPos();
        tela->AddText({a.x, a.y + (alturaDaLinha - linha) / 2}, ImGui::GetColorU32(ImGuiCol_TextDisabled), rotulo);
        ImGui::Dummy({ImGui::CalcTextSize(rotulo).x, alturaDaLinha});
    }
    ImGui::EndGroup();
}
}
