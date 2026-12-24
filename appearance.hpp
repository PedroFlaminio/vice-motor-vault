#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <vector>

#include "catalog.hpp"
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

inline uint32_t itemNoSlot(Vehicle veiculo, uint32_t slot) {
    if (!idValido(slot)) return UINT32_MAX;
    const auto item = static_cast<uint32_t>(natives::_GET_CURRENT_MOD_ITEM_IN_SLOT_ON_VEHICLE(veiculo, slot));
    return modsdk::native::last_error() == MODSDK_OK && item != slot ? item : UINT32_MAX;
}

inline uint32_t slotDoItem(uint32_t item) {
    return static_cast<uint32_t>(natives::_GET_VEHICLE_MOD_ITEM_SLOT(static_cast<int>(item)));
}

using Relogio = std::chrono::steady_clock;
constexpr auto intervalo = std::chrono::milliseconds(420);
constexpr uint32_t slotRodas = 0x975AC445u; // Wheel positions, never remove.
constexpr uint32_t slotRastreador = 0x8C570222u;
constexpr uint32_t slotFabrica = 0x45080836u;
constexpr std::array slotsDaPintura{0xFDB508CBu, 0x96853611u, 0x6111A819u, 0x0EE0D415u, 0x32A87BF6u};
constexpr std::array slotsDoEnvelopamento{0x805D8F10u, 0x46268FEEu};

struct Troca {
    uint32_t slot, original, pedido;
};

inline int distanciaDoPreto(uint32_t item) {
    alignas(16) int r = -1, g = -1, b = -1;
    if (!natives::_GET_PURCHASABLE_PAINT_RGB(item, &r, &g, &b)) return -1;
    const int maior = (std::max)({r, g, b});
    const int menor = (std::min)({r, g, b});
    if (menor < 0 || maior > 24 || maior - menor > 5) return -1;
    return r * r + g * g + b * b;
}

struct Cores {
    uint32_t primeira{}, segunda{};
    int melhor = INT32_MAX, seguinte = INT32_MAX;
    void incluir(uint32_t tinta, int distancia) {
        if (distancia < melhor) {
            segunda = primeira;
            seguinte = melhor;
            primeira = tinta;
            melhor = distancia;
        } else if (distancia < seguinte && tinta != primeira) {
            segunda = tinta;
            seguinte = distancia;
        }
    }
};

inline void instalar(Vehicle veiculo, uint32_t item) {
    natives::_PRELOAD_MOD_ITEM_ASSET(item);
    modsdk::native::invoke<void>(0xF8D9720AB9633C40ull, veiculo, item, false);
    if (modsdk::native::last_error() != MODSDK_OK)
        modsdk::log::warn("Failed to fit item {:08X}", item);
}

inline void removerRastreadorDoPreset(Vehicle veiculo) {
    const auto atual = itemNoSlot(veiculo, slotRastreador);
    constexpr uint32_t avancado = 0xBCD8A25Fu;
    if (idValido(atual) && (atual == avancado || slotDoItem(atual) == slotRastreador))
        natives::_REMOVE_MOD_ITEM_FROM_VEHICLE(veiculo, atual);
    else if (natives::_IS_MOD_INSTALLED_ON_VEHICLE(veiculo, avancado))
        natives::_REMOVE_MOD_ITEM_FROM_VEHICLE(veiculo, avancado);
}

inline void prepararPartida(Vehicle veiculo) {
    namespace vehicle = modsdk::game::vehicle;
    natives::_SET_VEHICLE_NEEDS_KEYS(veiculo, false);
    vehicle::set_needs_hotwire(veiculo, false);
    natives::_SET_VEHICLE_CAN_START_ENGINE(veiculo, true);
    vehicle::set_engine_running(veiculo, true);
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
    bool baseConfirmada{};
    enum class Etapa { Base, Alternativa, Kit, Pecas, Conferir, Cor, Repetir, Restaurar, Final };
    Etapa etapa = Etapa::Base;
    Relogio::time_point proxima{};
    std::vector<Troca> trocas;
    std::array<Cores, slotsDaPintura.size()> cores{};
    uint32_t envelopamento{};
    uint32_t pretoDeFabrica{};
    float velocidadeAntes{};

    void iniciar(Vehicle novo, const ConfiguracaoVeiculo& especial, Relogio::time_point agora = Relogio::now()) {
        *this = {};
        veiculo = novo;
        config = &especial;
        if (especial.receita) {
            antes = lerAparencia(novo);
            proxima = agora + intervalo;
            velocidadeAntes = modsdk::game::vehicle::top_speed(novo);
            presetEscolhido = especial.montagem;
            modsdk::game::vehicle::apply_preset(novo, presetEscolhido);
            for (const auto& peca : especial.receita->pecas) {
                for (const auto item : peca.opcoes) natives::_PRELOAD_MOD_ITEM_ASSET(item);
            }
            return;
        }
        antes = lerAparencia(novo);
        const auto montagem = static_cast<uint32_t>(natives::_GET_VEHICLE_PRESET_MAKE_ITEM(especial.montagem));
        const auto progresso = static_cast<uint32_t>(natives::_GET_VEHICLE_PRESET_MAKE_ITEM(especial.preset));
        presetEscolhido = !idValido(montagem) && idValido(progresso) ? especial.preset : especial.montagem;
        presetNoCatalogo = idValido(montagem) || idValido(progresso);
        modsdk::game::vehicle::apply_preset(novo, presetEscolhido);
        modsdk::log::info("Standout {}: montagem {:08X} catálogo {:08X}, Progresso {:08X} catálogo {:08X}, tentou {:08X}",
            especial.nome, especial.montagem, montagem, especial.preset, progresso, presetEscolhido);
    }

    Resultado avancar(Relogio::time_point agora = Relogio::now()) {
        if (config->receita) return avancarReceita(agora);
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

private:
    bool conferirBase(const ReceitaVeiculo& receita) const {
        return itemInstalado(veiculo, receita.marcadorDaBase) || itemInstalado(veiculo, presetEscolhido);
    }

    bool confere(const PecaDaReceita& peca) const {
        return std::ranges::any_of(peca.opcoes, [&](uint32_t item) {
            const auto slot = peca.slotEsperado ? peca.slotEsperado : slotDoItem(item);
            return idValido(slot) && itemNoSlot(veiculo, slot) == item;
        });
    }

    // Inventory flags can stay set while another item occupies the visible slot.
    // Keep the first original so a refused replacement can be rolled back.
    void trocar(uint32_t slot, uint32_t item) {
        if (!idValido(slot) || slot == slotRodas || slot == slotRastreador) return;
        const uint32_t atual = itemNoSlot(veiculo, slot);
        if (atual == item) return;
        auto troca = std::ranges::find(trocas, slot, &Troca::slot);
        if (troca == trocas.end()) {
            trocas.push_back({slot, atual, item});
        } else {
            if (atual == 0 && idValido(troca->pedido) &&
                natives::_IS_MOD_INSTALLED_ON_VEHICLE(veiculo, troca->pedido))
                natives::_REMOVE_MOD_ITEM_FROM_VEHICLE(veiculo, troca->pedido);
            troca->pedido = item;
        }
        if (idValido(atual)) natives::_REMOVE_MOD_ITEM_FROM_VEHICLE(veiculo, atual);
        if (item) instalar(veiculo, item);
    }

    void montar(const PecaDaReceita& peca, bool repetir = false) {
        if (confere(peca)) return;
        const auto opcoes = peca.opcoes;
        for (size_t i = 0; i < opcoes.size(); ++i) {
            const auto item = opcoes[(i + (repetir ? 1 : 0)) % opcoes.size()];
            const auto slot = slotDoItem(item);
            if (peca.slotEsperado && idValido(slot) && slot != peca.slotEsperado) continue;
            if (peca.slotEsperado && !idValido(slot)) {
                if (!natives::_IS_MOD_INSTALLED_ON_VEHICLE(veiculo, item) &&
                    idValido(natives::_GET_VEHICLE_MOD_CATEGORY_FROM_ITEM(item))) {
                    instalar(veiculo, item);
                    return;
                }
                continue;
            }
            if (!idValido(slot) || slot == slotRodas) {
                // A bundle may have no independently readable slot.
                if (natives::_IS_MOD_INSTALLED_ON_VEHICLE(veiculo, item)) return;
                if (!idValido(natives::_GET_VEHICLE_MOD_CATEGORY_FROM_ITEM(item))) continue;
                instalar(veiculo, item);
                return;
            }
            trocar(slot, item);
            return;
        }
    }

    void selecionarCores() {
        // Only accept named Licorice items in a body color or solid wrap slot.
        // Paint used for rims, trim or upholstery must never replace body paint.
        auto incluir = [&](uint32_t item, bool exata) {
            const auto slot = slotDoItem(item);
            if (exata && slot == slotFabrica && !pretoDeFabrica) pretoDeFabrica = item;
            if (exata && slot == slotsDoEnvelopamento[0] && !envelopamento) envelopamento = item;
            const auto pos = std::ranges::find(slotsDaPintura, slot);
            if (pos == slotsDaPintura.end()) return;
            const int distancia = exata ? 0 : distanciaDoPreto(item);
            if (distancia >= 0) cores[pos - slotsDaPintura.begin()].incluir(item, distancia);
        };
        for (const auto item : licorice) incluir(item, true);
        incluir(pretoRepintura, true);
        for (const auto item : config->receita->tintas) incluir(item, false);
        for (const auto& cor : cores) {
            if (cor.primeira) natives::_PRELOAD_MOD_ITEM_ASSET(cor.primeira);
            if (cor.segunda) natives::_PRELOAD_MOD_ITEM_ASSET(cor.segunda);
        }
        if (envelopamento) natives::_PRELOAD_MOD_ITEM_ASSET(envelopamento);
        if (pretoDeFabrica) natives::_PRELOAD_MOD_ITEM_ASSET(pretoDeFabrica);
    }

    bool preto(size_t i) const {
        const auto atual = itemNoSlot(veiculo, slotsDaPintura[i]);
        return idValido(atual) && (atual == cores[i].primeira || atual == cores[i].segunda);
    }

    bool principal() const { return preto(0) || preto(2); }
    bool secundaria() const { return preto(1) || preto(3) || preto(4); }

    void pintar(bool repetir) {
        const bool faltaPrimaria = !principal();
        const bool faltaSecundaria = !secundaria();
        if (faltaPrimaria && (cores[0].primeira || cores[2].primeira)) {
            const auto fabrica = itemNoSlot(veiculo, slotFabrica);
            if (idValido(fabrica) && slotDoItem(fabrica) == slotFabrica) trocar(slotFabrica, 0);
        }
        for (size_t i = 0; i < cores.size(); ++i) {
            if ((i == 0 || i == 2) ? !faltaPrimaria : !faltaSecundaria) continue;
            const auto& cor = cores[i];
            const auto tinta = repetir && cor.segunda ? cor.segunda : cor.primeira;
            if (!tinta) continue;
            modsdk::log::info("Body paint slot {:08X}: requesting {:08X}", slotsDaPintura[i], tinta);
            trocar(slotsDaPintura[i], tinta);
        }
    }

    bool repintura() const {
        return pretoDeFabrica && itemNoSlot(veiculo, slotFabrica) == pretoDeFabrica;
    }

    bool cobertura() const {
        return envelopamento && itemNoSlot(veiculo, slotsDoEnvelopamento[0]) == envelopamento;
    }

    void recuperar() {
        namespace vehicle = modsdk::game::vehicle;
        const bool semCor = !principal() && !cobertura() && !repintura();
        for (const auto& troca : trocas) {
            if (!idValido(troca.original) || itemNoSlot(veiculo, troca.slot) != 0) continue;
            if (!troca.pedido && (!semCor || troca.slot != slotFabrica)) continue;
            if (troca.slot == slotsDoEnvelopamento[0] && !semCor) continue;
            instalar(veiculo, troca.original);
            modsdk::log::warn("Restoring {:08X} in empty slot {:08X}", troca.original, troca.slot);
        }
        // RGB readback alone cannot prove the rendered material changed.
        if (semCor) vehicle::set_paint(veiculo, config->receita->corAlternativa, vehicle::kPrimary);
        if (!secundaria() && !cobertura() && !repintura()) vehicle::set_paint(veiculo, config->receita->corAlternativa, vehicle::kSecondary);
        removerRastreadorDoPreset(veiculo);
        prepararPartida(veiculo);
    }

    Resultado verificar() const {
        namespace vehicle = modsdk::game::vehicle;
        const auto& receita = *config->receita;
        size_t confirmadas = 0;
        for (const auto& peca : receita.pecas) {
            if (confere(peca)) ++confirmadas;
            for (const auto item : peca.opcoes) {
                const auto slot = peca.slotEsperado ? peca.slotEsperado : slotDoItem(item);
                const auto atual = itemNoSlot(veiculo, slot);
                modsdk::log::info("{}: {} item {:08X}, slot {:08X}, active {:08X}, inventory {}",
                    config->nome, peca.nome, item, slot, atual, !!natives::_IS_MOD_INSTALLED_ON_VEHICLE(veiculo, item));
            }
        }
        for (size_t i = 0; i < cores.size(); ++i) {
            modsdk::log::info("Paint {:08X}: candidates {:08X}/{:08X}, active {:08X}", slotsDaPintura[i],
                cores[i].primeira, cores[i].segunda, itemNoSlot(veiculo, slotsDaPintura[i]));
        }
        const auto livery = itemNoSlot(veiculo, slotsDoEnvelopamento[0]);
        const auto livery2 = itemNoSlot(veiculo, slotsDoEnvelopamento[1]);
        const bool cor = livery2 == 0 && (cobertura() || (livery == 0 && (repintura() || (principal() && secundaria()))));
        modsdk::log::info("Factory color {:08X}, black respray {:08X}, solid wrap {:08X}",
            itemNoSlot(veiculo, slotFabrica), pretoDeFabrica, envelopamento);
        const bool ligado = vehicle::engine_running(veiculo);
        modsdk::log::info("{}: base {:08X} verified {}, parts {}/{}, black {}, wraps {:08X}/{:08X}, engine {}, tracker {:08X}",
            config->nome, presetEscolhido, baseConfirmada, confirmadas, receita.pecas.size(), cor, livery, livery2,
            ligado, itemNoSlot(veiculo, slotRastreador));
        modsdk::log::info("{}: estimated max speed before and after the build: {:.1f} / {:.1f} km/h",
            config->nome, velocidadeAntes * 3.6f, vehicle::top_speed(veiculo) * 3.6f);
        if (baseConfirmada && confirmadas == receita.pecas.size() && cor && ligado) return Resultado::Aplicada;
        return baseConfirmada || confirmadas || cor ? Resultado::Parcial : Resultado::Indisponivel;
    }

    Resultado avancarReceita(Relogio::time_point agora) {
        if (agora < proxima) return Resultado::Aguardando;
        proxima = agora + intervalo;
        const auto& receita = *config->receita;
        const auto& kit = receita.pecas.front();
        switch (etapa) {
        case Etapa::Base:
            if (!conferirBase(receita) && lerAparencia(veiculo) == antes) {
                presetEscolhido = receita.presetBaseAlternativo;
                modsdk::game::vehicle::apply_preset(veiculo, presetEscolhido);
            }
            etapa = Etapa::Alternativa;
            break;
        case Etapa::Alternativa:
            baseConfirmada = conferirBase(receita);
            removerRastreadorDoPreset(veiculo);
            montar(kit);
            etapa = Etapa::Kit;
            break;
        case Etapa::Kit:
            if (!confere(kit)) montar(kit, true);
            selecionarCores();
            etapa = Etapa::Pecas;
            break;
        case Etapa::Pecas:
            for (const auto slot : slotsDoEnvelopamento) trocar(slot, 0);
            for (const auto& peca : receita.pecas.subspan(1)) montar(peca);
            etapa = Etapa::Conferir;
            break;
        case Etapa::Conferir:
            for (const auto& peca : receita.pecas.subspan(1)) montar(peca, true);
            etapa = Etapa::Cor;
            break;
        case Etapa::Cor:
            pintar(false);
            etapa = Etapa::Repetir;
            break;
        case Etapa::Repetir:
            pintar(true);
            if (!principal()) {
                if (envelopamento) trocar(slotsDoEnvelopamento[0], envelopamento);
                else if (pretoDeFabrica) trocar(slotFabrica, pretoDeFabrica);
            }
            etapa = Etapa::Restaurar;
            break;
        case Etapa::Restaurar:
            recuperar();
            etapa = Etapa::Final;
            break;
        case Etapa::Final:
            return verificar();
        }
        return Resultado::Aguardando;
    }

};

}  // namespace aparencia
