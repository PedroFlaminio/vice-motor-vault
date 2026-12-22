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

struct ConfiguracaoVeiculo {
    Classe categoria;
    const char* codigo;
    const char* nome;
    uint32_t preset;
    const wchar_t* retrato;
    uint32_t montagem{};
    std::span<const uint32_t> pecas{};
};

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
    {Policia, "apc", "APC policial", 0xC1445B20, L"policia-apc.png"},
    {Policia, "brigade", "Brigade policial", 0x86A3B6ED, L"policia-brigade.png"},
    {Policia, "buffalo6", "Buffalo policial", 0x845C4327, L"policia-buffalo6.png"},
    {Policia, "buffalo", "Buffalo clássico policial", 0x1FD2CC6C, L"policia-buffalo.png"},
    {Policia, "gauntlet4", "Gauntlet policial", 0x087D0BC4, L"policia-gauntlet4.png"},
    {Policia, "granger", "Granger policial", 0xF6263CCA, L"policia-granger.png"},
    {Policia, "landstalker2", "Landstalker policial", 0x82D4A58C, L"policia-landstalker2.png"},
    {Policia, "lowline", "Lowline policial", 0x25A217E7, L"policia-lowline.png"},
    {Policia, "riot", "Riot policial", 0x0948AC66, L"policia-riot.png"},
    {Policia, "stanierg2", "Stanier G2 policial", 0x8BDE041C, L"policia-stanierg2.png"},
    {Especiais, "golfcarthotrod", "Brimstone Golfer", 0x534C361A, L"especial-brimstone-golfer.png", 0x958CF13B, pecasBrimstone},
    {Especiais, "cometretro", "Buttermilk Comet Retro", 0x56CEFBB3, L"especial-buttermilk-comet.png", 0x71FA6E48, pecasButtermilk},
    {Especiais, "dominator7", "Darkling Dominator", 0xF55DB7A2, L"especial-darkling-dominator.png", 0x883DA9E1, pecasDarkling},
    {Especiais, "dubsta", "Gilded Dubsta", 0x80255E69, L"especial-gilded-dubsta.png", 0x5772EB1F},
    {Especiais, "penumbraff", "Blue Drake Penumbra", 0xA1613B42, L"especial-blue-drake-penumbra.png", 0xD1C6B30C, pecasBlueDrake},
    {Especiais, "stanierg2", "Peppermint Stanier", 0x2ED87C6A, L"especial-peppermint-stanier.png", 0x3390171F},
    {Especiais, "thrax", "Andrew Node's Thrax", 0x2AE05DAA, L"especial-andrew-node-thrax.png", 0x9F91B4B6},
    {Especiais, "tempesta", "Gold Rush Tempesta", 0x55D2367E, L"especial-gold-rush-tempesta.png", 0x6A3806D9, pecasGoldRush},
    {Especiais, "emerus", "Purple Drank Emerus", 0x6EE4BCE0, L"especial-purple-drank-emerus.png", 0xC40C688D},
    {Especiais, "furia", "Big Cat Furia", 0x537EE853, L"especial-big-cat-furia.png", 0x297CE0D3, pecasBigCat},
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
