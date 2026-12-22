#pragma once

enum class Idioma { Ingles, Portugues };

struct Texto {
    const char* en;
    const char* pt;
    const char* em(Idioma idioma) const { return idioma == Idioma::Portugues ? pt : en; }
};
