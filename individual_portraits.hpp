#pragma once
#include <array>
#include <string_view>

#include "catalogo.hpp"

struct RetratoDoModelo {
    std::string_view codigo;
    Classe classe;
};

struct FolhaIndividual {
    const wchar_t* arquivo;
    unsigned colunas;
    unsigned linhas;
    std::array<RetratoDoModelo, 16> retratos;
};

constexpr std::array<FolhaIndividual, 21> folhasIndividuais{{
    {L"individual-sedas-a.png", 4, 4, {{
        {"animus", Sedas}, {"arcturus", Sedas}, {"asterope2", Sedas}, {"bogan", Sedas},
        {"buffalo6", Sedas}, {"chavosxs", Sedas}, {"dominatorbuggy", Sedas}, {"emperor", Sedas},
        {"greta", Sedas}, {"grouse", Sedas}, {"impaler5", Sedas}, {"intruder", Sedas},
        {"jugular", Sedas}, {"lowline", Sedas}, {"mambagt", Sedas}, {"meritlx", Sedas},
    }}},
    {L"individual-sedas-b.png", 4, 4, {{
        {"parkland", Sedas}, {"pmp700", Sedas}, {"primo", Sedas}, {"schafters", Sedas},
        {"schutzen", Sedas}, {"sentinelclassic2", Sedas}, {"stallion", Sedas}, {"stanier", Sedas},
        {"stanierg2", Sedas}, {"sultan", Sedas}, {"tailgater2", Sedas}, {"transgressor", Sedas},
        {"vstr", Sedas}, {"willard", Sedas}, {"woodland", Sedas}, {"wymankitcar", Sedas},
    }}},
    {L"individual-suvs-a.png", 4, 3, {{
        {"aleutian", SUVs}, {"allander", SUVs}, {"astron", SUVs}, {"baller2", SUVs},
        {"baller8", SUVs}, {"cavalcade3", SUVs}, {"dorado", SUVs}, {"granger", SUVs},
        {"granger3600lx", SUVs}, {"gresleyxt", SUVs}, {"hellion", SUVs}, {"jubilee", SUVs},
    }}},
    {L"individual-suvs-b.png", 4, 2, {{
        {"landstalker2", SUVs}, {"marshall", SUVs}, {"mesa", SUVs}, {"montagnexl", SUVs},
        {"reblagts", SUVs}, {"toros", SUVs}, {"xls", SUVs}, {},
    }}},
    {L"individual-muscle-a.png", 4, 3, {{
        {"buccaneer", Muscle}, {"buffalo", Muscle}, {"chino", Muscle}, {"deviant", Muscle},
        {"dominator", Muscle}, {"dominator9", Muscle}, {"dominatorclassic", Muscle}, {"gauntlet4", Muscle},
        {"gauntlet5", Muscle}, {"golfcarthotrod", Muscle}, {"hustler", Muscle}, {"impaler6", Muscle},
    }}},
    {L"individual-muscle-classicos.png", 4, 4, {{
        {"montagne", Muscle}, {"phoenix", Muscle}, {"ruiner", Muscle}, {"slamvan", Muscle},
        {"yosemite", Muscle}, {"cheetah2", Classicos}, {"cometretro", Classicos}, {"coquette2", Classicos},
        {"hermes", Classicos}, {"infernus2", Classicos}, {"manana", Classicos}, {"stanier55", Classicos},
        {"tulip", Classicos}, {"tulip2", Classicos}, {"vamos", Classicos}, {},
    }}},
    {L"individual-esportivos-super.png", 4, 4, {{
        {"banshee", Esportivos}, {"carbonizzare", Esportivos}, {"comet7", Esportivos}, {"coquette", Esportivos},
        {"coquette4", Esportivos}, {"growler", Esportivos}, {"neon", Esportivos}, {"paragon", Esportivos},
        {"schafter3", Esportivos}, {"emerus", Super}, {"furia", Super}, {"italirsx", Super},
        {"tempesta", Super}, {"thrax", Super}, {"vitello", Super}, {"zorrusso", Super},
    }}},
    {L"individual-motos-a.png", 4, 3, {{
        {"alvinov1", Motos}, {"avarus", Motos}, {"carbonrs", Motos}, {"cliffhanger", Motos},
        {"double", Motos}, {"eboost", Motos}, {"enduro", Motos}, {"esskey", Motos},
        {"fcr", Motos}, {"lectro", Motos}, {"manchez", Motos}, {"nightblade2", Motos},
    }}},
    {L"individual-motos-b.png", 4, 2, {{
        {"nimbe", Motos}, {"pulsebike", Motos}, {"ragno", Motos}, {"sanchez", Motos},
        {"sfb1000", Motos}, {"sovereign107", Motos}, {"zombieb", Motos}, {},
    }}},
    {L"individual-bikes-offroad.png", 4, 4, {{
        {"aphid", Bicicletas}, {"bmx", Bicicletas}, {"cruiser", Bicicletas}, {"crusher", Bicicletas},
        {"erode", Bicicletas}, {"lombike", Bicicletas}, {"scorcher", Bicicletas}, {"tribike", Bicicletas},
        {"bandito", OffRoad}, {"bfinjection4", OffRoad}, {"blazer4", OffRoad}, {"crawler", OffRoad},
        {"guardiantx2", OffRoad}, {"outlaw", OffRoad}, {"swamp", OffRoad}, {"verus", OffRoad},
    }}},
    {L"individual-picapes-a.png", 4, 3, {{
        {"bison", Picapes}, {"bison3800", Picapes}, {"bison4", Picapes}, {"bison900", Picapes},
        {"bobcatxl", Picapes}, {"caracara4x4", Picapes}, {"contender", Picapes}, {"declasse500", Picapes},
        {"dubsta", Picapes}, {"ganado", Picapes}, {"kamacho", Picapes}, {"montagnepu", Picapes},
    }}},
    {L"individual-picapes-b.png", 4, 3, {{
        {"picador", Picapes}, {"rancher", Picapes}, {"rebel", Picapes}, {"reclaimer", Picapes},
        {"reclaimerclassic", Picapes}, {"riata", Picapes}, {"riataclassic", Picapes}, {"sandkingxt", Picapes},
        {"sandking_4dr", Picapes}, {"walton", Picapes}, {"yosemite1500", Picapes}, {},
    }}},
    {L"individual-vans-a.png", 4, 3, {{
        {"boxville", Vans}, {"burrito", Vans}, {"journey", Vans}, {"minivan", Vans},
        {"moocher", Vans}, {"rumpo", Vans}, {"shifter", Vans}, {"shuttle", Vans},
        {"speedo", Vans}, {"spritz", Vans}, {"taco", Vans}, {"vivanite", Vans},
    }}},
    {L"individual-vans-servicos.png", 4, 2, {{
        {"youga2", Vans}, {"yougaxl", Vans}, {"airbus", Servicos}, {"bus2", Servicos},
        {"coach", Servicos}, {"rentalbus", Servicos}, {"trotter", Servicos}, {},
    }}},
    {L"individual-caminhoes-a.png", 4, 3, {{
        {"benson", Comerciais}, {"biff", Comerciais}, {"brigade", Comerciais}, {"hauler", Comerciais},
        {"iota", Comerciais}, {"mb210", Comerciais}, {"mule", Comerciais}, {"packer", Comerciais},
        {"phantom3", Comerciais}, {"stockade", Comerciais}, {"wastelander", Comerciais}, {"bison1800", Industriais},
    }}},
    {L"individual-industrial-utilitarios.png", 4, 4, {{
        {"blast", Industriais}, {"bulldozer", Industriais}, {"crane", Industriais}, {"digger", Industriais},
        {"dump", Industriais}, {"forklift", Industriais}, {"rubble", Industriais}, {"tiptruck", Industriais},
        {"tractor2", Industriais}, {"airtug", Utilitarios}, {"caddy", Utilitarios}, {"caddy2", Utilitarios},
        {"furrowtc2350", Utilitarios}, {"mobilityscooter", Utilitarios}, {"ripley", Utilitarios}, {"telehandler", Utilitarios},
    }}},
    {L"individual-util-emergencia.png", 4, 2, {{
        {"towtruck", Utilitarios}, {"voyager", Utilitarios}, {"wheelchair", Utilitarios}, {"ambulance", Emergencia},
        {"ambulance2", Emergencia}, {"firetruk2", Emergencia}, {"riot", Emergencia}, {},
    }}},
    {L"individual-barcos-a.png", 4, 4, {{
        {"airgator", Barcos}, {"azure", Barcos}, {"blade500", Barcos}, {"bombora", Barcos},
        {"calder", Barcos}, {"clarion", Barcos}, {"coastguard", Barcos}, {"cretacean", Barcos},
        {"dibnah", Barcos}, {"dinghy", Barcos}, {"fortune", Barcos}, {"hemming", Barcos},
        {"kayak", Barcos}, {"lurepredator", Barcos}, {"marquis", Barcos}, {"nepa", Barcos},
    }}},
    {L"individual-barcos-b.png", 4, 4, {{
        {"pontoon", Barcos}, {"rhode", Barcos}, {"seacab", Barcos}, {"seaenchantress", Barcos},
        {"seashark", Barcos}, {"sedna", Barcos}, {"shasa", Barcos}, {"skivvy", Barcos},
        {"speeder700gt", Barcos}, {"squalo", Barcos}, {"tao", Barcos}, {"torlan", Barcos},
        {"yakuruna", Barcos}, {}, {}, {},
    }}},
    {L"individual-aeronaves-a.png", 4, 4, {{
        {"cargobob", Helicopteros}, {"crake", Helicopteros}, {"dzy200", Helicopteros}, {"dzy80", Helicopteros},
        {"maverick", Helicopteros}, {"polmav", Helicopteros}, {"seasparrow", Helicopteros}, {"supervolito", Helicopteros},
        {"swift", Helicopteros}, {"volatus", Helicopteros}, {"216cstreamer", Avioes}, {"dodo", Avioes},
        {"duster", Avioes}, {"duster2", Avioes}, {"jet", Avioes}, {"jet2", Avioes},
    }}},
    {L"individual-aeronaves-b.png", 4, 3, {{
        {"mallard", Avioes}, {"mammatus", Avioes}, {"nimbus", Avioes}, {"shamal", Avioes},
        {"apc", Militares}, {"buzzard", Militares}, {"lazer", Militares}, {"patriot3", Militares},
        {"rhino", Militares}, {"ridgway", Militares}, {"valkyrie", Militares}, {},
    }}},
}};
