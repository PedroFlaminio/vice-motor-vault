#pragma once

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <string_view>
#include <vector>
#include <wincodec.h>
#include <wrl/client.h>

#include "imgui.h"
#include "modsdk/log.hpp"
#include "catalogo.hpp"
#include "retratos_individuais.hpp"

constexpr std::array<RetratoDoModelo, 20> retratosDoModelo{{
    {"akane", Compactos}, {"blista2", Compactos}, {"feroci", Compactos}, {"raiden", Compactos},
    {"cypher", Coupes}, {"devanity", Coupes}, {"dominator7", Coupes}, {"drafter", Coupes},
    {"elegy", Coupes}, {"fr36", Coupes}, {"futo", Coupes}, {"lasso", Coupes},
    {"penumbra", Coupes}, {"penumbraff", Coupes}, {"sugoi", Coupes}, {"sungrazer", Coupes},
    {"vectre", Coupes}, {"vigero3", Coupes}, {"windsor2", Coupes}, {"zion2", Coupes},
}};

constexpr int inicioDosRetratosAdicionais = 24 + static_cast<int>(retratosDoModelo.size());
constexpr int tamanhoMaximoDaFolha = 16;
constexpr int inicioDosRetratosDeVariantes = inicioDosRetratosAdicionais +
    static_cast<int>(folhasIndividuais.size()) * tamanhoMaximoDaFolha;
enum class ArteInterface { Logo, Estrela, Favorito, Fechar, CruzPS, CirculoPS, QuadradoPS, TrianguloPS, Total };
constexpr int inicioDaInterface = inicioDosRetratosDeVariantes + static_cast<int>(std::size(configuracoesVeiculos));

inline int indiceDoRetrato(std::string_view codigo, Classe classe) {
    for (size_t i = 0; i < retratosDoModelo.size(); ++i) {
        if (retratosDoModelo[i].classe == classe && retratosDoModelo[i].codigo == codigo) {
            return 24 + static_cast<int>(i);
        }
    }
    if (classe != Compactos && classe != Coupes) {
        for (size_t i = 0; i < folhasIndividuais.size(); ++i) {
            const auto& retratos = folhasIndividuais[i].retratos;
            const auto achou = std::ranges::find(retratos, codigo, &RetratoDoModelo::codigo);
            if (achou != retratos.end() && !codigo.empty()) {
                return inicioDosRetratosAdicionais +
                    static_cast<int>(i * tamanhoMaximoDaFolha + (achou - retratos.begin()));
            }
        }
    }
    return -1;
}

class ImagensDoCatalogo {
public:
    void prepararInterface(const std::filesystem::path& pasta) {
        if (atlas_ != ImGui::GetIO().Fonts || !tentadas_[inicioDasFolhasInterface_]) carregar(pasta, Todas);
    }

    void carregar(const std::filesystem::path& pasta, Classe categoria, std::span<const int> retratosDaLista = {}) {
        auto* atual = ImGui::GetIO().Fonts;
        if (!atual->RendererHasTextures || atual->Locked || pasta.empty()) return;
        if (atlas_ != atual) {
            atlas_ = atual;
            imagens_.fill(ImFontAtlasRectId_Invalid);
            tentadas_.fill(false);
            ultimaCategoria_ = Todas;
        }
        const bool listaMista = categoria == Recentes || categoria == Favoritos;
        if (!listaMista && ultimaCategoria_ == categoria && tentadas_.front()) return;
        ultimaCategoria_ = categoria;

        std::array<bool, totalFolhas_> usar{};
        for (size_t i = 0; i < folhas_.size(); ++i) {
            usar[i] = folhas_[i].categoria == Todas || folhas_[i].categoria == categoria;
        }
        for (size_t i = 0; i < folhasIndividuais.size(); ++i) {
            usar[folhas_.size() + i] = std::ranges::any_of(folhasIndividuais[i].retratos, [categoria](const auto& retrato) {
                return !retrato.codigo.empty() && retrato.classe == categoria;
            });
        }
        for (size_t i = 0; i < std::size(configuracoesVeiculos); ++i) {
            usar[inicioDasFolhasDeVariantes_ + i] = configuracoesVeiculos[i].categoria == categoria;
        }
        if (listaMista) {
            for (size_t i = 2; i < inicioDasFolhasInterface_; ++i) {
                const auto folha = folhaPorIndice(i);
                const int inicio = static_cast<int>(folha.inicio);
                const int fim = inicio + static_cast<int>(folha.colunas * folha.linhas);
                usar[i] = std::ranges::any_of(retratosDaLista, [inicio, fim](int retrato) {
                    return retrato >= inicio && retrato < fim;
                });
            }
        }
        for (size_t i = inicioDasFolhasInterface_; i < totalFolhas_; ++i) usar[i] = true;
        for (size_t i = 2; i < totalFolhas_; ++i) {
            if (tentadas_[i] && !usar[i]) descarregarFolha(i);
        }
        const auto faltaFolha = [&](size_t i) {
            return !tentadas_[i] && usar[i];
        };
        bool algumaPendente = false;
        for (size_t i = 0; i < totalFolhas_; ++i) algumaPendente |= faltaFolha(i);
        if (!algumaPendente) return;

        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(com) && com != RPC_E_CHANGED_MODE) {
            modsdk::log::warn("Inicialização das imagens falhou ({:08x}).", static_cast<unsigned>(com));
            return;
        }
        {
            Microsoft::WRL::ComPtr<IWICImagingFactory> fabrica;
            const auto resultado = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                                   IID_PPV_ARGS(fabrica.GetAddressOf()));
            if (FAILED(resultado)) {
                modsdk::log::warn("Windows Imaging Component indisponível ({:08x}).", static_cast<unsigned>(resultado));
            }
            for (size_t i = 0; i < totalFolhas_; ++i) {
                if (!faltaFolha(i)) continue;
                tentadas_[i] = true;
                if (SUCCEEDED(resultado)) {
                    const auto folha = folhaPorIndice(i);
                    std::error_code erro;
                    if (std::filesystem::is_regular_file(pasta / folha.arquivo, erro)) {
                        carregarFolha(*fabrica.Get(), pasta, folha);
                    }
                }
            }
        }
        if (SUCCEEDED(com)) CoUninitialize();
    }

    bool temImagem(int indice) const {
        return atlas_ && indice >= 0 && indice < static_cast<int>(imagens_.size()) &&
            imagens_[indice] != ImFontAtlasRectId_Invalid;
    }

    bool desenhar(ImDrawList& desenho, int indice, ImVec2 inicio, ImVec2 fim) const {
        if (!temImagem(indice)) return false;
        ImFontAtlasRect r{};
        if (!atlas_->GetCustomRect(imagens_[indice], &r)) return false;

        const float du = r.uv1.x - r.uv0.x;
        const float dv = r.uv1.y - r.uv0.y;
        ImVec2 uv0{r.uv0.x + du * 0.008f, r.uv0.y + dv * 0.13f};
        ImVec2 uv1{r.uv1.x - du * 0.008f, r.uv1.y - dv * 0.13f};
        if (indice >= 24 && indice < 28) std::swap(uv0.x, uv1.x);
        desenho.AddImageRounded(atlas_->TexRef, inicio, fim, uv0, uv1, IM_COL32_WHITE, 7, ImDrawFlags_RoundCornersTop);
        return true;
    }

    bool desenharInterface(ImDrawList& desenho, ArteInterface arte, ImVec2 inicio, ImVec2 fim,
                           ImU32 cor = IM_COL32_WHITE) const {
        const int indice = inicioDaInterface + static_cast<int>(arte);
        ImFontAtlasRect r{};
        if (!temImagem(indice) || !atlas_->GetCustomRect(imagens_[indice], &r)) return false;
        desenho.AddImage(atlas_->TexRef, inicio, fim, r.uv0, r.uv1, cor);
        return true;
    }

private:
    struct Folha {
        const wchar_t* arquivo;
        Classe categoria;
        UINT inicio;
        UINT colunas;
        UINT linhas;
        UINT tamanho{192};
    };
    static constexpr std::array<Folha, 5> folhas_{{
        {L"cards-terrestres.png", Todas, 0, 4, 3},
        {L"cards-especiais.png", Todas, 12, 4, 3},
        {L"cards-compactos.png", Compactos, 24, 2, 2},
        {L"cards-cupes-a.png", Coupes, 28, 4, 2},
        {L"cards-cupes-b.png", Coupes, 36, 4, 2},
    }};
    static constexpr size_t inicioDasFolhasDeVariantes_ = folhas_.size() + folhasIndividuais.size();
    static constexpr size_t inicioDasFolhasInterface_ = inicioDasFolhasDeVariantes_ + std::size(configuracoesVeiculos);
    static constexpr std::array<const wchar_t*, static_cast<size_t>(ArteInterface::Total)> interface_{
        L"ui-logo.png", L"ui-favorite.png", L"ui-favorite-on.png", L"ui-close.png",
        L"ui-ps-cross.png", L"ui-ps-circle.png", L"ui-ps-square.png", L"ui-ps-triangle.png"
    };
    static constexpr size_t totalFolhas_ = inicioDasFolhasInterface_ + interface_.size();

    static Folha folhaPorIndice(size_t indice) {
        if (indice < folhas_.size()) return folhas_[indice];
        if (indice >= inicioDasFolhasInterface_) {
            const auto i = indice - inicioDasFolhasInterface_;
            return {interface_[i], Todas, static_cast<UINT>(inicioDaInterface + i), 1, 1, i == 0 ? 128u : 64u};
        }
        if (indice >= inicioDasFolhasDeVariantes_) {
            const auto i = indice - inicioDasFolhasDeVariantes_;
            const auto& config = configuracoesVeiculos[i];
            return {config.retrato, config.categoria, static_cast<UINT>(inicioDosRetratosDeVariantes + i), 1, 1};
        }
        const auto i = indice - folhas_.size();
        const auto& individual = folhasIndividuais[i];
        return {individual.arquivo, Todas, static_cast<UINT>(inicioDosRetratosAdicionais + i * tamanhoMaximoDaFolha),
                individual.colunas, individual.linhas};
    }

    void descarregarFolha(size_t indice) {
        const auto folha = folhaPorIndice(indice);
        for (UINT i = 0; i < folha.colunas * folha.linhas; ++i) {
            auto& id = imagens_[folha.inicio + i];
            if (id == ImFontAtlasRectId_Invalid) continue;
            atlas_->RemoveCustomRect(id);
            id = ImFontAtlasRectId_Invalid;
        }
        tentadas_[indice] = false;
    }

    void carregarFolha(IWICImagingFactory& fabrica, const std::filesystem::path& pasta, const Folha& folha) {
        const auto caminho = pasta / folha.arquivo;
        const UINT tamanho = folha.tamanho;
        const UINT largura = tamanho * folha.colunas;
        const UINT altura = tamanho * folha.linhas;
        const UINT passo = largura * 4;
        using Microsoft::WRL::ComPtr;
        ComPtr<IWICBitmapDecoder> decodificador;
        ComPtr<IWICBitmapFrameDecode> quadro;
        ComPtr<IWICBitmapScaler> escala;
        ComPtr<IWICFormatConverter> conversor;
        HRESULT resultado;
        if (FAILED(resultado = fabrica.CreateDecoderFromFilename(caminho.c_str(), nullptr, GENERIC_READ,
                                                                 WICDecodeMetadataCacheOnDemand, &decodificador)) ||
            FAILED(resultado = decodificador->GetFrame(0, &quadro)) ||
            FAILED(resultado = fabrica.CreateBitmapScaler(&escala)) ||
            FAILED(resultado = escala->Initialize(quadro.Get(), largura, altura, WICBitmapInterpolationModeFant)) ||
            FAILED(resultado = fabrica.CreateFormatConverter(&conversor)) ||
            FAILED(resultado = conversor->Initialize(escala.Get(), GUID_WICPixelFormat32bppRGBA,
                                                     WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) {
            modsdk::log::warn("A folha de imagens não abriu ({:08x}).", static_cast<unsigned>(resultado));
            return;
        }

        std::vector<BYTE> pixels(passo * altura);
        resultado = conversor->CopyPixels(nullptr, passo, static_cast<UINT>(pixels.size()), pixels.data());
        if (FAILED(resultado)) {
            modsdk::log::warn("A folha de imagens não pôde ser lida ({:08x}).", static_cast<unsigned>(resultado));
            return;
        }
        if (!atlas_->TexData || atlas_->TexData->BytesPerPixel != 4) return;
        atlas_->TexPixelsUseColors = true;
        for (UINT i = 0; i < folha.colunas * folha.linhas; ++i) {
            ImFontAtlasRect destino{};
            auto id = atlas_->AddCustomRect(tamanho, tamanho, &destino);
            if (id == ImFontAtlasRectId_Invalid) {
                // Growing the atlas may require an intermediate allocation.
                id = atlas_->AddCustomRect(tamanho, tamanho, &destino);
            }
            if (id == ImFontAtlasRectId_Invalid) {
                modsdk::log::warn("A imagem {} não coube no atlas.", folha.inicio + i);
                continue;
            }
            imagens_[folha.inicio + i] = id;
            const UINT x = i % folha.colunas * tamanho;
            const UINT topo = i / folha.colunas * tamanho;
            for (UINT y = 0; y < tamanho; ++y) {
                std::memcpy(atlas_->TexData->GetPixelsAt(destino.x, destino.y + y),
                            pixels.data() + (topo + y) * passo + x * 4, tamanho * 4);
            }
        }
    }

    ImFontAtlas* atlas_{};
    Classe ultimaCategoria_ = Todas;
    std::array<bool, totalFolhas_> tentadas_{};
    std::array<ImFontAtlasRectId, inicioDaInterface + interface_.size()> imagens_{};
};
