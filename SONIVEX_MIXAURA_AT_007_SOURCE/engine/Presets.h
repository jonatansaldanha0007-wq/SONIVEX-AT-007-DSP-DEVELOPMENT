#pragma once
// Biblioteca de presets de fabrica do MixAura AT 007.
// Nomes em portugues. Presets de "Estilos" (Matue, Teto, WIU, Will e "Estilos BR") sao INSPIRADOS na estetica sonora percebida em gravacoes
// publicas associadas a esses artistas/estilos. NAO sao configuracoes oficiais,
// privadas ou exatas dos artistas.
//
// Logica dos valores (ver README):
//  - Retune: 0-3 ms = efeito eletronico evidente; 5-10 ms = firme (funk/trap);
//    15-35 ms = correcao musical; 45-60 ms = natural.
//  - Flex Tune alto preserva inflexoes intencionais; 0 = trava em todas as notas.
//  - Humanize alto deixa notas longas respirarem; baixo = notas "presas".
//  - Natural Vibrato: 50 = vibrato original, < 50 reduz, 0 remove (som "reto").
//  - Tracking: menor = deteccao mais exigente (menos falsos positivos em
//    respiracoes/ruido), maior = aceita vozes soprosas/roucas.
//  - Hard Tune forca retune 0, flex 0 e vibrato 0 no motor.
// A preservacao de formantes e intrinseca ao TD-PSOLA e vale para todos.
#include <array>

namespace mixaura {

struct PresetDef {
    const char* name;
    const char* category;
    float retuneMs, amount, flexTune, humanize, vibrato, tracking; // amount..tracking em %
    int mode; // 0 = Natural, 1 = Hard Tune
};

inline constexpr std::array<PresetDef, 45> kPresets { {
    // Todos os presets mantem correção audível. Os nomes e a ordem são preservados.
    // Retune em ms; amount/flex/humanize/vibrato/tracking em %.
    { "Auto-Tune Natural",             "Correcao",  8.0f, 100.0f, 12.0f,  5.0f, 25.0f, 70.0f, 0 },
    { "Auto-Tune Voz Natural",         "Correcao",  7.0f, 100.0f, 10.0f,  5.0f, 25.0f, 75.0f, 0 },
    { "Auto-Tune Suave",               "Correcao",  6.0f, 100.0f,  8.0f,  4.0f, 22.0f, 70.0f, 0 },
    { "Auto-Tune Equilibrado",         "Correcao",  5.0f, 100.0f,  6.0f,  3.0f, 18.0f, 60.0f, 0 },
    { "Auto-Tune Vocal Profissional",  "Correcao",  5.0f, 100.0f,  6.0f,  3.0f, 18.0f, 65.0f, 0 },
    { "Auto-Tune Forte",               "Correcao",  2.5f, 100.0f,  3.0f,  1.0f, 12.0f, 50.0f, 0 },
    { "Auto-Tune Rapido",              "Correcao",  1.5f, 100.0f,  2.0f,  0.0f,  8.0f, 55.0f, 0 },
    { "Auto-Tune Melodico",            "Efeito",    2.0f, 100.0f,  3.0f,  1.0f, 10.0f, 50.0f, 0 },
    { "Auto-Tune Pesado",              "Efeito",    0.5f, 100.0f,  0.0f,  0.0f,  0.0f, 50.0f, 0 },
    { "Auto-Tune Trap Pesado",         "Efeito",    0.0f, 100.0f,  0.0f,  0.0f,  0.0f, 45.0f, 1 },
    { "Auto-Tune Funk",                "Efeito",    3.0f, 100.0f,  4.0f,  1.0f, 12.0f, 55.0f, 0 },
    { "Auto-Tune Funk Melodico",       "Efeito",    4.0f, 100.0f,  5.0f,  2.0f, 15.0f, 60.0f, 0 },
    { "Auto-Tune Matue",               "Estilos",   0.5f, 100.0f,  0.0f,  0.0f,  5.0f, 45.0f, 0 },
    { "Auto-Tune Teto",                "Estilos",   1.0f, 100.0f,  1.0f,  0.0f,  8.0f, 50.0f, 0 },
    { "Auto-Tune WIU",                 "Estilos",   2.0f, 100.0f,  3.0f,  1.0f, 12.0f, 55.0f, 0 },
    { "Auto-Tune Will",                "Estilos",   4.0f, 100.0f,  5.0f,  2.0f, 15.0f, 60.0f, 0 },
    { "Mix Aura Autotune 100%",         "SONIVEX",   0.0f, 100.0f,  0.0f,  0.0f,  0.0f,100.0f, 1 },
    { "Auto-Tune Veigh",               "Estilos",   2.0f, 100.0f,  3.0f,  1.0f, 12.0f, 58.0f, 0 },
    { "Auto-Tune KayBlack",            "Estilos",   4.0f, 100.0f,  5.0f,  2.0f, 18.0f, 62.0f, 0 },
    { "Auto-Tune Orochi",              "Estilos",   3.0f, 100.0f,  4.0f,  1.0f, 14.0f, 58.0f, 0 },
    { "Auto-Tune Oruam",               "Estilos",   1.5f, 100.0f,  2.0f,  0.0f,  8.0f, 52.0f, 0 },
    { "Auto-Tune MC Cabelinho",        "Estilos",   5.0f, 100.0f,  7.0f,  3.0f, 20.0f, 68.0f, 0 },
    { "Auto-Tune L7NNON",              "Estilos",   5.0f, 100.0f,  7.0f,  3.0f, 18.0f, 68.0f, 0 },
    { "Auto-Tune Filipe Ret",          "Estilos",   6.0f, 100.0f,  8.0f,  4.0f, 22.0f, 70.0f, 0 },
    { "Auto-Tune MC Poze",              "Estilos",   1.0f, 100.0f,  1.0f,  0.0f,  8.0f, 52.0f, 0 },
    { "Auto-Tune Sidoka",              "Estilos",   0.5f, 100.0f,  0.0f,  0.0f,  5.0f, 48.0f, 0 },
    { "Auto-Tune TZ da Coronel",        "Estilos",   2.0f, 100.0f,  3.0f,  1.0f, 12.0f, 55.0f, 0 },
    { "Auto-Tune Xamã",                "Estilos",   6.0f, 100.0f,  8.0f,  4.0f, 22.0f, 72.0f, 0 },
    { "Auto-Tune Alee",                "Estilos",   3.0f, 100.0f,  4.0f,  2.0f, 15.0f, 58.0f, 0 },
    { "Auto-Tune Hungria",             "Estilos",   6.0f, 100.0f,  8.0f,  4.0f, 22.0f, 72.0f, 0 },
    { "Vibrato Natural Preservado",    "Vibrato",   5.0f, 100.0f,  8.0f,  3.0f, 45.0f, 72.0f, 0 },
    { "Voz Natural Quase Sem Tune",    "Vibrato",   8.0f, 100.0f, 12.0f,  5.0f, 35.0f, 72.0f, 0 },
    { "Vibrato Reduzido",              "Vibrato",   3.0f, 100.0f,  4.0f,  1.0f,  8.0f, 65.0f, 0 },
    { "Vocal Pop Melodico",            "Correcao",  4.0f, 100.0f,  5.0f,  2.0f, 18.0f, 65.0f, 0 },
    { "Trap Melodico Suave",           "Correcao",  3.0f, 100.0f,  4.0f,  2.0f, 15.0f, 62.0f, 0 },
    // Referencias de sonoridade (nao oficiais) adicionadas em 2026-12-20. Mantem a politica
    // de correcao audivel do banco: amount 100, retune <= 8 ms, flex <= 12, humanize <= 5.
    { "Auto-Tune Dedo",                "Estilos BR", 1.0f, 100.0f,  1.0f,  0.0f,  6.0f, 48.0f, 0 },
    { "Auto-Tune PH (Natural)",        "Estilos BR", 8.0f, 100.0f, 12.0f,  5.0f, 45.0f, 75.0f, 0 },
    { "Auto-Tune MC Levi",             "Estilos BR", 3.0f, 100.0f,  4.0f,  1.0f, 12.0f, 55.0f, 0 },
    { "Auto-Tune MC Kevin",            "Estilos BR", 4.5f, 100.0f,  6.0f,  2.0f, 18.0f, 62.0f, 0 },
    { "Auto-Tune MC Pedrinho",         "Estilos BR", 1.5f, 100.0f,  2.0f,  0.0f,  7.0f, 50.0f, 0 },
    { "Auto-Tune MC Livinho",          "Estilos BR", 6.0f, 100.0f,  9.0f,  4.0f, 26.0f, 68.0f, 0 },
    { "Auto-Tune MC Jacare (Acordei Bloqueado)", "Estilos BR", 0.0f, 100.0f, 0.0f, 0.0f, 0.0f, 46.0f, 1 },
    { "Auto-Tune MC Lele",             "Estilos BR", 2.5f, 100.0f,  3.0f,  1.0f, 10.0f, 54.0f, 0 },
    { "Auto-Tune MC JP",               "Estilos BR", 2.0f, 100.0f,  2.5f,  1.0f,  9.0f, 52.0f, 0 },
    { "Auto-Tune MC Negao",            "Estilos BR", 3.5f, 100.0f,  5.0f,  2.0f, 14.0f, 58.0f, 0 },
} };

} // namespace mixaura
