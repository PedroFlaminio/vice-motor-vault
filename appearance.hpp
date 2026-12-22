#pragma once

#include <algorithm>
#include <array>

#include "catalogo.hpp"
#include "modsdk/game/vehicle.hpp"
#include "modsdk/log.hpp"

namespace aparencia {

using modsdk::native::Vehicle;
namespace natives = modsdk::natives::VEHICLE;

enum class Resultado { Aguardando, Aplicada, Parcial, Indisponivel };

// Slots used to check paint, livery, wheels, and bodywork.
constexpr std::array slotsVisuais{
    0xFDB508CBu, 0x96853611u, 0x5A3D8325u, 0x45080836u, 0x805D8F10u, 0x46268FEEu,
    0x975AC445u, 0x9377C44Bu, 0xE3BFB1ACu, 0xD2D6ADDCu,
    modsdk::native::joaat("bonnet"), modsdk::native::joaat("spoiler"),
};

inline auto lerAparencia(Vehicle veiculo) {
    std::array<uint32_t, slotsVisuais.size()> itens{};
    for (size_t i = 0; i < itens.size(); ++i) {
        itens[i] = static_cast<uint32_t>(natives::_GET_CURRENT_MOD_ITEM_IN_SLOT_ON_VEHICLE(veiculo, slotsVisuais[i]));
    }
    return itens;
}

inline bool idValido(uint32_t id) {
    return id != 0 && id != UINT32_MAX;
}

inline bool itemInstalado(Vehicle veiculo, uint32_t item) {
    if (natives::_IS_MOD_INSTALLED_ON_VEHICLE(veiculo, item)) return true;
    const auto slot = static_cast<uint32_t>(natives::_GET_VEHICLE_MOD_ITEM_SLOT(static_cast<int>(item)));
    return idValido(slot) &&
        static_cast<uint32_t>(natives::_GET_CURRENT_MOD_ITEM_IN_SLOT_ON_VEHICLE(veiculo, slot)) == item;
}

inline bool aplicarItem(Vehicle veiculo, uint32_t item) {
    const auto categoria = static_cast<uint32_t>(natives::_GET_VEHICLE_MOD_CATEGORY_FROM_ITEM(static_cast<int>(item)));
    const auto slot = static_cast<uint32_t>(natives::_GET_VEHICLE_MOD_ITEM_SLOT(static_cast<int>(item)));
    if (!idValido(categoria) && !idValido(slot)) return false;
    if (itemInstalado(veiculo, item)) return true;

    natives::_PRELOAD_MOD_ITEM_ASSET(item);
    // The generated binding omits the last Boolean argument, which must be false.
    modsdk::native::invoke<void>(0xF8D9720AB9633C40ull, veiculo, item, false);
    return modsdk::native::last_error() == MODSDK_OK;
}

struct Aplicacao {
    Vehicle veiculo;
    const ConfiguracaoVeiculo* config{};
    std::array<uint32_t, slotsVisuais.size()> antes{};
    uint32_t presetEscolhido{};
    bool presetNoCatalogo{};
    int espera{};
    bool aplicouPecas{};

    void iniciar(Vehicle novo, const ConfiguracaoVeiculo& especial) {
        *this = {};
        veiculo = novo;
        config = &especial;
        antes = lerAparencia(novo);
        const auto montagem = static_cast<uint32_t>(natives::_GET_VEHICLE_PRESET_MAKE_ITEM(especial.montagem));
        const auto progresso = static_cast<uint32_t>(natives::_GET_VEHICLE_PRESET_MAKE_ITEM(especial.preset));
        presetEscolhido = !idValido(montagem) && idValido(progresso) ? especial.preset : especial.montagem;
        presetNoCatalogo = idValido(montagem) || idValido(progresso);
        modsdk::game::vehicle::apply_preset(novo, presetEscolhido);
        modsdk::log::info("Standout {}: montagem {:08X} catálogo {:08X}, Progresso {:08X} catálogo {:08X}, tentou {:08X}",
            especial.nome, especial.montagem, montagem, especial.preset, progresso, presetEscolhido);
    }

    Resultado avancar() {
        ++espera;
        const bool mudou = lerAparencia(veiculo) != antes;
        const bool montagemInstalada = itemInstalado(veiculo, config->montagem);
        const auto pecasInstaladas = std::ranges::count_if(config->pecas,
            [&](uint32_t peca) { return itemInstalado(veiculo, peca); });
        const bool pecasConferem = pecasInstaladas == static_cast<ptrdiff_t>(config->pecas.size());

        if (montagemInstalada || (presetNoCatalogo && mudou && pecasConferem && !aplicouPecas)) {
            return Resultado::Aplicada;
        }
        if (espera == 8) {
            aplicouPecas = aplicarItem(veiculo, config->montagem);
            for (const auto peca : config->pecas) {
                aplicouPecas = aplicarItem(veiculo, peca) || aplicouPecas;
            }
        }
        if (espera < 32) return Resultado::Aguardando;

        modsdk::log::warn("Standout {}: preset {:08X}, aparência alterada {}, peças confirmadas {}/{}",
            config->nome, presetEscolhido, mudou, pecasInstaladas, config->pecas.size());
        return mudou || pecasInstaladas ? Resultado::Parcial : Resultado::Indisponivel;
    }
};

}  // namespace aparencia
