#pragma once

#include <cstdint>
#include <span>

enum Classe {
    Compactos, Coupes, Sedas, SUVs, Muscle, Classicos, Esportivos, Super,
    Motos, Bicicletas, OffRoad, Picapes, Vans, Comerciais, Servicos,
    Emergencia, Industriais, Utilitarios, Barcos, Helicopteros, Avioes, Militares, Outros, Policia, Especiais,
    Todas, Recentes, Favoritos
};

constexpr const char* categorias[] = {
    "Compactos", "Cupês", "Sedãs", "SUVs", "Muscle", "Esportivos clássicos",
    "Esportivos", "Supercarros", "Motos", "Bicicletas", "Off-road", "Picapes",
    "Vans", "Comerciais", "Serviços", "Emergência", "Industriais", "Utilitários",
    "Barcos", "Helicópteros", "Aviões", "Militares", "Outros", "Polícia", "Veículos especiais"
};
static_assert(sizeof(categorias) / sizeof(*categorias) == Todas);

struct ReceitaVeiculo;

struct ConfiguracaoVeiculo {
    Classe categoria;
    const char* codigo;
    const char* nome;
    uint32_t preset;
    const wchar_t* retrato;
    uint32_t montagem{};
    std::span<const uint32_t> pecas{};
    const char* nomeIngles{};
    const ReceitaVeiculo* receita{};
};

struct PecaDaReceita {
    const char* nome;
    std::span<const uint32_t> opcoes;
    uint32_t slotEsperado{};
};

struct ReceitaVeiculo {
    std::span<const PecaDaReceita> pecas;
    std::span<const uint32_t> tintas;
    uint32_t corAlternativa;
    uint32_t presetBaseAlternativo;
    uint32_t marcadorDaBase;
};

// Mod item IDs are separate from the shop inventory's product IDs.
constexpr uint32_t rodasBatmobile[] = {0xB558CB22, 0xB62DEA4D};
// Stance kits and visible rims are separate catalog items.
constexpr uint32_t arosBatmobile[] = {0x0736A645, 0x3CB01137};
constexpr uint32_t pneusBatmobile[] = {0xFF6B062A};
constexpr uint32_t blindagemPneusBatmobile[] = {0x814A5969};
constexpr uint32_t turboBatmobile[] = {0x03B0DBD7};
constexpr uint32_t transmissaoBatmobile[] = {0x20D4DD0A};
constexpr uint32_t gaiolaBatmobile[] = {0xCFA3ADD5};
constexpr uint32_t acabamentoBatmobile[] = {0x8F369D73};
// Exact Licorice finishes, then other candidates checked by RGB at runtime.
constexpr uint32_t licorice[] = {0x3F4A6072, 0x0F356A32, 0x2175CFD5, 0x4937D952,
    0x201B05CC, 0xB9DD158B, 0x658749BB, 0xC8A433CE};
constexpr uint32_t pretoRepintura = 0xA4B34595; // Black respray.
constexpr uint32_t tintasBatmobile[] = {
    0x08C1B8AA, 0x32B5CFC8, 0x415E8319,
    0x55D0CA3C, 0x565BD799, 0x57B21AB0, 0xF296B7D8, 0x44B6C2AF, 0x6B02F94F,
    0x793A7E44, 0xE376AC2C, 0x4137E519, 0x4456489C, 0x62CC0258,
    // Paint entries used by Zorrusso factory configurations. The game supplies the slot and RGB.
    0x06FFD598, 0x08751FE6, 0x0C9F449B, 0x187E8FF8, 0x1C5BBF5A, 0x216A0015,
    0x2B6CDCF0, 0x2C237562, 0x3B9EEA1D, 0x3FEFF3E4, 0x41CD6964, 0x4213C82C,
    0x45B6809A, 0x4743BAEC, 0x47E7A457, 0x514B0476, 0x58212B9D, 0x63EE6C5D,
    0x6C5B0928, 0x6F8448C8, 0x6F9694EF, 0x7F99B298, 0x81B0A905, 0x8441DFB6,
    0x87357A6E, 0x886C594C, 0x8904FF5B, 0x9438CE08, 0x955F0281, 0xB6831B62,
    0xB729DB02, 0xC2106162, 0xC94C3E48, 0xCD08AF46, 0xCF2BF0D9, 0xD03471E1,
    0xD8882D17, 0xEDBD13D1, 0xEE0CEF10, 0xF1E9828F, 0xF2718981, 0xFB63DEDA,
    0xFD191627,
};
constexpr uint32_t vidrosBatmobile[] = {0xEECB8EEC, 0x094B7189};
constexpr uint32_t faroisBatmobile[] = {0xD5094E58};  // Green headlight tint.
constexpr uint32_t aerofolioBatmobile[] = {0xB132D49B};

// Fit the wheel kit before the remaining parts because it can replace the tires.
constexpr PecaDaReceita pecasBatmobile[] = {
    {"Classic Muscle Setup", rodasBatmobile},
    {"Classic Muscle Rims", arosBatmobile, 0x5FBD8E4Du},
    {"Atomic Advanced Off-Road Tires", pneusBatmobile},
    {"Bulletproof Tyres", blindagemPneusBatmobile},
    {"Turbo Upgrade", turboBatmobile},
    {"Transmission Upgrade Level 3", transmissaoBatmobile},
    {"Zorrusso Roll Cage", gaiolaBatmobile},
    {"Solid Matte", acabamentoBatmobile},
    {"Black window tint", vidrosBatmobile},
    {"Green headlights", faroisBatmobile},
    {"Modern Tall Wing", aerofolioBatmobile},
};
constexpr uint32_t presetTsunami = 0x56B9D012;
constexpr uint32_t progressoTsunami = 0x4B2D2D9D;
constexpr ReceitaVeiculo receitaBatmobile{pecasBatmobile, tintasBatmobile, 0x010101,
    progressoTsunami, blindagemPneusBatmobile[0]};
constexpr uint32_t idBatmobile = 0xC7F819A2;  // Local variant ID for Recent and Favorites.

// Liveries and matching parts from the game's configuration and item catalogs.
constexpr uint32_t pecasBrimstone[] = {0x22027890};
constexpr uint32_t pecasButtermilk[] = {0x83A41540};
constexpr uint32_t pecasDarkling[] = {0x6FAED052, 0xB7F1613F, 0xFDB4EC8A};
constexpr uint32_t pecasBlueDrake[] = {
    0x0129E412, 0x43592231, 0x71B15584, 0x9484C7FA, 0x5EE2870D, 0x11B4828A
};
constexpr uint32_t pecasGoldRush[] = {0x71500625};
constexpr uint32_t pecasBigCat[] = {0x4B7746BF};

// IDs for build 1.0.2.1. Standouts have a Progress menu ID (vehiclepreset_*)
// and a configuration ID derived from the name without that prefix.
constexpr ConfiguracaoVeiculo configuracoesVeiculos[] = {
    {Policia, "apc", "APC policial", 0xC1445B20, L"police-apc.png"},
    {Policia, "brigade", "Brigade policial", 0x86A3B6ED, L"police-brigade.png"},
    {Policia, "buffalo6", "Buffalo policial", 0x845C4327, L"police-buffalo6.png"},
    {Policia, "buffalo", "Buffalo clássico policial", 0x1FD2CC6C, L"police-buffalo.png"},
    {Policia, "gauntlet4", "Gauntlet policial", 0x087D0BC4, L"police-gauntlet4.png"},
    {Policia, "granger", "Granger policial", 0xF6263CCA, L"police-granger.png"},
    {Policia, "landstalker2", "Landstalker policial", 0x82D4A58C, L"police-landstalker2.png"},
    {Policia, "lowline", "Lowline policial", 0x25A217E7, L"police-lowline.png"},
    {Policia, "riot", "Riot policial", 0x0948AC66, L"police-riot.png"},
    {Policia, "stanierg2", "Stanier G2 policial", 0x8BDE041C, L"police-stanierg2.png"},
    {Especiais, "golfcarthotrod", "Brimstone Golfer", 0x534C361A, L"special-brimstone-golfer.png", 0x958CF13B, pecasBrimstone},
    {Especiais, "cometretro", "Buttermilk Comet Retro", 0x56CEFBB3, L"special-buttermilk-comet.png", 0x71FA6E48, pecasButtermilk},
    {Especiais, "dominator7", "Darkling Dominator", 0xF55DB7A2, L"special-darkling-dominator.png", 0x883DA9E1, pecasDarkling},
    {Especiais, "dubsta", "Gilded Dubsta", 0x80255E69, L"special-gilded-dubsta.png", 0x5772EB1F},
    {Especiais, "penumbraff", "Blue Drake Penumbra", 0xA1613B42, L"special-blue-drake-penumbra.png", 0xD1C6B30C, pecasBlueDrake},
    {Especiais, "stanierg2", "Peppermint Stanier", 0x2ED87C6A, L"special-peppermint-stanier.png", 0x3390171F},
    {Especiais, "thrax", "Andrew Node's Thrax", 0x2AE05DAA, L"special-andrew-node-thrax.png", 0x9F91B4B6},
    {Especiais, "tempesta", "Gold Rush Tempesta", 0x55D2367E, L"special-gold-rush-tempesta.png", 0x6A3806D9, pecasGoldRush},
    {Especiais, "emerus", "Purple Drank Emerus", 0x6EE4BCE0, L"special-purple-drank-emerus.png", 0xC40C688D},
    {Especiais, "furia", "Big Cat Furia", 0x537EE853, L"special-big-cat-furia.png", 0x297CE0D3, pecasBigCat},
    {Especiais, "zorrusso", "Batmóvel", idBatmobile, L"special-batmobile.png", presetTsunami, {}, "Batmobile", &receitaBatmobile},
};

struct Referencia {
    Classe classe;
    const char* codigo;
    const char* nome;
};

// Known display names and class overrides for vehicles in the existing catalog.
constexpr Referencia referencias[] = {
    {Compactos, "blista2", "Blista Compact"},
    {Coupes, "cypher", "Cypher"},
    {Coupes, "elegy", "Elegy"},
    {Coupes, "fr36", "FR36"},
    {Coupes, "futo", "Futo"},
    {Sedas, "pmp700", "PMP 700"},
    {Sedas, "stanierg2", "Stanier G2"},
    {Sedas, "sultan", "Sultan"},
    {Sedas, "tailgater2", "Tailgater S"},
    {SUVs, "aleutian", "Aleutian"},
    {SUVs, "baller8", "Baller"},
    {SUVs, "gresleyxt", "Gresley XT"},
    {SUVs, "toros", "Toros"},
    {Muscle, "buffalo", "Buffalo"},
    {Muscle, "deviant", "Deviant"},
    {Muscle, "dominatorclassic", "Dominator Classic"},
    {Muscle, "gauntlet4", "Gauntlet Hellfire"},
    {Classicos, "cheetah2", "Cheetah Classic"},
    {Classicos, "cometretro", "Comet Retro"},
    {Classicos, "infernus2", "Infernus Classic"},
    {Esportivos, "banshee", "Banshee"},
    {Esportivos, "coquette", "Coquette"},
    {Super, "tempesta", "Tempesta"},
    {Super, "thrax", "Thrax"},
    {Motos, "avarus", "Avarus"},
    {Motos, "carbonrs", "Carbon RS"},
    {Motos, "double", "Double T"},
    {Motos, "manchez", "Manchez"},
    {Motos, "sanchez", "Sanchez"},
    {Motos, "zombieb", "Zombie Bobber"},
    {Bicicletas, "bmx", "BMX"},
    {Bicicletas, "cruiser", "Cruiser"},
    {Bicicletas, "scorcher", "Scorcher"},
    {OffRoad, "crawler", "Crawler"},
    {OffRoad, "verus", "Verus"},
    {Picapes, "bison", "Bison"},
    {Picapes, "bobcatxl", "Bobcat XL"},
    {Picapes, "caracara4x4", "Caracara 4x4"},
    {Picapes, "contender", "Contender"},
    {Picapes, "kamacho", "Kamacho"},
    {Picapes, "rebel", "Rebel"},
    {Picapes, "sandkingxt", "Sandking XT"},
    {Vans, "burrito", "Burrito"},
    {Vans, "rumpo", "Rumpo"},
    {Vans, "speedo", "Speedo"},
    {Vans, "youga2", "Youga Classic"},
    {Comerciais, "benson", "Benson"},
    {Comerciais, "hauler", "Hauler"},
    {Comerciais, "mule", "Mule"},
    {Comerciais, "packer", "Packer"},
    {Comerciais, "phantom3", "Phantom Custom"},
    {Servicos, "bus2", "Ônibus urbano"},
    {Emergencia, "ambulance", "Ambulância"},
    {Emergencia, "firetruk2", "Caminhão de bombeiros"},
    {Industriais, "forklift", "Empilhadeira"},
    {Industriais, "tractor2", "Trator"},
    {Utilitarios, "airtug", "Airtug"},
    {Utilitarios, "caddy", "Caddy"},
    {Barcos, "dinghy", "Dinghy"},
    {Barcos, "seashark", "Seashark"},
    {Barcos, "speeder700gt", "Speeder 700 GT"},
    {Helicopteros, "maverick", "Maverick"},
    {Avioes, "duster", "Duster"},
    {Avioes, "mammatus", "Mammatus"},
    {Militares, "apc", "APC"},
    {Militares, "buzzard", "Buzzard"},
    {Militares, "cargobob", "Cargobob"},
    {Militares, "lazer", "P-996 LAZER"},
    {Militares, "patriot3", "Patriot '92"},
    {Militares, "rhino", "Rhino"},
    {Militares, "ridgway", "Ridgway"},
    {Militares, "valkyrie", "Valkyrie"},
};
