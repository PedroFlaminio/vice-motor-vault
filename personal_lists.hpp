#pragma once

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include <windows.h>
#include "language.hpp"

struct IdentidadeVeiculo {
    std::string codigo;
    uint32_t preset{};
    bool operator==(const IdentidadeVeiculo&) const = default;

    bool corresponde(std::string_view modelo, uint32_t variante) const {
        return codigo == modelo && preset == variante;
    }
};

struct ListasPessoais {
    std::vector<IdentidadeVeiculo> recentes;
    std::vector<IdentidadeVeiculo> favoritos;
    Idioma idioma = Idioma::Ingles;
};

class HistoricoVeiculos {
public:
    static constexpr size_t limiteRecentes = 16;

    void abrir(std::filesystem::path arquivo) {
        const std::lock_guard trava(mutex_);
        arquivo_ = std::move(arquivo);
        listas_ = {};
        std::ifstream entrada(arquivo_);
        std::string linha;
        if (!std::getline(entrada, linha) || (linha != "vehicle-lists 1" && linha != "veiculos-listas 1")) return;

        while (std::getline(entrada, linha)) {
            if (linha == "L\tpt-BR") {
                listas_.idioma = Idioma::Portugues;
                continue;
            }
            std::istringstream campos(linha);
            char tipo{};
            IdentidadeVeiculo id;
            if (!(campos >> tipo >> id.codigo >> std::hex >> id.preset) ||
                !(campos >> std::ws).eof() || (tipo != 'R' && tipo != 'F') ||
                id.codigo.empty() || id.codigo.size() > 64 ||
                id.codigo.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") != std::string::npos) continue;
            auto& lista = tipo == 'R' ? listas_.recentes : listas_.favoritos;
            if ((tipo == 'R' && lista.size() == limiteRecentes) || std::ranges::find(lista, id) != lista.end()) continue;
            lista.push_back(std::move(id));
        }
    }

    ListasPessoais ler() const {
        const std::lock_guard trava(mutex_);
        return listas_;
    }

    bool registrar(IdentidadeVeiculo id) {
        const std::lock_guard trava(mutex_);
        auto& recentes = listas_.recentes;
        std::erase(recentes, id);
        recentes.insert(recentes.begin(), std::move(id));
        if (recentes.size() > limiteRecentes) recentes.pop_back();
        return salvar();
    }

    bool alternarFavorito(IdentidadeVeiculo id) {
        const std::lock_guard trava(mutex_);
        auto& favoritos = listas_.favoritos;
        if (!std::erase(favoritos, id)) favoritos.insert(favoritos.begin(), std::move(id));
        return salvar();
    }

    bool alterarIdioma(Idioma idioma) {
        const std::lock_guard trava(mutex_);
        if (listas_.idioma == idioma) return true;
        listas_.idioma = idioma;
        return salvar();
    }

private:
    bool salvar() const {
        if (arquivo_.empty()) return false;
        auto temporario = arquivo_;
        temporario += L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
        std::ofstream saida(temporario, std::ios::trunc);
        saida << "vehicle-lists 1\n" << std::hex;
        if (listas_.idioma == Idioma::Portugues) saida << "L\tpt-BR\n";
        for (const auto& id : listas_.recentes) saida << "R\t" << id.codigo << '\t' << id.preset << '\n';
        for (const auto& id : listas_.favoritos) saida << "F\t" << id.codigo << '\t' << id.preset << '\n';
        saida.close();
        if (saida && MoveFileExW(temporario.c_str(), arquivo_.c_str(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
        std::error_code erro;
        std::filesystem::remove(temporario, erro);
        return false;
    }

    mutable std::mutex mutex_;
    std::filesystem::path arquivo_;
    ListasPessoais listas_;
};
