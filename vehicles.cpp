#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

#include "imgui.h"
#include "modsdk/game/camera.hpp"
#include "modsdk/game/catalog_types.hpp"
#include "modsdk/game/controls.hpp"
#include "modsdk/game/ped.hpp"
#include "modsdk/game/spawn.hpp"
#include "modsdk/game/vehicle.hpp"
#include "modsdk/log.hpp"

#include "catalog.hpp"
#include "appearance.hpp"
#include "controller.hpp"
#include "render_area.hpp"
#include "fonts.hpp"
#include "images.hpp"
#include "personal_lists.hpp"
#include "icons.hpp"

namespace {

using namespace modsdk::game;
namespace natives = modsdk::natives;

struct Mensagem {
    Texto texto;
    unsigned cor;
};

// Neon purple accents on dark violet surfaces.
constexpr unsigned fundo = 0x100a1c;
constexpr unsigned painel = 0x191029;
constexpr unsigned superficie = 0x211637;
constexpr unsigned hover = 0x35204c;
constexpr unsigned borda = 0x563771;
constexpr unsigned texto = 0xf8efff;
constexpr unsigned secundario = 0xc3afd7;
constexpr unsigned destaque = 0xcf85ff;
constexpr unsigned verde = 0x4ade80;
constexpr unsigned aviso = 0xfbbf24;

constexpr Mensagem escolha{{"Select a vehicle.", "Selecione um veículo."}, secundario};
constexpr Mensagem gerado{{"Vehicle spawned.", "Veículo gerado."}, verde};
constexpr Mensagem semPersonagem{{"Wait for your character to enter the world.", "Aguarde o personagem entrar no mundo."}, aviso};
constexpr Mensagem ocupado{{"Clear the space in front of your character.", "Libere espaço à frente do personagem."}, aviso};
constexpr Mensagem semAgua{{"Move closer to the water and face it.", "Aproxime-se da água e olhe na direção dela."}, aviso};
constexpr Mensagem semFuncao{{"The loader could not find the spawn function.", "O loader não encontrou a função de spawn."}, aviso};
constexpr Mensagem falha{{"Could not spawn the vehicle.", "Não foi possível gerar o veículo."}, aviso};
constexpr Mensagem falhaModelo{{"The model could not load. Try again.", "O modelo não carregou. Tente novamente."}, aviso};
constexpr Mensagem falhaPreset{{"Vehicle spawned. The preset could not be applied.", "O veículo foi gerado. A configuração falhou."}, aviso};
constexpr Mensagem especialAplicado{{"Special vehicle spawned.", "Veículo especial gerado."}, verde};
constexpr Mensagem batmobileParcial{{"Batmobile built. Check mod.log for unverified parts.", "Batmóvel gerado. Veja as peças sem confirmação no mod.log."}, aviso};
constexpr Mensagem especialParcial{{"Vehicle spawned. Some special parts were confirmed.", "Veículo gerado. Aparência especial confirmada em parte."}, aviso};
constexpr Mensagem especialIndisponivel{{"Vehicle spawned. Special appearance could not be confirmed.", "Veículo gerado. O jogo não confirmou a aparência especial."}, aviso};

struct Modelo {
    Classe classe;
    const char* codigo;
    std::string nome;
    Hash hash;
    const ConfiguracaoVeiculo* configuracao{};
    std::string nomeIngles;

    const std::string& nomeEm(Idioma idioma) const {
        return idioma == Idioma::Ingles && !nomeIngles.empty() ? nomeIngles : nome;
    }
    uint32_t preset() const { return configuracao ? configuracao->preset : 0; }
    IdentidadeVeiculo identidade() const { return {codigo, preset()}; }
    Classe categoriaDoMenu() const { return configuracao ? configuracao->categoria : classe; }
    int indiceDoCard() const {
        if (!configuracao) return indiceDoRetrato(codigo, classe);
        return inicioDosRetratosDeVariantes + static_cast<int>(configuracao - configuracoesVeiculos);
    }
};

struct VeiculoPendente {
    Vehicle veiculo;
    Hash modelo;
    bool abastecerAoEntrar;
    bool removerRastreador;
    bool iniciarMotor;
    ULONGLONG tentarApartirDe{};
    int verificacoes{};
};

struct ControleDeConsumo {
    Vehicle veiculo;
    Hash modelo;
    bool semConsumo{};
};

std::atomic<const Mensagem*> mensagem{&escolha};
std::atomic<const Modelo*> pedido{};
std::atomic<bool> painelAberto{false};
std::atomic<bool> recentralizar{false};
std::atomic<bool> catalogoSolicitado{false};
std::atomic<bool> catalogoPronto{false};
std::vector<Modelo> modelos;
std::array<int, Todas> contagem{};
std::vector<VeiculoPendente> veiculosPendentes;
std::vector<ControleDeConsumo> veiculosComCombustivel;
std::atomic<bool> combustivelInfinito{false};
bool podeAlterarConsumo = false;
bool ultimoConsumoInfinito = false;
ULONGLONG tentarConsumoEm{};
const modsdk_api* apiMod{};
modsdk_mod* esteMod{};
std::filesystem::path logOverlay;
std::filesystem::path pastaMod;
ImagensDoCatalogo imagens;
HistoricoVeiculos historico;
spawn::VehicleSpawn spawnVeiculo;
aparencia::Aplicacao aparenciaPendente;
Vehicle ultimoVeiculoGerado{};
Vector3 localBarco{};
float rumoBarco{};
Cam cameraPainel{};
Vector3 rotacaoTravada{};
bool rotacaoSalva = false;

Classe categoria(int classe) {
    constexpr Classe classes[] = {
        Compactos, Sedas, SUVs, Coupes, Muscle, Classicos, Esportivos, Super,
        Motos, OffRoad, Industriais, Utilitarios, Vans, Bicicletas, Barcos,
        Helicopteros, Avioes, Servicos, Emergencia, Militares, Comerciais, Outros,
        OffRoad, Utilitarios, Utilitarios, Utilitarios, Militares, Militares,
        Industriais, Picapes
    };
    static_assert(catalog::kPickups == 29);
    return classe >= 0 && classe <= catalog::kPickups ? classes[classe] : Outros;
}

std::vector<Classe> categoriasVisiveis(bool pronto, bool recentes, bool favoritos) {
    std::vector<Classe> ordem;
    ordem.reserve(Todas + 3);
    if (recentes) ordem.push_back(Recentes);
    if (favoritos) ordem.push_back(Favoritos);
    if (!pronto || contagem[Especiais] > 0) ordem.push_back(Especiais);
    for (int i = 0; i < Especiais; ++i) {
        if (!pronto || contagem[i] > 0) ordem.push_back(static_cast<Classe>(i));
    }
    ordem.push_back(Todas);
    return ordem;
}

std::vector<const Modelo*> localizarModelos(const std::vector<IdentidadeVeiculo>& lista) {
    std::vector<const Modelo*> encontrados;
    encontrados.reserve(lista.size());
    for (const auto& id : lista) {
        const auto modelo = std::ranges::find_if(modelos, [&](const Modelo& item) {
            return id.corresponde(item.codigo, item.preset());
        });
        if (modelo != modelos.end()) encontrados.push_back(&*modelo);
    }
    return encontrados;
}

const char* tituloDaCategoria(Classe classe, Idioma idioma) {
    constexpr const char* ingles[] = {
        "Compacts", "Coupes", "Sedans", "SUVs", "Muscle", "Sports Classics", "Sports", "Supercars",
        "Motorcycles", "Bicycles", "Off-Road", "Pickups", "Vans", "Commercial", "Service", "Emergency",
        "Industrial", "Utility", "Boats", "Helicopters", "Planes", "Military", "Other", "Police", "Special Vehicles"
    };
    static_assert(std::size(ingles) == Todas);
    switch (classe) {
    case Recentes: return Texto{"Recents", "Recentes"}.em(idioma);
    case Favoritos: return Texto{"Favorites", "Favoritos"}.em(idioma);
    case Todas: return Texto{"All Vehicles", "Todos os veículos"}.em(idioma);
    default: return idioma == Idioma::Ingles ? ingles[classe] : categorias[classe];
    }
}

void montarCatalogo() {
    if (!natives::STREAMING::IS_MODEL_VALID(catalog::find_vehicle("tempesta")->hash)) return;
    const auto modelosDoSdk = catalog::vehicles();
    modelos.reserve(modelosDoSdk.size() + std::size(configuracoesVeiculos));
    for (const auto& modelo : modelosDoSdk) {
        const std::string_view codigo = modelo.name;
        if (codigo.find("trailer") != codigo.npos || codigo.ends_with("_dmg") ||
            codigo.ends_with("_frag") || codigo.starts_with("inflatable") ||
            codigo == "flatdeck" || codigo == "tankercar" || codigo == "muckspreader" ||
            codigo == "sprayer" || codigo == "spreader" ||
            !natives::STREAMING::IS_MODEL_VALID(modelo.hash)) continue;
        const int classe = catalog::vehicle_class(modelo);
        if (classe == catalog::kTrains || codigo.starts_with("freight") ||
            codigo.starts_with("train") || codigo.starts_with("metrotrain")) continue;
        const auto ref = std::ranges::find_if(referencias, [&](const Referencia& item) {
            return codigo == item.codigo;
        });
        const bool conhecido = ref != std::end(referencias);
        const Classe grupo = conhecido ? ref->classe : categoria(classe);
        const char* nomeEn = codigo == "bus2" ? "City Bus" : codigo == "ambulance" ? "Ambulance"
            : codigo == "firetruk2" ? "Fire Truck" : codigo == "forklift" ? "Forklift"
            : codigo == "tractor2" ? "Tractor" : "";
        modelos.push_back({grupo, modelo.name, conhecido ? ref->nome : catalog::label(codigo), modelo.hash, nullptr, nomeEn});
        ++contagem[grupo];
        for (const auto& config : configuracoesVeiculos) {
            if (codigo != config.codigo) continue;
            constexpr std::string_view sufixo = " policial";
            const std::string_view nome = config.nome;
            std::string nomeEn = config.nomeIngles ? config.nomeIngles : "";
            if (config.categoria == Policia && nome.ends_with(sufixo)) {
                nomeEn = codigo == "buffalo" ? "Classic Police Buffalo"
                    : "Police " + std::string(nome.substr(0, nome.size() - sufixo.size()));
            }
            modelos.push_back({grupo, modelo.name, config.nome, modelo.hash, &config, std::move(nomeEn)});
            ++contagem[config.categoria];
        }
    }
    std::ranges::sort(modelos, {}, &Modelo::nome);
    catalogoPronto.store(true);
    modsdk::log::info("Catálogo: {} de {} modelos, {} versões policiais e {} especiais",
        modelos.size() - contagem[Policia] - contagem[Especiais], modelosDoSdk.size(), contagem[Policia], contagem[Especiais]);
}

void atualizarMensagem(const Mensagem& estado) {
    mensagem.store(&estado);
}

// The game thread publishes milestones. The overlay owns input capture and dismissal.
enum class Fase { Espaco, Modelo, Posicao, Montagem, Rodas, Pintura, Finalizando, Pronto };
std::atomic<Fase> fase{Fase::Espaco};

constexpr Texto titulosFase[] = {
    {"Checking space", "Verificando espaço"},
    {"Loading model", "Carregando modelo"},
    {"Placing vehicle", "Posicionando veículo"},
    {"Applying preset", "Aplicando configuração"},
    {"Fitting parts", "Instalando peças"},
    {"Applying paint", "Aplicando pintura"},
    {"Finishing up", "Finalizando"},
    {"Ready", "Pronto"},
};

Fase faseDaMontagem(const aparencia::Aplicacao& montagem) {
    if (!montagem.config->receita) return Fase::Montagem;
    using Etapa = aparencia::Aplicacao::Etapa;
    switch (montagem.etapa) {
    case Etapa::Base:
    case Etapa::Alternativa: return Fase::Montagem;
    case Etapa::Kit:
    case Etapa::Pecas:
    case Etapa::Conferir: return Fase::Rodas;
    case Etapa::Cor:
    case Etapa::Repetir: return Fase::Pintura;
    default: return Fase::Finalizando;
    }
}

void atualizarFaseDoModelo() {
    fase.store(spawnVeiculo.model_loaded() ? Fase::Posicao : Fase::Modelo);
}

void concluir(const Mensagem& estado, bool gerou = false) {
    atualizarMensagem(estado);
    if (gerou) fase.store(Fase::Pronto);
    pedido.store(nullptr);
}

void solicitar(const Modelo& modelo) {
    // Only the overlay starts requests. Publish the model after resetting the stage.
    if (pedido.load()) return;
    fase.store(Fase::Espaco);
    pedido.store(&modelo);
}

void atualizarConsumo() {
    if (!podeAlterarConsumo) return;
    const bool infinito = combustivelInfinito.load();
    const auto agora = GetTickCount64();
    if (infinito == ultimoConsumoInfinito && (!tentarConsumoEm || agora < tentarConsumoEm)) return;
    ultimoConsumoInfinito = infinito;
    tentarConsumoEm = 0;

    std::erase_if(veiculosComCombustivel, [](const ControleDeConsumo& item) {
        return !entity::exists(item.veiculo) || entity::model(item.veiculo) != item.modelo;
    });
    for (auto& item : veiculosComCombustivel) {
        if (item.semConsumo == infinito) continue;
        if (vehicle::set_fuel_rate(item.veiculo, infinito ? 0.0f : 1.0f)) {
            item.semConsumo = infinito;
        } else {
            tentarConsumoEm = agora + 1000;
        }
    }
}

void prepararVeiculoGerado(Vehicle veiculo, const Modelo& modelo) {
    // Keep the vehicle out of traffic cleanup for this session.
    natives::ENTITY::SET_ENTITY_AS_MISSION_ENTITY(veiculo, true, true);
    const bool podeAbastecer = modelo.classe != Bicicletas && modsdk::function::have("RefuelVehicle");
    const bool abastecerAoEntrar = podeAbastecer && !vehicle::refuel(veiculo);
    if (modelo.classe != Bicicletas && podeAlterarConsumo) {
        std::erase_if(veiculosComCombustivel, [veiculo](const ControleDeConsumo& item) {
            return item.veiculo == veiculo || !entity::exists(item.veiculo);
        });
        const bool infinito = combustivelInfinito.load();
        const bool aplicado = infinito && vehicle::set_fuel_rate(veiculo, 0.0f);
        if (infinito && !aplicado) tentarConsumoEm = GetTickCount64() + 1000;
        veiculosComCombustivel.push_back({veiculo, modelo.hash, aplicado});
    }
    const bool removerRastreador = vehicle::trackers_available();
    const bool iniciarMotor = modelo.configuracao && modelo.configuracao->receita;
    if (!abastecerAoEntrar && !removerRastreador && !iniciarMotor) return;

    std::erase_if(veiculosPendentes, [veiculo](const VeiculoPendente& pendente) {
        return pendente.veiculo == veiculo || !entity::exists(pendente.veiculo);
    });
    veiculosPendentes.push_back({veiculo, modelo.hash, abastecerAoEntrar, removerRastreador, iniciarMotor});
}

void prepararVeiculoOcupado() {
    if (veiculosPendentes.empty()) return;
    const Ped personagem = player::ped();
    const Vehicle ocupadoAgora = personagem ? natives::PED::GET_VEHICLE_PED_IS_USING(personagem, false) : Vehicle{};
    if (!ocupadoAgora) return;
    const auto pendente = std::ranges::find(veiculosPendentes, ocupadoAgora, &VeiculoPendente::veiculo);
    if (pendente == veiculosPendentes.end() || !ped::in_vehicle(personagem, ocupadoAgora)) return;
    if (entity::model(ocupadoAgora) != pendente->modelo) {
        veiculosPendentes.erase(pendente);
        return;
    }

    const auto agora = GetTickCount64();
    if (agora < pendente->tentarApartirDe) return;
    if (pendente->abastecerAoEntrar) {
        vehicle::refuel(ocupadoAgora);
        pendente->abastecerAoEntrar = false;
    }
    if (pendente->iniciarMotor && vehicle::ped_in(ocupadoAgora, vehicle::kDriver) == personagem) {
        if (!vehicle::engine_running(ocupadoAgora)) aparencia::prepararPartida(ocupadoAgora);
        pendente->iniciarMotor = false;
    }
    if (pendente->removerRastreador) {
        const int removidos = vehicle::remove_trackers();
        if (removidos > 0) modsdk::log::info("Trackers removed: {}", removidos);
        // The tracker inventory may still be loading during the entry animation.
        const int restantes = vehicle::trackers();
        ++pendente->verificacoes;
        if (pendente->verificacoes < 5 && (pendente->verificacoes < 2 || restantes != 0)) {
            pendente->tentarApartirDe = agora + 500;
            return;
        }
        if (restantes != 0) modsdk::log::warn("Tracker check after entry: {}", restantes);
        pendente->removerRastreador = false;
    }
    if (pendente->iniciarMotor) return;
    veiculosPendentes.erase(pendente);
}

void fixarVisao() {
    constexpr float paraGraus = 180.0f / std::numbers::pi_v<float>;
    if (painelAberto.load()) {
        for (int grupo : {controls::kPlayer, controls::kCamera}) {
            controls::disable(controls::kLookLeftRight, grupo, true);
            controls::disable(controls::kLookUpDown, grupo, true);
        }
        if (!rotacaoSalva && entity::exists(player::ped()) && camera::gameplay_rendering()) {
            const float fov = camera::rendered_fov();
            if (fov > 1.0f && fov < 170.0f) {
                rotacaoTravada = camera::rendered_rotation();
                rotacaoSalva = true;
                cameraPainel = camera::create(camera::rendered_position(), rotacaoTravada, fov);
                if (camera::exists(cameraPainel)) {
                    camera::set_active(cameraPainel, true);
                    camera::render(true);
                } else {
                    cameraPainel = 0;
                }
            }
        }
        // Lock the gameplay camera direction when the current mode rejects a script camera.
        if (rotacaoSalva && camera::gameplay_rendering()) {
            camera::set_heading_pitch(rotacaoTravada.z * paraGraus, rotacaoTravada.x * paraGraus);
        }
    } else if (rotacaoSalva) {
        const bool mostrandoPainel = camera::rendering(cameraPainel);
        if (mostrandoPainel) {
            camera::set_heading_pitch(rotacaoTravada.z * paraGraus, rotacaoTravada.x * paraGraus);
            camera::render(false);
        }
        camera::destroy(cameraPainel);
        rotacaoSalva = false;
    }
}

void finalizarVeiculo(Vehicle veiculo, const Modelo& modelo, const Mensagem& estado) {
    fase.store(Fase::Finalizando);
    prepararVeiculoGerado(veiculo, modelo);
    if (!historico.registrar(modelo.identidade())) modsdk::log::warn("Não foi possível gravar os veículos recentes.");
    if (ultimoVeiculoGerado) {
        const bool preservado = ultimoVeiculoGerado != veiculo && entity::exists(ultimoVeiculoGerado);
        modsdk::log::info("Spawn de {}: veículo anterior {}", modelo.codigo,
            preservado ? "preservado" : "indisponível");
    }
    ultimoVeiculoGerado = veiculo;
    concluir(estado, true);
}

void tick(void*) {
    fixarVisao();
    atualizarConsumo();
    prepararVeiculoOcupado();
    if (catalogoSolicitado.load() && !catalogoPronto.load() && entity::exists(player::ped())) {
        montarCatalogo();
    }
    const Modelo* modelo = pedido.load();
    if (!modelo) return;

    if (aparenciaPendente.veiculo) {
        const auto veiculo = aparenciaPendente.veiculo;
        if (!entity::exists(veiculo)) {
            aparenciaPendente = {};
            concluir(falha);
            return;
        }
        const auto resultado = aparenciaPendente.avancar();
        if (resultado == aparencia::Resultado::Aguardando) {
            fase.store(faseDaMontagem(aparenciaPendente));
            return;
        }
        const bool personalizado = aparenciaPendente.config->receita != nullptr;
        aparenciaPendente = {};
        const Mensagem& estado = resultado == aparencia::Resultado::Aplicada ? especialAplicado
            : personalizado ? batmobileParcial
            : resultado == aparencia::Resultado::Parcial ? especialParcial : especialIndisponivel;
        finalizarVeiculo(veiculo, *modelo, estado);
        return;
    }

    if (spawnVeiculo.active()) {
        if (spawnVeiculo.step()) {
            atualizarFaseDoModelo();
            return;
        }
        const Vehicle veiculo = spawnVeiculo.vehicle();
        if (!entity::exists(veiculo)) {
            concluir(spawnVeiculo.model_loaded() ? falha : falhaModelo);
            return;
        }
        if (modelo->classe == Barcos) {
            entity::set_position(veiculo, localBarco, rumoBarco);
            entity::set_velocity(veiculo, {});
        }
        if (modelo->categoriaDoMenu() == Especiais && modelo->configuracao) {
            fase.store(Fase::Montagem);
            aparenciaPendente.iniciar(veiculo, *modelo->configuracao);
            return;
        }
        bool presetAplicado = true;
        if (const auto preset = modelo->preset()) {
            fase.store(Fase::Montagem);
            vehicle::apply_preset(veiculo, preset);
            presetAplicado = modsdk::native::last_error() == MODSDK_OK;
            if (!presetAplicado) modsdk::log::warn("Falha ao aplicar o preset {:08X} de {}", preset, modelo->nome);
        }
        finalizarVeiculo(veiculo, *modelo, presetAplicado ? gerado : falhaPreset);
        return;
    }

    const Ped personagem = player::ped();
    if (!entity::exists(personagem) || player::dead()) {
        concluir(semPersonagem);
        return;
    }

    // VehicleSpawn uses the same offset when placing the vehicle on the ground.
    auto destino = entity::offset_to_world(personagem, {0.0f, 5.8f, 0.0f});
    if (modelo->classe == Barcos) {
        float nivel = 0;
        if (!water_height({destino.x, destino.y, destino.z + 2.0f}, nivel, false) ||
            std::abs(nivel - destino.z) > 8.0f) {
            concluir(semAgua);
            return;
        }
        destino.z = nivel + 0.4f;
        localBarco = destino;
        rumoBarco = entity::heading(personagem);
    }
    if (occupied(destino, 2.5f, personagem)) {
        concluir(ocupado);
        return;
    }
    if (!spawn::can_spawn_vehicles()) {
        concluir(semFuncao);
        return;
    }

    if (!spawnVeiculo.start(modelo->hash)) {
        modsdk::log::warn("Falha ao gerar {}", modelo->codigo);
        concluir(falha);
        return;
    }
    atualizarFaseDoModelo();
}

ImVec4 cor(unsigned rgb) {
    return {float((rgb >> 16) & 255) / 255, float((rgb >> 8) & 255) / 255, float(rgb & 255) / 255, 1};
}

bool contem(std::string_view nome, std::string_view busca) {
    return std::search(nome.begin(), nome.end(), busca.begin(), busca.end(),
        [](char a, char b) {
            const auto minuscula = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
            return minuscula(a) == minuscula(b);
        }) != nome.end() || busca.empty();
}

void abrirPainel() {
    if (!apiMod->overlay_ready()) return;
    catalogoSolicitado.store(true);
    recentralizar.store(true);
    apiMod->overlay_capture_input(esteMod, 1);
    painelAberto.store(true);
}

void fecharPainel() {
    painelAberto.store(false);
    apiMod->overlay_capture_input(esteMod, 0);
}

enum class AcaoCard { Nenhuma, Gerar, Favoritar };

bool botaoFavorito(ImVec2 tamanho, bool favorito, Idioma idioma) {
    ImGui::PushStyleColor(ImGuiCol_Button, cor(painel));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, cor(hover));
    const Texto legendaFavorito = favorito ? Texto{"Remove favorite (X / Square)", "Remover favorito (X / Quadrado)"}
        : Texto{"Add favorite (X / Square)", "Adicionar aos favoritos (X / Quadrado)"};
    const bool favorita = icones::botao(imagens, "##favorite", icones::Tipo::Estrela,
        favorito ? ArteInterface::Favorito : ArteInterface::Estrela, legendaFavorito.em(idioma),
        tamanho, ImGui::GetColorU32(cor(favorito ? aviso : texto)), favorito, 0.84f);
    ImGui::PopStyleColor(2);
    return favorita;
}

std::string abreviarTitulo(std::string_view titulo, float largura) {
    constexpr char reticencias[] = "...";
    const float larguraReticencias = ImGui::CalcTextSize(reticencias).x;
    if (largura <= larguraReticencias) return reticencias;
    const char* fim = titulo.data();
    // Let ImGui find the last fitting UTF-8 code point before adding the suffix.
    ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), largura - larguraReticencias, 0.0f,
        titulo.data(), titulo.data() + titulo.size(), &fim);
    while (fim > titulo.data() && fim[-1] == ' ') --fim;
    return std::string(titulo.data(), fim) + reticencias;
}

AcaoCard cartaoDoVeiculo(const Modelo& modelo, bool selecionado, bool emFoco, bool favorito,
                         float largura, Idioma idioma, bool emLista) {
    const float foto = emLista ? 0 : largura * 0.72f;
    const float rodape = ImGui::GetFrameHeight() + 10;
    const float larguraFavorito = (std::min)(rodape, largura * 0.45f);
    const float areaNome = largura - larguraFavorito;
    const auto inicio = ImGui::GetCursorScreenPos();
    const ImVec2 fim{inicio.x + largura, inicio.y + foto + rodape};
    auto* desenho = ImGui::GetWindowDrawList();
    const auto pintar = [](unsigned rgb) { return ImGui::ColorConvertFloat4ToU32(cor(rgb)); };
    const bool visivel = ImGui::IsRectVisible(inicio, fim);
    ImGui::BeginGroup();
    if (visivel) desenho->AddRectFilled(inicio, fim, pintar(selecionado ? borda : superficie), 7);
    bool clicou = false;
    if (!emLista) {
        clicou = ImGui::InvisibleButton("##photo", {largura, foto}, ImGuiButtonFlags_EnableNav);
        if (ImGui::IsItemVisible()) {
            Classe ilustracao = modelo.classe;
            if (ilustracao == Militares) {
                const std::string_view codigo = modelo.codigo;
                if (codigo == "lazer") ilustracao = Avioes;
                if (codigo == "buzzard" || codigo == "cargobob" || codigo == "valkyrie") ilustracao = Helicopteros;
            }
            const ImVec2 fimFoto{fim.x, inicio.y + foto};
            const int retrato = modelo.indiceDoCard();
            if (retrato < 0 || !imagens.desenhar(*desenho, retrato, inicio, fimFoto)) {
                imagens.desenhar(*desenho, ilustracao, inicio, fimFoto);
            }
        }
    }
    ImGui::SetCursorScreenPos({inicio.x, inicio.y + foto});
    clicou |= ImGui::InvisibleButton("##name", {areaNome, rodape}, ImGuiButtonFlags_EnableNav);
    const auto& nome = modelo.nomeEm(idioma);
    if (ImGui::IsItemVisible()) {
        const auto origem = ImGui::GetItemRectMin();
        const float larguraNome = areaNome - 10;
        const bool truncado = ImGui::CalcTextSize(nome.c_str()).x > larguraNome;
        const auto abreviado = truncado ? abreviarTitulo(nome, larguraNome) : std::string{};
        desenho->PushClipRect(origem, {origem.x + areaNome - 2, origem.y + rodape}, true);
        desenho->AddText({origem.x + 8, origem.y + (rodape - ImGui::GetTextLineHeight()) * 0.5f}, pintar(texto),
            truncado ? abreviado.c_str() : nome.c_str());
        desenho->PopClipRect();
        if (truncado && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", nome.c_str());
    }
    ImGui::SameLine(0, 0);
    const bool clicouFavorito = botaoFavorito({larguraFavorito, rodape}, favorito, idioma);
    ImGui::EndGroup();
    const bool foco = clicou || clicouFavorito || (emFoco && selecionado);
    if (visivel) desenho->AddRect(inicio, fim, pintar(foco && !emLista ? destaque : borda), 7,
        foco && !emLista ? 2.0f : 1.0f);
    if (clicouFavorito) return AcaoCard::Favoritar;
    return clicou && !pedido.load() ? AcaoCard::Gerar : AcaoCard::Nenhuma;
}

void desenharCarregamento(const Modelo& modelo, Idioma idioma, ImVec2 escala, ImFont* normal, ImFont* titulo) {
    // Search results are text-only. Load only the selected portrait sheet when needed.
    const int retrato = modelo.indiceDoCard();
    if (retrato >= 0 && !imagens.temImagem(retrato)) imagens.carregar(pastaMod, Recentes, {&retrato, 1});
    const ImVec2 tela = ImGui::GetIO().DisplaySize;
    const float u = (std::min)({std::clamp(tela.y * 0.018f, 16.f, 27.f), tela.x / 30.f, tela.y / 9.f});
    const ImVec2 tamanho{27.f * u, 7.2f * u};
    ImGui::SetNextWindowPos({tela.x * 0.5f, tela.y * 0.5f}, ImGuiCond_Always, {0.5f, 0.5f});
    ImGui::SetNextWindowSize(tamanho, ImGuiCond_Always);
    constexpr auto flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground;
    const bool visivel = ImGui::Begin("###vmv_loading", nullptr, flags);
    auto* d = ImGui::GetWindowDrawList();
    if (visivel) {
        const auto origem = ImGui::GetWindowPos();
        const auto p = [&](float x, float y) { return ImVec2{origem.x + x * u, origem.y + y * u}; };
        const auto tinta = [](unsigned rgb) { return ImGui::ColorConvertFloat4ToU32(cor(rgb)); };
        const auto atual = fase.load();
        const auto tempo = static_cast<float>(std::fmod(ImGui::GetTime(), 60.0));
        const float angulo = tempo * 2.f * std::numbers::pi_v<float>;
        const ImU32 lilas = tinta(destaque);
        d->PushClipRect(origem, p(27, 7.2f), false);
        d->AddRectFilled(origem, p(27, 7.2f), tinta(fundo), u * 0.7f);
        d->AddRect(p(0.04f, 0.04f), p(26.96f, 7.16f), tinta(borda), u * 0.7f, u * 0.08f);
        const auto a = p(0.75f, 0.75f), b = p(8.45f, 6.45f);
        d->AddRectFilled(a, b, tinta(superficie), 7);
        if (!imagens.desenhar(*d, retrato, a, b)) {
            imagens.desenharInterface(*d, ArteInterface::Logo, p(2.65f, 1.65f), p(6.55f, 5.55f));
        }

        ImGui::PushFont(titulo ? titulo : normal, 1.36f * u);
        const auto& nome = modelo.nomeEm(idioma);
        const float largura = 16.3f * u;
        const auto curto = ImGui::CalcTextSize(nome.c_str()).x > largura ? abreviarTitulo(nome, largura) : std::string{};
        d->AddText(p(9.5f, 1.13f), tinta(texto), curto.empty() ? nome.c_str() : curto.c_str());
        ImGui::PopFont();

        const auto centro = p(9.95f, 3.73f);
        d->AddCircle(centro, 0.38f * u, tinta(borda), 32, 0.105f * u);
        d->PathArcTo(centro, 0.38f * u, angulo, angulo + 4.2f, 24);
        d->PathStroke(lilas, 0.105f * u);
        ImGui::PushFont(normal, 0.95f * u);
        d->AddText(p(10.82f, 3.73f - ImGui::GetTextLineHeight() / (2.f * u)), tinta(secundario),
            titulosFase[static_cast<size_t>(atual)].em(idioma));
        ImGui::PopFont();

        // Light one segment per real stage. Only the current segment pulses.
        const int etapas = modelo.configuracao && modelo.configuracao->receita ? 7 : modelo.preset() ? 5 : 4;
        int indice = static_cast<int>(atual);
        if (atual == Fase::Finalizando) indice = etapas - 1;
        if (atual == Fase::Pronto) indice = etapas;
        const float passo = 16.5f / etapas;
        const float pulso = 0.76f + 0.24f * std::sin(angulo);
        const auto ativa = ImGui::ColorConvertFloat4ToU32({1.f, 0.43f, 0.78f, pulso});
        for (int i = 0; i < etapas; ++i) {
            const float x = 9.5f + passo * i;
            d->AddRectFilled(p(x, 5.39f), p(x + passo - 0.2f, 5.66f),
                i < indice ? lilas : i == indice ? ativa : tinta(hover), 0.13f * u);
        }
        d->PopClipRect();
    }
    ImGui::End();
    if (escala.x != 1 || escala.y != 1) ajustarDesenho(*d, escala);
}

void desenharPainel(Controle pad, bool primeiroQuadro, ImVec2 escala, const Modelo* carregando) {
    static Classe classe = Especiais;
    static bool categoriaInicialDefinida = false;
    static const Modelo* selecionado = nullptr;
    static char busca[96]{};
    static bool voltarAoTopo = true;
    static bool controleNosModelos = false;
    static Navegacao nav;
    static std::vector<const Modelo*> filtrados;
    static std::vector<int> retratosPessoais;
    static ImVec2 deslocamento{};
    std::array<ImDrawList*, 4> listas{};
    int totalListas = 0;
    bool aberto = true;
    bool moverRolagem = false;
    const Direcao direcao = nav.atualizar(pad, ImGui::GetTime(), primeiroQuadro);
    const auto pessoais = historico.ler();
    Idioma idioma = pessoais.idioma;
    const auto tr = [&](const char* en, const char* pt) { return Texto{en, pt}.em(idioma); };
    const auto trocarIdioma = [&](Idioma novo) {
        if (!historico.alterarIdioma(novo)) modsdk::log::warn("Could not save the display language.");
        idioma = novo;
    };

    const ImVec2 tela = ImGui::GetIO().DisplaySize;
    if (tela.x <= 0 || tela.y <= 0) return;
    imagens.prepararInterface(pastaMod);
    auto* fonteNormal = fonteDoPainel("segoeui.ttf", L"segoeui.ttf");
    auto* fonteTitulo = fonteDoPainel("seguisb.ttf", L"seguisb.ttf");
    if (carregando) {
        if (nav.retorno || ImGui::IsKeyPressed(ImGuiKey_Escape, false)) fecharPainel();
        else desenharCarregamento(*carregando, idioma, escala, fonteNormal, fonteTitulo);
        return;
    }
    if (nav.escolherIngles) trocarIdioma(Idioma::Ingles);
    if (nav.escolherPortugues) trocarIdioma(Idioma::Portugues);
    const ImVec2 tamanho{
        std::clamp(tela.x * 0.47f, (std::min)(570.0f, tela.x * 0.93f), tela.x * 0.93f),
        std::clamp(tela.y * 0.66f, (std::min)(420.0f, tela.y * 0.90f), tela.y * 0.90f)
    };
    if (primeiroQuadro) deslocamento = {};
    const ImVec2 margem{(tela.x - tamanho.x) * 0.5f, (tela.y - tamanho.y) * 0.5f};
    deslocamento.x = std::clamp(deslocamento.x, -margem.x, margem.x);
    deslocamento.y = std::clamp(deslocamento.y, -margem.y, margem.y);
    const ImVec2 origem{margem.x + deslocamento.x, margem.y + deslocamento.y};
    ImGui::SetNextWindowSize(tamanho, ImGuiCond_Always);
    ImGui::SetNextWindowPos(origem, ImGuiCond_Always);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, cor(fundo));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, cor(painel));
    ImGui::PushStyleColor(ImGuiCol_Border, cor(borda));
    ImGui::PushStyleColor(ImGuiCol_Text, cor(texto));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, cor(secundario));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, cor(superficie));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, cor(painel));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, cor(painel));
    ImGui::PushStyleColor(ImGuiCol_Header, cor(borda));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, cor(hover));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, cor(borda));
    ImGui::PushStyleColor(ImGuiCol_NavCursor, cor(secundario));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16, 14});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {10, 7});

    constexpr auto janela = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
    const bool visivel = ImGui::Begin("###vice_motor_vault", nullptr, janela);
    listas[totalListas++] = ImGui::GetWindowDrawList();
    if (visivel) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || nav.retorno) aberto = false;
        const bool pronto = catalogoPronto.load();
        const auto recentes = pronto ? localizarModelos(pessoais.recentes) : std::vector<const Modelo*>{};
        const auto favoritos = pronto ? localizarModelos(pessoais.favoritos) : std::vector<const Modelo*>{};
        const auto ordem = categoriasVisiveis(pronto, !recentes.empty(), !favoritos.empty());
        const auto posCategoria = std::ranges::find(ordem, classe);
        const bool mudouCategoria = (pronto && !categoriaInicialDefinida) || posCategoria == ordem.end();
        if (mudouCategoria) {
            classe = ordem.front();
            categoriaInicialDefinida = pronto;
            controleNosModelos = false;
            selecionado = nullptr;
            voltarAoTopo = true;
        }
        if (primeiroQuadro) {
            controleNosModelos = false;
            ImGui::SetWindowFocus();
            const auto pos = ImGui::GetWindowPos();
            const auto dim = ImGui::GetWindowSize();
            modsdk::log::info("Painel: janela {:.0f} x {:.0f} em {:.0f}, {:.0f}; área {:.0f} x {:.0f}; imagem {:.0f} x {:.0f}",
                              dim.x, dim.y, pos.x, pos.y, tela.x, tela.y, tela.x * escala.x, tela.y * escala.y);
        }
        const bool estavaNosModelos = controleNosModelos;
        const bool confirmarModelo = estavaNosModelos && nav.confirmacao;
        if (direcao == Direcao::Esquerda && classe == Todas) controleNosModelos = false;
        if (direcao == Direcao::Direita || (!controleNosModelos && nav.confirmacao)) {
            controleNosModelos = true;
        }
        const bool moverCategoria = !controleNosModelos && pronto &&
            (direcao == Direcao::Cima || direcao == Direcao::Baixo);
        if (moverCategoria) {
            const int passo = direcao == Direcao::Cima ? -1 : 1;
            const int total = static_cast<int>(ordem.size());
            const int atual = mudouCategoria ? 0 : static_cast<int>(posCategoria - ordem.begin());
            classe = ordem[(atual + passo + total) % total];
            selecionado = nullptr;
            voltarAoTopo = true;
        }

        const float fonte = std::clamp(tela.y * 0.016f, 15.0f, 25.0f);
        ImGui::PushFont(fonteNormal, fonte);

        ImGui::GetWindowDrawList()->AddRectFilled(
            {origem.x + 16, origem.y + 4}, {origem.x + ImGui::GetWindowWidth() - 16, origem.y + 7},
            ImGui::ColorConvertFloat4ToU32(cor(destaque)), 2);
        const float ladoBotoesTitulo = ImGui::GetFrameHeight();
        const float faixa = ImGui::GetContentRegionAvail().x - ladoBotoesTitulo -
            icones::larguraBandeira(Idioma::Ingles, ladoBotoesTitulo) -
            icones::larguraBandeira(Idioma::Portugues, ladoBotoesTitulo) - ImGui::GetStyle().ItemSpacing.x * 3;
        const ImVec2 titulo = ImGui::GetCursorScreenPos();
        ImGui::PushFont(fonteTitulo ? fonteTitulo : fonteNormal, fonte * 1.6f);
        const float alturaTitulo = ImGui::GetTextLineHeight();
        auto* desenhoTitulo = ImGui::GetWindowDrawList();
        const float ladoLogo = alturaTitulo + 4;
        const bool logo = imagens.desenharInterface(*desenhoTitulo, ArteInterface::Logo,
            {titulo.x - 3, titulo.y - 2}, {titulo.x - 3 + ladoLogo, titulo.y - 2 + ladoLogo});
        desenhoTitulo->PushClipRect(titulo, {titulo.x + (std::max)(1.0f, faixa), titulo.y + alturaTitulo}, true);
        const float inicioTexto = titulo.x + (logo ? ladoLogo + 2 : 0);
        desenhoTitulo->AddText({inicioTexto, titulo.y},
            ImGui::GetColorU32(cor(texto)), "Vice Motor Vault");
        desenhoTitulo->AddText(fonteNormal, fonte,
            {inicioTexto + ImGui::CalcTextSize("Vice Motor Vault").x + 8, titulo.y + (alturaTitulo - fonte) * 0.65f},
            ImGui::GetColorU32(ImGuiCol_TextDisabled), "v" VICE_MOTOR_VAULT_VERSION);
        desenhoTitulo->PopClipRect();
        ImGui::PopFont();
        ImGui::InvisibleButton("##arrastar", {(std::max)(1.0f, faixa), alturaTitulo});
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0)) {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            deslocamento.x += delta.x;
            deslocamento.y += delta.y;
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, cor(superficie));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, cor(hover));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, cor(borda));
        const auto ingles = icones::bandeira(Idioma::Ingles, ladoBotoesTitulo);
        ImGui::SameLine();
        const auto portugues = icones::bandeira(Idioma::Portugues, ladoBotoesTitulo);
        if (ingles.clicou) trocarIdioma(Idioma::Ingles);
        if (portugues.clicou) trocarIdioma(Idioma::Portugues);
        const auto& idiomaAtivo = idioma == Idioma::Ingles ? ingles : portugues;
        ImGui::GetWindowDrawList()->AddRect({idiomaAtivo.inicio.x + 1, idiomaAtivo.inicio.y + 1},
            {idiomaAtivo.fim.x - 1, idiomaAtivo.fim.y - 1}, ImGui::GetColorU32(cor(destaque)), 5, 2.0f);
        ImGui::SameLine();
        if (icones::botao(imagens, "##close", icones::Tipo::Fechar, ArteInterface::Fechar,
            tr("Close (B / Circle)", "Fechar (B / Círculo)"),
            {ladoBotoesTitulo, ladoBotoesTitulo}, ImGui::GetColorU32(cor(texto)))) aberto = false;
        ImGui::PopStyleColor(3);
        ImGui::Spacing();

        const float fonteAtalhos = fonte * 0.84f;
        const float espacoY = ImGui::GetStyle().ItemSpacing.y;
        const float alturaRodape = 2 * ImGui::GetFrameHeightWithSpacing() +
            2 * (icones::alturaLegenda(fonteAtalhos) + espacoY) + 2 * espacoY + 20.0f;
        const float altura = (std::max)(60.0f, ImGui::GetContentRegionAvail().y - alturaRodape);
        const float largura = ImGui::GetContentRegionAvail().x * 0.30f;

        ImDrawList* listaCategorias = nullptr;
        ImVec2 inicioCategoria{}, fimCategoria{}, inicioRecorte{}, fimRecorte{};
        if (ImGui::BeginChild("Categorias", {largura, altura}, ImGuiChildFlags_Borders)) {
            listas[totalListas++] = ImGui::GetWindowDrawList();
            ImGui::TextUnformatted(tr("Categories", "Categorias"));
            ImGui::Separator();
            for (const Classe opcao : ordem) {
                const char* titulo = tituloDaCategoria(opcao, idioma);
                ImGui::PushID(static_cast<int>(opcao));
                if (ImGui::Selectable((std::string(titulo) + "###category").c_str(), classe == opcao, 0, {0, fonte + 8})) {
                    classe = opcao;
                    controleNosModelos = false;
                    voltarAoTopo = true;
                    selecionado = nullptr;
                }
                if (classe == opcao) {
                    if (!controleNosModelos && (moverCategoria || primeiroQuadro || mudouCategoria)) ImGui::SetScrollHereY();
                    if (ImGui::IsItemVisible()) {
                        listaCategorias = ImGui::GetWindowDrawList();
                        inicioCategoria = ImGui::GetItemRectMin();
                        fimCategoria = ImGui::GetItemRectMax();
                        inicioRecorte = listaCategorias->GetClipRectMin();
                        fimRecorte = listaCategorias->GetClipRectMax();
                    }
                }
                ImGui::PopID();
            }
        }
        ImGui::EndChild();
        ImGui::SameLine();

        const auto favorito = [&](const Modelo& modelo) {
            return std::ranges::any_of(pessoais.favoritos, [&](const auto& id) {
                return id.corresponde(modelo.codigo, modelo.preset());
            });
        };
        const auto alternarFavorito = [&](const Modelo& modelo) {
            if (!historico.alternarFavorito(modelo.identidade())) {
                modsdk::log::warn("Could not save favorite vehicles.");
            }
            if (classe == Favoritos) selecionado = nullptr;
        };
        if (ImGui::BeginChild("Catálogo", {0, altura}, ImGuiChildFlags_Borders)) {
            listas[totalListas++] = ImGui::GetWindowDrawList();
            const bool emLista = classe == Todas;
            if (emLista) {
                ImGui::SetNextItemWidth(-1);
                if (ImGui::InputTextWithHint("##busca", tr("Search vehicles", "Buscar veículo"), busca, sizeof(busca))) {
                    selecionado = nullptr;
                    voltarAoTopo = true;
                }
            }
            const bool listaPessoal = classe == Recentes || classe == Favoritos;
            filtrados.clear();
            if (pronto && listaPessoal) {
                filtrados = classe == Recentes ? recentes : favoritos;
                retratosPessoais.clear();
                for (const auto* modelo : filtrados) retratosPessoais.push_back(modelo->indiceDoCard());
                imagens.carregar(pastaMod, classe, retratosPessoais);
            } else if (pronto) {
                for (const auto& modelo : modelos) {
                    if (!emLista && classe != modelo.categoriaDoMenu()) continue;
                    if (emLista && !contem(modelo.nome, busca) && !contem(modelo.nomeIngles, busca) &&
                        !contem(modelo.codigo, busca)) continue;
                    filtrados.push_back(&modelo);
                }
                if (!emLista) imagens.carregar(pastaMod, classe);
            }
            if (!emLista) {
                ImGui::TextUnformatted(tituloDaCategoria(classe, idioma));
                ImGui::SameLine();
                if (listaPessoal) {
                    ImGui::TextDisabled(tr("%d vehicles", "%d veículos"), static_cast<int>(filtrados.size()));
                } else {
                    const auto retratos = std::ranges::count_if(filtrados, [](const Modelo* modelo) {
                        return imagens.temImagem(modelo->indiceDoCard());
                    });
                    ImGui::TextDisabled(tr("%d vehicles · %d individual images", "%d veículos · %d imagens individuais"),
                        static_cast<int>(filtrados.size()), static_cast<int>(retratos));
                }
            }
            ImGui::Spacing();
            if (ImGui::BeginChild("Modelos", {}, ImGuiChildFlags_None, ImGuiWindowFlags_AlwaysVerticalScrollbar)) {
                listas[totalListas++] = ImGui::GetWindowDrawList();
                if (voltarAoTopo) {
                    ImGui::SetScrollY(0);
                    voltarAoTopo = false;
                }
                if (pronto) {
                    const bool encontrou = !filtrados.empty();
                    if (!encontrou) {
                        controleNosModelos = false;
                        selecionado = nullptr;
                    }
                    const float larguraUtil = ImGui::GetContentRegionAvail().x;
                    const float espaco = ImGui::GetStyle().ItemSpacing.x;
                    const int colunas = emLista ? 1 : std::clamp(static_cast<int>(larguraUtil / (fonte * 9.0f)), 1, 3);
                    const float larguraCartao = (larguraUtil - (colunas - 1) * espaco) / colunas;
                    if (controleNosModelos && encontrou) {
                        const auto pos = std::ranges::find(filtrados, selecionado);
                        const bool haviaSelecao = pos != filtrados.end();
                        const int ultimo = static_cast<int>(filtrados.size()) - 1;
                        const int anterior = haviaSelecao ? static_cast<int>(pos - filtrados.begin()) : 0;
                        int indice = anterior;
                        if (haviaSelecao && estavaNosModelos) {
                            if (direcao == Direcao::Cima && indice >= colunas) indice -= colunas;
                            if (direcao == Direcao::Baixo && indice / colunas < ultimo / colunas) {
                                indice = (std::min)(indice + colunas, ultimo);
                            }
                            if (!emLista && direcao == Direcao::Esquerda) {
                                if (indice % colunas == 0) controleNosModelos = false;
                                else --indice;
                            }
                            if (!emLista && direcao == Direcao::Direita && indice % colunas < colunas - 1 &&
                                indice < ultimo) ++indice;
                        }
                        if (!haviaSelecao && direcao == Direcao::Esquerda) controleNosModelos = false;
                        selecionado = filtrados[indice];
                        moverRolagem = !haviaSelecao || indice != anterior;
                        if (confirmarModelo && haviaSelecao && !pedido.load()) solicitar(*selecionado);
                        if (controleNosModelos && nav.alternanciaFavorito) alternarFavorito(*selecionado);
                    }
                    for (size_t i = 0; i < filtrados.size(); ++i) {
                        const Modelo* modelo = filtrados[i];
                        ImGui::PushID(modelo);
                        if (i % colunas != 0) ImGui::SameLine();
                        const auto acao = cartaoDoVeiculo(*modelo, selecionado == modelo, controleNosModelos,
                            favorito(*modelo), larguraCartao, idioma, emLista);
                        if (acao != AcaoCard::Nenhuma) {
                            selecionado = modelo;
                            controleNosModelos = true;
                        }
                        if (acao == AcaoCard::Gerar) solicitar(*modelo);
                        if (acao == AcaoCard::Favoritar) alternarFavorito(*modelo);
                        if (moverRolagem && selecionado == modelo) ImGui::SetScrollHereY();
                        ImGui::PopID();
                    }
                    if (!encontrou) {
                        const char* vazio = classe == Recentes ? tr("Spawned vehicles appear here.", "Os veículos gerados aparecem aqui.")
                            : classe == Favoritos ? tr("Mark a vehicle as a favorite to see it here.", "Marque um veículo como favorito para vê-lo aqui.")
                            : tr("No vehicles found.", "Nenhum veículo encontrado.");
                        ImGui::TextDisabled("%s", vazio);
                    }
                } else {
                    ImGui::TextWrapped("%s", tr("The catalog is available in Story Mode.", "O catálogo ficará disponível no modo história."));
                }
            }
            ImGui::EndChild();
        }
        ImGui::EndChild();

        // Draw after processing the catalog so Left can return focus in the same frame.
        if (!controleNosModelos && listaCategorias) {
            listaCategorias->PushClipRect(inicioRecorte, fimRecorte, false);
            listaCategorias->AddRect({inicioCategoria.x + 1, inicioCategoria.y + 1},
                {fimCategoria.x - 1, fimCategoria.y - 1}, ImGui::GetColorU32(cor(destaque)), 4, 2.0f);
            listaCategorias->PopClipRect();
        }

        ImGui::Spacing();
        const Mensagem& estado = *mensagem.load();
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(cor(estado.cor), "%s", estado.texto.em(idioma));
        bool infinito = combustivelInfinito.load();
        if (podeAlterarConsumo && nav.alternanciaCombustivel) {
            infinito = !infinito;
            combustivelInfinito.store(infinito);
        }
        ImGui::BeginDisabled(!podeAlterarConsumo);
        ImGui::PushStyleColor(ImGuiCol_CheckMark, cor(destaque));
        if (ImGui::Checkbox(tr("Infinite fuel###fuel", "Combustível infinito###fuel"), &infinito)) combustivelInfinito.store(infinito);
        const float alturaCombustivel = ImGui::GetItemRectSize().y;
        ImGui::PopStyleColor();
        ImGui::EndDisabled();
        if (!podeAlterarConsumo && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", tr("The loader could not find the fuel consumption control.",
                                      "O loader não encontrou o controle de consumo."));
        }
        if (podeAlterarConsumo) {
            ImGui::SameLine();
            ImGui::PushFont(fonteNormal, fonteAtalhos);
            icones::legenda(imagens, "Y", "TRI", nullptr, ArteInterface::TrianguloPS, alturaCombustivel);
            ImGui::PopFont();
        }
        ImGui::Separator();
        ImGui::PushFont(fonteNormal, fonteAtalhos);
        icones::legenda(imagens, "", nullptr, tr("Navigate", "Navegar"));
        ImGui::SameLine(0, 15);
        icones::legenda(imagens, "A", "CROSS", tr("Confirm", "Confirmar"), ArteInterface::CruzPS);
        ImGui::SameLine(0, 15);
        icones::legenda(imagens, "X", "SQUARE", tr("Favorite", "Favoritar"), ArteInterface::QuadradoPS);
        ImGui::SameLine(0, 15);
        icones::legenda(imagens, "B", "CIRCLE", tr("Close", "Fechar"), ArteInterface::CirculoPS);
        icones::legenda(imagens, "LB", "L1", "English");
        ImGui::SameLine(0, 15);
        icones::legenda(imagens, "RB", "R1", "Português");
        ImGui::PopFont();
        ImGui::PopFont();
    }
    ImGui::End();
    ImGui::PopStyleVar(5);
    ImGui::PopStyleColor(12);

    if (escala.x != 1 || escala.y != 1) {
        for (int i = 0; i < totalListas; ++i) ajustarDesenho(*listas[i], escala);
        auto& io = ImGui::GetIO();
        io.MouseDrawCursor = false;
        if (ImGui::IsMousePosValid()) {
            const ImVec2 ponta{io.MousePos.x * escala.x, io.MousePos.y * escala.y};
            const ImVec2 base{ponta.x + 9 * escala.x, ponta.y + 15 * escala.y};
            const ImVec2 canto{ponta.x, ponta.y + 19 * escala.y};
            auto* cursor = ImGui::GetForegroundDrawList();
            cursor->AddTriangleFilled(ponta, base, canto, IM_COL32(245, 242, 238, 255));
            cursor->AddTriangle(ponta, base, canto, IM_COL32(12, 11, 10, 255), 1.2f);
        }
    }
    if (!aberto) fecharPainel();
}

// Consume completion on the render thread, before handling a fresh Home press.
const Modelo* sincronizarPainel() {
    const Modelo* carregando = pedido.load();
    if (!carregando && fase.load() == Fase::Pronto) {
        fase.store(Fase::Espaco);
        if (painelAberto.load()) fecharPainel();
        const auto* resultado = mensagem.load();
        if (resultado == &gerado || resultado == &especialAplicado) atualizarMensagem(escolha);
    }
    return carregando;
}

void desenhar(void*) {
    const Modelo* carregando = sincronizarPainel();
    static bool homeEstavaPressionada = false;
    DWORD processoEmFoco = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &processoEmFoco);
    const bool home = processoEmFoco == GetCurrentProcessId() && (GetAsyncKeyState(VK_HOME) & 0x8000);
    if (home && !homeEstavaPressionada) {
        if (painelAberto.load()) fecharPainel();
        else abrirPainel();
    }
    homeEstavaPressionada = home;
    if (painelAberto.load()) {
        static ImVec2 imagem{};
        static ImVec2 janelaAnterior{};
        const bool primeiroQuadro = recentralizar.exchange(false);
        const ImVec2 janela = ImGui::GetIO().DisplaySize;
        if (primeiroQuadro || janela.x != janelaAnterior.x || janela.y != janelaAnterior.y) {
            imagem = lerDimensoesDaImagem(logOverlay);
            janelaAnterior = janela;
        }
        desenharPainel(lerControle(), primeiroQuadro, escalaDaImagem(janela, imagem), carregando);
    }
}

}  // namespace

MODSDK_DEFINE_API_EXPORT()

MODSDK_EXPORT int modsdk_mod_load(const modsdk_api* api, modsdk_mod* self) {
    if (!modsdk::native::bind(api, self)) return 1;
    apiMod = api;
    esteMod = self;
    podeAlterarConsumo = modsdk::function::have("SetFuelRate");
    if (api->mod_dir) {
        if (const char* diretorio = api->mod_dir(self)) {
            pastaMod = std::filesystem::u8path(diretorio);
            historico.abrir(pastaMod / "vehicle-lists.txt");
            logOverlay = pastaMod.parent_path().parent_path() / "modsdk.log";
        }
    }

    if (api->overlay_add(self, desenhar, nullptr) != MODSDK_OK) return 1;
    return api->tick_add(self, tick, nullptr) == MODSDK_OK ? 0 : 1;
}
