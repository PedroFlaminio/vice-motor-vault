#pragma once

#include <windows.h>
#include <Xinput.h>
#include <cstdint>

enum class Direcao { Neutra, Cima, Baixo, Esquerda, Direita };

struct Controle {
    Direcao direcao{};
    bool confirmar{};
    bool voltar{};
    bool alternarCombustivel{};
    bool alternarFavorito{};
    bool ingles{};
    bool portugues{};
};

inline Controle lerEstado(WORD botoes, SHORT x, SHORT y) {
    constexpr int zonaMorta = 16000;
    Direcao direcao = Direcao::Neutra;
    if ((botoes & XINPUT_GAMEPAD_DPAD_LEFT) || x < -zonaMorta) direcao = Direcao::Esquerda;
    else if ((botoes & XINPUT_GAMEPAD_DPAD_RIGHT) || x > zonaMorta) direcao = Direcao::Direita;
    else if ((botoes & XINPUT_GAMEPAD_DPAD_UP) || y > zonaMorta) direcao = Direcao::Cima;
    else if ((botoes & XINPUT_GAMEPAD_DPAD_DOWN) || y < -zonaMorta) direcao = Direcao::Baixo;
    return {direcao, bool(botoes & XINPUT_GAMEPAD_A), bool(botoes & XINPUT_GAMEPAD_B),
            bool(botoes & XINPUT_GAMEPAD_Y), bool(botoes & XINPUT_GAMEPAD_X),
            bool(botoes & XINPUT_GAMEPAD_LEFT_SHOULDER), bool(botoes & XINPUT_GAMEPAD_RIGHT_SHOULDER)};
}

inline Controle lerControle() {
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        XINPUT_STATE estado{};
        if (XInputGetState(i, &estado) == ERROR_SUCCESS) {
            const auto& pad = estado.Gamepad;
            return lerEstado(pad.wButtons, pad.sThumbLX, pad.sThumbLY);
        }
    }

    // In SDL mode, read from the controller already opened by VODKA.
    const auto sdl = GetModuleHandleW(L"SDL3.dll");
    if (!sdl) return {};
    const auto listar = reinterpret_cast<uint32_t* (*)(int*)>(GetProcAddress(sdl, "SDL_GetGamepads"));
    const auto buscar = reinterpret_cast<void* (*)(uint32_t)>(GetProcAddress(sdl, "SDL_GetGamepadFromID"));
    const auto botao = reinterpret_cast<bool (*)(void*, int)>(GetProcAddress(sdl, "SDL_GetGamepadButton"));
    const auto eixo = reinterpret_cast<int16_t (*)(void*, int)>(GetProcAddress(sdl, "SDL_GetGamepadAxis"));
    const auto liberar = reinterpret_cast<void (*)(void*)>(GetProcAddress(sdl, "SDL_free"));
    if (!listar || !buscar || !botao || !eixo || !liberar) return {};

    int total = 0;
    auto* ids = listar(&total);
    if (!ids) return {};
    Controle estado{};
    for (int i = 0; i < total; ++i) {
        auto* pad = buscar(ids[i]);
        if (!pad) continue;
        constexpr int sul = 0, leste = 1, oeste = 2, norte = 3, cima = 11, baixo = 12, esquerda = 13, direita = 14;
        WORD botoes = 0;
        if (botao(pad, sul)) botoes |= XINPUT_GAMEPAD_A;
        if (botao(pad, leste)) botoes |= XINPUT_GAMEPAD_B;
        if (botao(pad, norte)) botoes |= XINPUT_GAMEPAD_Y;
        if (botao(pad, oeste)) botoes |= XINPUT_GAMEPAD_X;
        if (botao(pad, 9)) botoes |= XINPUT_GAMEPAD_LEFT_SHOULDER;
        if (botao(pad, 10)) botoes |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
        if (botao(pad, cima)) botoes |= XINPUT_GAMEPAD_DPAD_UP;
        if (botao(pad, baixo)) botoes |= XINPUT_GAMEPAD_DPAD_DOWN;
        if (botao(pad, esquerda)) botoes |= XINPUT_GAMEPAD_DPAD_LEFT;
        if (botao(pad, direita)) botoes |= XINPUT_GAMEPAD_DPAD_RIGHT;
        // SDL uses positive Y for down. Invert it while preserving the SHORT range.
        estado = lerEstado(botoes, eixo(pad, 0), static_cast<SHORT>(-1 - eixo(pad, 1)));
        break;
    }
    liberar(ids);
    return estado;
}

struct Navegacao {
    Direcao mantida{};
    double repetirEm{};
    bool confirmou{};
    bool voltou{};
    bool alternouCombustivel{};
    bool confirmacao{};
    bool retorno{};
    bool alternanciaCombustivel{};
    bool alternouFavorito{};
    bool alternanciaFavorito{};
    bool segurouIngles{};
    bool segurouPortugues{};
    bool escolherIngles{};
    bool escolherPortugues{};

    Direcao atualizar(Controle pad, double agora, bool primeiroQuadro) {
        confirmacao = !primeiroQuadro && pad.confirmar && !confirmou;
        retorno = !primeiroQuadro && pad.voltar && !voltou;
        alternanciaCombustivel = !primeiroQuadro && pad.alternarCombustivel && !alternouCombustivel;
        alternanciaFavorito = !primeiroQuadro && pad.alternarFavorito && !alternouFavorito;
        escolherIngles = !primeiroQuadro && pad.ingles && !segurouIngles;
        escolherPortugues = !primeiroQuadro && pad.portugues && !segurouPortugues;
        confirmou = pad.confirmar;
        voltou = pad.voltar;
        alternouCombustivel = pad.alternarCombustivel;
        alternouFavorito = pad.alternarFavorito;
        segurouIngles = pad.ingles;
        segurouPortugues = pad.portugues;
        if (primeiroQuadro || pad.direcao != mantida) {
            mantida = pad.direcao;
            repetirEm = agora + 0.32;
            return primeiroQuadro ? Direcao::Neutra : mantida;
        }
        if (mantida != Direcao::Neutra && agora >= repetirEm) {
            repetirEm = agora + 0.10;
            return mantida;
        }
        return Direcao::Neutra;
    }
};
