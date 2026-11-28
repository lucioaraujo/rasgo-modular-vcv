// Teste sem janela (28/11/2026, autor: "os módulos no vcv estão com os knobs
// se tocando"): passa cada painel pelo mesmo ajuste do CascaWidget (tamanho
// das peças, aproximar, estreitar, subir) e mede as peças com o tamanho REAL
// da biblioteca do VCV. Duas peças a menos de 0,5 mm (ou um knob dentro do
// visor) contam como toque.
#include "../src/Casca.hpp"
#include "modulos.inc"
#include <cmath>
#include <cstdio>

rack::plugin::Plugin* pluginInstance = nullptr;
using namespace rasgo_vcv;
namespace rm = rasgo::modular;

static int toques = 0;

template <class D>
void confere(const char* slug) {
    D modelo;
    rm::Panel p = modelo.panel();
    std::vector<int> tam(p.widgets.size(), 0);
    std::vector<float> larg(p.widgets.size(), 0.0f);
    for (std::size_t k = 0; k < p.widgets.size(); ++k) {
        const auto& w = p.widgets[k];
        if (w.kind == WK::Knob) { tam[k] = tamanhoKnob(p, w); larg[k] = tam[k] == 2 ? 12.7f : (tam[k] == 1 ? 10.0f : 8.0f); }
        else if (w.kind == WK::Jack) larg[k] = 8.4f;
        else if (w.kind == WK::Slider) larg[k] = 6.0f;
        else if (w.kind == WK::Toggle) larg[k] = 6.0f;
    }
    aproximarFileiras(p, larg);
    estreitar(p, larg);
    subirControles(p);
    // diâmetros reais (mm): RoundSmall 7,68 · RoundBlack 9,60 · RoundLarge 12,19 · PJ301M 8,03
    struct C { float x, y, r; std::string n; };
    std::vector<C> cs;
    std::vector<rm::Widget> vis;
    for (std::size_t k = 0; k < p.widgets.size(); ++k) {
        const auto& w = p.widgets[k];
        if (w.kind == WK::Knob) {
            const float d = w.span > 1.0f ? w.span : 8.0f, real = tam[k] == 2 ? 12.19f : (tam[k] == 1 ? 9.60f : 7.68f);
            cs.push_back({w.x + d * 0.5f, w.y + d * 0.5f, real * 0.5f, w.label});
        } else if (w.kind == WK::Jack) cs.push_back({w.x, w.y, 4.0f, w.label});
        else if (w.kind == WK::Display) vis.push_back(w);
    }
    for (std::size_t i = 0; i < cs.size(); ++i) {
        for (std::size_t j = i + 1; j < cs.size(); ++j) {
            const float d = std::hypot(cs[i].x - cs[j].x, cs[i].y - cs[j].y);
            if (d < cs[i].r + cs[j].r + 0.5f) {
                std::printf("TOQUE %s: %s x %s (folga %.1f mm)\n", slug, cs[i].n.c_str(), cs[j].n.c_str(), d - cs[i].r - cs[j].r);
                ++toques;
            }
        }
        for (const auto& v : vis) {
            const float dw = v.span > 1.0f ? v.span : 16.0f;
            const float px = std::clamp(cs[i].x, v.x, v.x + dw), py = std::clamp(cs[i].y, v.y, v.y + v.height);
            if (std::hypot(cs[i].x - px, cs[i].y - py) < cs[i].r) {
                std::printf("TOQUE %s: %s x visor\n", slug, cs[i].n.c_str());
                ++toques;
            }
        }
    }
}

int main() {
#define RASGO_MODELO(Classe, slug) confere<rm::Classe>(slug);
    RASGO_MODELOS(RASGO_MODELO)
#undef RASGO_MODELO
    std::printf(toques ? "%d toques\n" : "painéis: nenhum toque\n", toques);
    return toques ? 1 : 0;
}
