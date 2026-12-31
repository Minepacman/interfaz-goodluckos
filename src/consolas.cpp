// Ilustraciones de las consolas: dibujos propios hechos por codigo, sin logotipos ni rotulos.
// Cada una se pinta una sola vez por tamano, en un hilo aparte, y queda guardada en una textura
// (ver graf::consola), asi que en pantalla cuesta una sola orden de dibujo.
#include "base.h"

namespace {

using graf::sdCaja;

Uint32 mez(Uint32 a, Uint32 b, float t) {
    auto k = [&](int d) { int x = (a >> d) & 255, y = (b >> d) & 255; return (Uint32)std::lround(x + (y - x) * t) << d; };
    return k(16) | k(8) | k(0);
}
Uint32 osc(Uint32 c, float t) { return mez(c, 0x000000, t); }
Uint32 acl(Uint32 c, float t) { return mez(c, 0xFFFFFF, t); }
int luz(Uint32 c) { return (int)(((c >> 16) & 255) * 30 + ((c >> 8) & 255) * 59 + (c & 255) * 11) / 100; }

// Lienzo de 4:3 con el origen en el centro: x de -1.2 a 1.2, y de -0.9 a 0.9 (hacia abajo).
// Cada figura es una funcion de distancia; el borde se suaviza con ella, sin muestrear de mas.
struct Lienzo {
    int w, h;
    float esc;
    std::vector<float> p;      // RGBA con el color ya multiplicado por alfa
    explicit Lienzo(int ancho) : w(ancho), h(ancho * 3 / 4), esc(ancho / 2.4f), p((size_t)w * h * 4, 0.f) {}

    template <class F>
    void forma(float x0, float y0, float x1, float y1, F d, Uint32 arriba, Uint32 abajo, float alfa = 1) {
        int px0 = std::max(0, (int)std::floor((x0 + 1.2f) * esc) - 1), px1 = std::min(w, (int)std::ceil((x1 + 1.2f) * esc) + 1);
        int py0 = std::max(0, (int)std::floor((y0 + .9f) * esc) - 1), py1 = std::min(h, (int)std::ceil((y1 + .9f) * esc) + 1);
        for (int y = py0; y < py1; ++y) {
            float uy = (y + .5f) / esc - .9f, t = std::clamp((uy - y0) / std::max(.001f, y1 - y0), 0.f, 1.f);
            float c[3];
            for (int k = 0; k < 3; ++k) { int s = 16 - 8 * k; c[k] = lerp((float)((arriba >> s) & 255), (float)((abajo >> s) & 255), t) / 255.f; }
            float* q = &p[((size_t)y * w + px0) * 4];
            for (int x = px0; x < px1; ++x, q += 4) {
                float cob = std::clamp(.5f - d((x + .5f) / esc - 1.2f, uy) * esc, 0.f, 1.f) * alfa;
                if (cob <= 0) continue;
                for (int k = 0; k < 3; ++k) q[k] = c[k] * cob + q[k] * (1 - cob);
                q[3] = cob + q[3] * (1 - cob);
            }
        }
    }
    void caja(float cx, float cy, float hx, float hy, float r, Uint32 c, Uint32 c2, float alfa = 1) {
        forma(cx - hx, cy - hy, cx + hx, cy + hy, [=](float x, float y) { return sdCaja(x - cx, y - cy, hx, hy, r); }, c, c2, alfa);
    }
    void caja(float cx, float cy, float hx, float hy, float r, Uint32 c) { caja(cx, cy, hx, hy, r, c, c); }
    void cir(float cx, float cy, float r, Uint32 c, float alfa = 1) {
        forma(cx - r, cy - r, cx + r, cy + r, [=](float x, float y) { return std::hypot(x - cx, y - cy) - r; }, c, c, alfa);
    }
    void seg(float ax, float ay, float bx, float by, float r, Uint32 c, float alfa = 1) {
        forma(std::min(ax, bx) - r, std::min(ay, by) - r, std::max(ax, bx) + r, std::max(ay, by) + r,
              [=](float x, float y) { return graf::sdSeg(x, y, ax, ay, bx, by, r); }, c, c, alfa);
    }
    void poli(const float* v, int n, Uint32 c, Uint32 c2, float alfa = 1) {
        float x0 = 9, y0 = 9, x1 = -9, y1 = -9;
        for (int i = 0; i < n; ++i) { x0 = std::min(x0, v[i * 2]); x1 = std::max(x1, v[i * 2]); y0 = std::min(y0, v[i * 2 + 1]); y1 = std::max(y1, v[i * 2 + 1]); }
        forma(x0, y0, x1, y1, [=](float x, float y) { return graf::sdPoli(x, y, v, n); }, c, c2, alfa);
    }
    // Pieza principal: filo que la separa del fondo (claro si la pieza es oscura), y cara algo mas clara arriba.
    template <class F>
    void cuerpoF(float x0, float y0, float x1, float y1, F d, Uint32 c) {
        const float g = .024f;
        Uint32 filo = luz(c) < 90 ? acl(c, .30f) : osc(c, .52f);
        forma(x0 - g, y0 - g, x1 + g, y1 + g, [=](float x, float y) { return d(x, y) - g; }, filo, filo);
        forma(x0, y0, x1, y1, d, acl(c, luz(c) < 90 ? .10f : .16f), osc(c, .14f));
    }
    void cuerpo(float cx, float cy, float hx, float hy, float r, Uint32 c) {
        cuerpoF(cx - hx, cy - hy, cx + hx, cy + hy, [=](float x, float y) { return sdCaja(x - cx, y - cy, hx, hy, r); }, c);
    }
    // Boton redondo con su aro.
    void boton(float cx, float cy, float r, Uint32 c) { cir(cx, cy, r + .014f, osc(c, .45f)); cir(cx, cy, r, c); cir(cx - r * .25f, cy - r * .3f, r * .35f, 0xFFFFFF, .22f); }
    void cruz(float cx, float cy, float l, float g, Uint32 c) { caja(cx, cy, l, g, g * .3f, c); caja(cx, cy, g, l, g * .3f, c); cir(cx, cy, g * .55f, osc(c, .3f)); }
    // Sombra blanda en el suelo.
    void sombra(float cx, float cy, float rx, float ry) {
        int px0 = std::max(0, (int)((cx - rx + 1.2f) * esc)), px1 = std::min(w, (int)((cx + rx + 1.2f) * esc) + 1);
        int py0 = std::max(0, (int)((cy - ry + .9f) * esc)), py1 = std::min(h, (int)((cy + ry + .9f) * esc) + 1);
        for (int y = py0; y < py1; ++y)
            for (int x = px0; x < px1; ++x) {
                float q = std::hypot(((x + .5f) / esc - 1.2f - cx) / rx, ((y + .5f) / esc - .9f - cy) / ry);
                float a = .34f * std::clamp(1 - q, 0.f, 1.f);
                float* d = &p[((size_t)y * w + x) * 4];
                for (int k = 0; k < 3; ++k) d[k] *= 1 - a;
                d[3] = a + d[3] * (1 - a);
            }
    }
    // Pantallas: 0 apagada, 1 verde de cristal liquido, 2 a color, 3 monitor con letras, 4 monitor en rojo.
    void pantalla(float cx, float cy, float hx, float hy, float r, int tipo) {
        auto dentro = [=](float x, float y) { return sdCaja(x - cx, y - cy, hx, hy, r); };
        auto recorte = [&](float x0, float y0, float x1, float y1, auto d, Uint32 c, float alfa = 1) {
            forma(x0, y0, x1, y1, [=](float x, float y) { return std::max(d(x, y), dentro(x, y)); }, c, c, alfa);
        };
        static const Uint32 kFondo[5][2] = {{0x2C3644, 0x161C25}, {0xB1BF52, 0x93A338}, {0x4FA6E8, 0xA6DAF6}, {0x0E1A14, 0x0A120E}, {0x5A160E, 0x24080A}};
        caja(cx, cy, hx, hy, r, kFondo[tipo][0], kFondo[tipo][1]);
        float x0 = cx - hx, x1 = cx + hx, y0 = cy - hy, y1 = cy + hy;
        if (tipo == 1) {
            const Uint32 t = 0x4E5F1E;
            recorte(x0, y0, x1, y1, [=](float x, float y) { return sdCaja(x - cx, y - (cy + hy * .78f), hx, hy * .1f, 0); }, t);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return sdCaja(x - (cx - hx * .45f), y - (cy + hy * .36f), hx * .13f, hy * .3f, 0); }, t);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return sdCaja(x - (cx + hx * .42f), y - (cy - hy * .1f), hx * .3f, hy * .1f, 0); }, t, .8f);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return std::hypot(x - (cx + hx * .1f), y - (cy + hy * .46f)) - hy * .2f; }, t);
        } else if (tipo == 2) {
            recorte(x0, y0, x1, y1, [=](float x, float y) { return std::hypot(x - (cx + hx * .5f), y - (cy - hy * .35f)) - hy * .26f; }, 0xFFD84A);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return std::hypot(x - (cx - hx * .4f), y - (cy + hy * 1.25f)) - hy * 1.05f; }, 0x2F9A48);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return std::hypot(x - (cx + hx * .55f), y - (cy + hy * 1.5f)) - hy * 1.05f; }, 0x57BE4E);
        } else if (tipo == 3) {
            const Uint32 v = 0x5BE37A;
            float g = hy * .045f, ix = cx - hx * .78f;
            seg(ix, cy - hy * .6f, ix + hx * .5f, cy - hy * .6f, g, v);
            seg(ix, cy - hy * .3f, ix + hx * .95f, cy - hy * .3f, g, v);
            seg(ix, cy, ix + hx * .2f, cy, g, v);
            caja(ix + hx * .38f, cy, hx * .06f, hy * .09f, 0, v);
        } else if (tipo == 4) {
            recorte(x0, y0, x1, y1, [=](float x, float y) { return sdCaja(x - cx, y - (cy + hy * .7f), hx, hy * .3f, 0); }, 0x3A1E12);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return std::hypot(x - cx, y - (cy - hy * .1f)) - hy * .42f; }, 0xE8601C);
            recorte(x0, y0, x1, y1, [=](float x, float y) { return std::hypot(x - cx, y - (cy - hy * .1f)) - hy * .24f; }, 0xFFC23A);
        }
        // Reflejo del cristal, en diagonal.
        recorte(x0, y0, x1, y1, [=](float x, float y) { return (x - cx) * -.8f + (y - cy) * .6f + hx * .32f; }, 0xFFFFFF, tipo == 0 ? .10f : .13f);
    }
};

void gameBoy(Lienzo& L) {
    L.sombra(0, .81f, .6f, .07f);
    L.cuerpo(0, -.03f, .5f, .78f, .06f, 0xCBCAC4);
    L.caja(0, -.37f, .42f, .31f, .04f, 0x777B8A, 0x62667A);
    L.seg(-.36f, -.635f, .0f, -.635f, .008f, 0x93305F);
    L.seg(-.36f, -.605f, .0f, -.605f, .008f, 0x33448F);
    L.cir(-.35f, -.38f, .022f, 0xD93A3A);
    L.pantalla(.03f, -.35f, .27f, .215f, .015f, 1);
    L.cruz(-.27f, .26f, .14f, .048f, 0x2A2B30);
    L.boton(.35f, .2f, .07f, 0x9C2E60);
    L.boton(.16f, .3f, .07f, 0x9C2E60);
    L.seg(-.13f, .55f, -.04f, .51f, .024f, 0x8D8C87);
    L.seg(.04f, .55f, .13f, .51f, .024f, 0x8D8C87);
    for (int i = 0; i < 4; ++i) L.seg(.17f + i * .06f, .7f, .25f + i * .06f, .58f, .013f, 0xA09F99);
}

void gameBoyColor(Lienzo& L) {
    L.sombra(0, .81f, .58f, .07f);
    L.cuerpoF(-.47f, -.8f, .47f, .76f, [](float x, float y) { return std::min(sdCaja(x, y + .14f, .47f, .66f, .07f), sdCaja(x, y - .3f, .47f, .46f, .2f)); }, 0xF3C22E);
    L.caja(0, -.42f, .4f, .3f, .06f, 0x26282E, 0x1B1C21);
    L.pantalla(0, -.44f, .27f, .21f, .012f, 2);
    L.cir(-.345f, -.44f, .02f, 0xE23B3B);
    L.cruz(-.24f, .2f, .13f, .046f, 0x2A2B30);
    L.boton(.32f, .14f, .07f, 0x3C3D44);
    L.boton(.14f, .24f, .07f, 0x3C3D44);
    L.seg(-.12f, .47f, -.04f, .47f, .022f, 0x77632A);
    L.seg(.04f, .47f, .12f, .47f, .022f, 0x77632A);
    for (int i = 0; i < 6; ++i) L.cir(.2f + (i % 3) * .07f, .57f + (i / 3) * .07f, .017f, 0xA98318);
}

void gameBoySP(Lienzo& L) {
    const Uint32 c = 0xC6CAD2;
    L.sombra(0, .82f, .62f, .07f);
    L.cuerpo(0, -.43f, .54f, .375f, .08f, c);
    L.cuerpo(0, .41f, .54f, .375f, .08f, c);
    L.caja(0, -.01f, .44f, .06f, .03f, 0xA3A7B0, 0x8D919B);
    L.caja(0, -.44f, .45f, .3f, .04f, 0x17191E);
    L.pantalla(0, -.44f, .385f, .25f, .012f, 2);
    L.cir(0, .13f, .028f, 0x8A8E97);
    L.cruz(-.28f, .37f, .13f, .046f, 0x4C4F57);
    L.boton(.35f, .3f, .072f, 0xEDEFF2);
    L.boton(.17f, .42f, .072f, 0xEDEFF2);
    L.cir(-.07f, .67f, .033f, 0x8A8E97);
    L.cir(.07f, .67f, .033f, 0x8A8E97);
}

void nes(Lienzo& L) {
    L.sombra(0, .62f, 1.1f, .09f);
    L.cuerpo(0, .02f, 1.0f, .5f, .04f, 0xD6D4CE);
    L.caja(0, -.3f, .975f, .16f, .03f, 0xECEAE5, 0xDAD8D2);
    for (int i = 0; i < 5; ++i) L.seg(.34f + i * .13f, -.4f, .34f + i * .13f, -.21f, .013f, 0xBDBBB5);
    L.seg(-.96f, -.115f, .96f, -.115f, .009f, 0x8E8C86);
    L.caja(0, .21f, .975f, .13f, .0f, 0x2D2D32, 0x222226);
    L.cir(-.84f, .21f, .03f, 0xE23B3B);
    L.caja(-.62f, .21f, .11f, .058f, .012f, 0x74747A);
    L.caja(-.34f, .21f, .11f, .058f, .012f, 0x74747A);
    for (float x : {.42f, .76f}) { L.caja(x, .21f, .13f, .075f, .02f, 0x0B0B0D); L.caja(x, .21f, .09f, .038f, .01f, 0x45454B); }
}

void snes(Lienzo& L) {
    L.sombra(0, .65f, 1.1f, .09f);
    L.cuerpo(0, .04f, 1.0f, .52f, .1f, 0xD5D1DA);
    L.caja(0, -.08f, .58f, .34f, .06f, 0xBEB9C7, 0xAEA8BA);
    L.caja(0, -.25f, .45f, .075f, .02f, 0x3B3842);
    L.caja(0, -.25f, .39f, .03f, .01f, 0x17161B);
    L.caja(-.37f, .1f, .13f, .075f, .02f, 0x7556C4, 0x5A3CA3);
    L.caja(.37f, .1f, .13f, .075f, .02f, 0x7556C4, 0x5A3CA3);
    L.caja(0, .1f, .1f, .075f, .02f, 0x8F8A9C, 0x7C7789);
    L.caja(0, .45f, .975f, .085f, .05f, 0xAAA5B4, 0x9C97A7);
    L.caja(-.52f, .45f, .17f, .04f, .02f, 0x3F3C47);
    L.caja(-.1f, .45f, .17f, .04f, .02f, 0x3F3C47);
    L.cir(.72f, .45f, .03f, 0xE23B3B);
}

void n64(Lienzo& L) {
    L.sombra(0, .68f, 1.1f, .09f);
    L.cuerpoF(-1.0f, -.46f, 1.0f, .62f, [](float x, float y) {
        return std::min(sdCaja(x, y - .0f, .96f, .46f, .24f), std::min(std::hypot(x + .68f, y - .32f) - .3f, std::hypot(x - .68f, y - .32f) - .3f)); }, 0x3D3E45);
    L.caja(0, -.2f, .48f, .17f, .07f, 0x2B2C31, 0x232428);
    L.caja(0, -.22f, .37f, .05f, .02f, 0x0D0E10);
    L.caja(-.7f, -.14f, .12f, .05f, .025f, 0x63646B);
    L.caja(.7f, -.14f, .12f, .05f, .025f, 0x63646B);
    L.caja(0, .12f, .2f, .07f, .02f, 0x4A4B52);
    L.cir(0, .31f, .028f, 0xE23B3B);
    for (float x : {-.57f, -.19f, .19f, .57f}) { L.caja(x, .5f, .12f, .065f, .035f, 0x0F1012); L.cir(x, .5f, .03f, 0x3A3B41); }
}

void nds(Lienzo& L) {
    const Uint32 c = 0xEEF0F3, g = 0x9A9EA7;
    L.sombra(0, .82f, .7f, .07f);
    L.cuerpo(0, -.43f, .62f, .375f, .07f, c);
    L.cuerpo(0, .41f, .62f, .375f, .07f, c);
    L.caja(0, -.01f, .5f, .05f, .025f, 0xC9CDD4, 0xB4B8C0);
    L.caja(0, -.44f, .385f, .29f, .02f, 0x1A1C21);
    L.pantalla(0, -.44f, .34f, .25f, .01f, 2);
    for (int i = 0; i < 6; ++i) { L.cir(-.5f, -.52f + (i % 3) * .08f, .015f, g); L.cir(.5f, -.52f + (i % 3) * .08f, .015f, g); }
    L.caja(0, .38f, .34f, .27f, .02f, 0x1A1C21);
    L.pantalla(0, .38f, .3f, .23f, .01f, 0);
    L.cruz(-.48f, .34f, .085f, .03f, g);
    for (int i = 0; i < 4; ++i) L.cir(.48f + (i == 0 ? .068f : i == 1 ? -.068f : 0), .34f + (i == 2 ? .068f : i == 3 ? -.068f : 0), .03f, g);
}

void megaDrive(Lienzo& L) {
    L.sombra(0, .65f, 1.1f, .09f);
    L.cuerpo(0, .04f, 1.0f, .52f, .08f, 0x26272C);
    L.cir(-.24f, -.0f, .45f, 0x45464E);
    L.cir(-.24f, -.0f, .405f, 0x2B2C32);
    L.caja(-.24f, -.05f, .31f, .08f, .02f, 0x121215);
    L.caja(-.24f, -.05f, .26f, .03f, .01f, 0x000000);
    L.caja(.62f, -.1f, .035f, .2f, .02f, 0x0C0C0F);
    L.caja(.62f, -.02f, .075f, .04f, .012f, 0xE4E5E9);
    L.caja(.44f, .34f, .1f, .04f, .012f, 0xE4E5E9);
    L.caja(.8f, .34f, .07f, .04f, .012f, 0xB4B6BD);
    L.cir(.62f, -.38f, .028f, 0xE23B3B);
    L.seg(-.93f, .44f, .2f, .44f, .007f, 0x5A5B63);
}

void masterSystem(Lienzo& L) {
    L.sombra(0, .6f, 1.1f, .09f);
    L.cuerpo(0, .02f, 1.0f, .46f, .04f, 0x202126);
    static const float cuna[8] = {.16f, -.41f, .97f, -.41f, .97f, .12f, .42f, .12f};
    L.poli(cuna, 4, 0xD23A30, 0xA9261F);
    L.caja(.66f, -.15f, .22f, .13f, .02f, 0x17181C);
    L.caja(-.4f, -.18f, .42f, .1f, .02f, 0x393A41, 0x2E2F35);
    L.caja(-.4f, -.18f, .36f, .033f, .01f, 0x0A0A0C);
    L.seg(-.92f, .13f, .34f, .13f, .007f, 0x7E8088);
    L.caja(-.34f, .31f, .34f, .022f, .01f, 0x000000);
    L.cir(.28f, .31f, .026f, 0xE23B3B);
    L.caja(.52f, .31f, .09f, .04f, .012f, 0x8D8F96);
    L.caja(.76f, .31f, .09f, .04f, .012f, 0x8D8F96);
}

void gameGear(Lienzo& L) {
    L.sombra(0, .62f, 1.14f, .08f);
    L.cuerpo(0, 0, 1.06f, .54f, .26f, 0x26272C);
    L.caja(0, -.03f, .46f, .39f, .06f, 0x0D0E11);
    L.pantalla(0, -.03f, .37f, .29f, .02f, 2);
    L.cir(-.75f, -.04f, .19f, 0x131417);
    L.cruz(-.75f, -.04f, .12f, .042f, 0x45464E);
    L.boton(.63f, .08f, .075f, 0x45464E);
    L.boton(.86f, -.08f, .075f, 0x45464E);
    L.seg(.68f, -.34f, .8f, -.34f, .03f, 0x2D6FDA);
    for (int i = 0; i < 3; ++i) L.seg(-.86f + i * .07f, .3f, -.8f + i * .07f, .4f, .013f, 0x0D0E11);
}

void segaCD(Lienzo& L) {
    L.sombra(0, .63f, 1.14f, .09f);
    L.cuerpo(0, .04f, 1.06f, .5f, .07f, 0x222328);
    L.caja(-.58f, -.0f, .4f, .38f, .05f, 0x303138, 0x292A30);
    L.cir(-.58f, -.02f, .27f, 0x45464E);
    L.cir(-.58f, -.02f, .235f, 0x2B2C32);
    L.caja(-.58f, -.05f, .2f, .05f, .015f, 0x08080A);
    L.cir(.42f, .03f, .45f, 0x303138);
    L.cir(.42f, .03f, .39f, 0xC9CED8);
    static const float brillo[6] = {.42f, .03f, .82f, -.2f, .7f, -.36f};
    static const float brillo2[6] = {.42f, .03f, .02f, .26f, .14f, .42f};
    L.forma(.03f, -.36f, .81f, .42f, [](float x, float y) { return std::max(graf::sdPoli(x, y, brillo, 3), std::hypot(x - .42f, y - .03f) - .39f); }, 0xFFFFFF, 0xFFFFFF, .55f);
    L.forma(.03f, -.36f, .81f, .42f, [](float x, float y) { return std::max(graf::sdPoli(x, y, brillo2, 3), std::hypot(x - .42f, y - .03f) - .39f); }, 0x8FB4E8, 0x8FB4E8, .5f);
    L.cir(.42f, .03f, .13f, 0xECEEF2);
    L.cir(.42f, .03f, .05f, 0x222328);
    L.cir(-.9f, .42f, .024f, 0xE23B3B);
    L.cir(-.8f, .42f, .024f, 0x4BD964);
}

void dreamcast(Lienzo& L) {
    L.sombra(0, .76f, .86f, .08f);
    L.cuerpo(0, -.03f, .76f, .72f, .1f, 0xF0F1F3);
    L.cir(0, -.15f, .5f, 0xCDD0D6);
    L.cir(0, -.15f, .46f, 0xF7F8F9);
    L.seg(-.3f, -.58f, .3f, -.58f, .012f, 0xC3C6CD);
    L.boton(-.56f, .43f, .075f, 0xE3E5E9);
    L.boton(.56f, .43f, .075f, 0xE3E5E9);
    static const float tri[6] = {-.07f, .38f, .07f, .38f, 0, .5f};
    L.poli(tri, 3, 0xF7941D, 0xE87A12);
    for (float x : {-.42f, -.14f, .14f, .42f}) L.caja(x, .61f, .1f, .035f, .015f, 0x8E9198);
}

void playStation(Lienzo& L) {
    const Uint32 g = 0xAFB1B9, c = 0xD8D9DE;
    L.sombra(0, .72f, 1.08f, .09f);
    L.cuerpo(0, 0, .98f, .64f, .05f, 0xCBCCD2);
    L.cir(0, -.14f, .47f, g);
    L.cir(0, -.14f, .43f, c);
    L.cir(0, -.14f, .075f, 0xC0C2C9);
    L.cir(-.77f, .34f, .11f, g); L.cir(-.77f, .34f, .085f, c);
    L.cir(-.77f, .06f, .07f, g); L.cir(-.77f, .06f, .05f, c);
    L.cir(.77f, .34f, .11f, g);  L.cir(.77f, .34f, .085f, c);
    L.cir(-.57f, .42f, .022f, 0x4BD964);
    L.caja(0, .55f, .955f, .085f, .03f, 0xB0B2B9, 0xA2A4AC);
    L.caja(-.42f, .53f, .24f, .022f, .008f, 0x44464C);
    L.caja(.42f, .53f, .24f, .022f, .008f, 0x44464C);
}

void psp(Lienzo& L) {
    const Uint32 g = 0x4A4B53;
    L.sombra(0, .58f, 1.16f, .08f);
    L.cuerpo(0, 0, 1.1f, .48f, .3f, 0x1C1D22);
    L.caja(0, -.25f, .98f, .17f, .14f, 0xFFFFFF, 0xFFFFFF, .07f);
    L.caja(0, -.02f, .6f, .36f, .03f, 0x050607);
    L.pantalla(0, -.02f, .55f, .31f, .015f, 2);
    L.cruz(-.85f, -.1f, .1f, .036f, g);
    L.cir(-.83f, .2f, .065f, 0x35363D);
    for (int i = 0; i < 4; ++i) L.cir(.85f + (i == 0 ? .085f : i == 1 ? -.085f : 0), -.08f + (i == 2 ? .085f : i == 3 ? -.085f : 0), .04f, g);
    for (int i = 0; i < 4; ++i) L.seg(-.33f + i * .2f, .42f, -.27f + i * .2f, .42f, .013f, g);
}

void pcEngine(Lienzo& L) {
    L.sombra(0, .78f, .8f, .08f);
    L.caja(0, .58f, .34f, .2f, .03f, 0x55565C);
    L.caja(0, .58f, .32f, .18f, .02f, 0x2B2C30);
    L.caja(0, .66f, .24f, .06f, .01f, 0xE2672B);
    L.cuerpo(0, -.1f, .7f, .6f, .05f, 0xF3F3ED);
    L.caja(0, .43f, .44f, .03f, .012f, 0x3A3B3F);
    L.caja(-.34f, -.36f, .26f, .2f, .03f, 0xDDDDD4, 0xD2D2C8);
    L.caja(-.34f, -.32f, .16f, .035f, .015f, 0x6B6C70);
    L.caja(-.42f, -.32f, .05f, .03f, .01f, 0xE2672B);
    for (int i = 0; i < 4; ++i) L.seg(.14f + i * .13f, -.52f, .14f + i * .13f, -.2f, .013f, 0xD3D3CA);
    L.seg(-.66f, .1f, .66f, .1f, .008f, 0xCDCDC4);
    L.cir(.5f, .27f, .026f, 0xE23B3B);
}

// Mueble de recreativa visto de frente. tipo 0: rojo con cuatro ventanillas; 2: negro con franjas.
void mueble(Lienzo& L, int tipo) {
    const Uint32 c = tipo == 0 ? 0xC6282E : 0x202127, borde = tipo == 0 ? 0xF4F4F4 : 0xD94E9E;
    L.sombra(0, .8f, .72f, .08f);
    L.cuerpo(0, -.03f, .5f, .78f, .05f, c);
    if (tipo == 0) {
        L.caja(0, -.7f, .42f, .07f, .02f, 0xFAFAFA, 0xE4E4E4);
        static const Uint32 v[4] = {0xF6D548, 0x58B8F0, 0xF08A3C, 0x7AD06A};
        for (int i = 0; i < 4; ++i) L.caja(-.315f + i * .21f, -.56f, .09f, .04f, .008f, v[i]);
    } else {
        L.caja(0, -.66f, .42f, .1f, .02f, 0xF25CB0, 0xF6B34A);
        for (float x : {-.455f, .455f}) L.seg(x, -.5f, x, .7f, .012f, borde);
    }
    float py = tipo == 0 ? -.25f : -.3f;
    L.caja(0, py, .42f, .24f, .03f, 0x0E0F12);
    L.pantalla(0, py, .35f, .19f, .03f, 2);
    static const float panel[8] = {-.54f, .03f, .54f, .03f, .6f, .21f, -.6f, .21f};
    L.forma(-.63f, 0, .63f, .24f, [](float x, float y) { return graf::sdPoli(x, y, panel, 4) - .024f; }, osc(c, .5f), osc(c, .5f));
    L.poli(panel, 4, tipo == 0 ? 0xE9E9E9 : 0x3A3B43, tipo == 0 ? 0xCFCFCF : 0x2B2C33);
    L.seg(-.3f, .12f, -.3f, .02f, .018f, 0x9FA2A9);
    L.cir(-.3f, 0, .055f, tipo == 0 ? 0x26272C : 0xE23B3B);
    static const Uint32 bot[4] = {0xE23B3B, 0xF2C230, 0x3DB54A, 0x2D6FDA};
    if (tipo == 0) for (int i = 0; i < 4; ++i) L.cir(-.02f + i * .14f, .12f, .042f, bot[i]);
    else for (int i = 0; i < 3; ++i) L.cir(.04f + i * .15f, .12f - (i == 1 ? .03f : 0), .045f, 0xF2F2F2);
    L.caja(0, .5f, .17f, .14f, .02f, osc(c, .45f));
    L.caja(-.06f, .47f, .025f, .045f, .008f, 0xE23B3B);
    L.caja(.06f, .47f, .025f, .045f, .008f, 0xE23B3B);
}

// Mueble bajo y blanco, de los de sentarse, con seis botones.
void muebleBajo(Lienzo& L) {
    L.sombra(0, .8f, .8f, .08f);
    L.cuerpo(0, .5f, .54f, .27f, .06f, 0xDFE2E7);
    L.caja(0, .52f, .54f, .035f, 0, 0x2B62B8);
    L.cuerpo(0, .2f, .68f, .1f, .04f, 0xD2D6DC);
    L.cuerpo(0, -.36f, .6f, .45f, .16f, 0xF1F2F4);
    L.caja(0, -.36f, .47f, .33f, .07f, 0x15171C);
    L.pantalla(0, -.36f, .41f, .27f, .05f, 2);
    L.seg(-.44f, .2f, -.44f, .1f, .018f, 0x9FA2A9);
    L.cir(-.44f, .08f, .055f, 0xE23B3B);
    for (int i = 0; i < 6; ++i) L.cir(-.14f + (i % 3) * .17f, .16f + (i / 3) * .085f, .036f, i < 3 ? 0x2D6FDA : 0xF2C230);
}

void pc(Lienzo& L, bool rojo) {
    const Uint32 c = 0xDAD4C0, h = 0xBFB9A4;
    L.sombra(0, .76f, 1.0f, .08f);
    L.cuerpo(0, -.3f, .56f, .46f, .06f, c);
    L.caja(0, -.32f, .47f, .36f, .08f, h, 0xB0AA95);
    L.pantalla(0, -.32f, .41f, .3f, .06f, rojo ? 4 : 3);
    L.cir(.44f, .09f, .02f, 0x4BD964);
    L.caja(0, .21f, .18f, .06f, .01f, h);
    L.cuerpo(0, .48f, .86f, .2f, .03f, c);
    L.caja(.4f, .42f, .3f, .024f, .008f, 0x55524A);
    L.caja(.4f, .55f, .3f, .024f, .008f, 0x8B8778);
    L.caja(-.56f, .48f, .16f, .11f, .015f, 0xCDC7B2, 0xC2BCA7);
    L.cir(-.64f, .48f, .024f, 0x4BD964);
    L.caja(-.5f, .48f, .035f, .035f, .008f, 0x8F8B7D);
    for (int i = 0; i < 3; ++i) L.seg(-.2f, .42f + i * .06f, .0f, .42f + i * .06f, .008f, h);
}

// Sistema que no esta en la lista: una consola cualquiera con su cartucho, con la etiqueta del color del sistema.
void generica(Lienzo& L, Uint32 tinte) {
    L.sombra(0, .68f, 1.0f, .09f);
    L.cuerpo(0, -.3f, .38f, .36f, .04f, 0x8D9199);
    L.caja(0, -.38f, .29f, .19f, .02f, acl(tinte, .25f), tinte);
    L.cuerpo(0, .26f, .9f, .34f, .08f, 0xDDE0E5);
    L.caja(0, -.02f, .48f, .04f, .015f, 0x2A2C31);
    L.caja(-.56f, .24f, .14f, .05f, .02f, 0x9A9EA6);
    L.caja(.56f, .24f, .14f, .05f, .02f, 0x9A9EA6);
    L.cir(0, .26f, .03f, 0xE23B3B);
    L.caja(-.3f, .48f, .16f, .035f, .015f, 0x55585E);
    L.caja(.3f, .48f, .16f, .035f, .015f, 0x55585E);
}

}  // namespace

SDL_Surface* consolaPintar(int id, Color tinte, int ancho) {
    Lienzo L(std::clamp(ancho, 16, 512));
    switch (id) {
    case CON_GB:   gameBoy(L); break;
    case CON_GBC:  gameBoyColor(L); break;
    case CON_GBA:  gameBoySP(L); break;
    case CON_NES:  nes(L); break;
    case CON_SNES: snes(L); break;
    case CON_N64:  n64(L); break;
    case CON_NDS:  nds(L); break;
    case CON_MD:   megaDrive(L); break;
    case CON_SMS:  masterSystem(L); break;
    case CON_GG:   gameGear(L); break;
    case CON_SCD:  segaCD(L); break;
    case CON_DC:   dreamcast(L); break;
    case CON_PSX:  playStation(L); break;
    case CON_PSP:  psp(L); break;
    case CON_PCE:  pcEngine(L); break;
    case CON_NEO:  mueble(L, 0); break;
    case CON_CPS:  muebleBajo(L); break;
    case CON_ARC:  mueble(L, 2); break;
    case CON_DOS:  pc(L, false); break;
    case CON_DOOM: pc(L, true); break;
    default:       generica(L, (Uint32)tinte.r << 16 | (Uint32)tinte.g << 8 | tinte.b); break;
    }
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, L.w, L.h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) return nullptr;
    for (int y = 0; y < L.h; ++y) {
        Uint8* d = (Uint8*)s->pixels + (size_t)y * s->pitch;
        const float* q = &L.p[(size_t)y * L.w * 4];
        for (int x = 0; x < L.w; ++x, q += 4, d += 4) {
            float a = q[3];
            for (int k = 0; k < 3; ++k) d[k] = a > 0 ? (Uint8)std::lround(255 * std::clamp(q[k] / a, 0.f, 1.f)) : 0;
            d[3] = (Uint8)std::lround(255 * std::clamp(a, 0.f, 1.f));
        }
    }
    return s;
}

// Para revisar los dibujos sin abrir el menu: interfaz --consolas hoja.bmp
bool consolaHoja(const char* ruta) {
    const int W = 1792;
    static const struct { int lado, porFila; Uint32 fondo; } kTira[] = {{256, 7, 0x12305E}, {128, 14, 0xE9EDEA}, {96, 18, 0x0C3A10}, {64, 28, 0xEEF2F6}, {64, 28, 0x171D25}};
    int alto = 0;
    for (auto& t : kTira) alto += ((N_CONSOLAS + t.porFila - 1) / t.porFila) * (t.lado * 3 / 4 + 8) + 8;
    SDL_Surface* h = SDL_CreateRGBSurfaceWithFormat(0, W, alto, 24, SDL_PIXELFORMAT_BGR24);
    if (!h) return false;
    int y = 0;
    for (auto& t : kTira) {
        int filas = (N_CONSOLAS + t.porFila - 1) / t.porFila, ch = t.lado * 3 / 4 + 8;
        SDL_Rect f{0, y, W, filas * ch + 8};
        SDL_FillRect(h, &f, SDL_MapRGB(h->format, (Uint8)(t.fondo >> 16), (Uint8)(t.fondo >> 8), (Uint8)t.fondo));
        for (int i = 0; i < N_CONSOLAS; ++i) {
            SDL_Surface* s = consolaPintar(i, rgb(0x3E9A56), t.lado);
            if (!s) continue;
            SDL_Rect d{(i % t.porFila) * (W / t.porFila) + (W / t.porFila - t.lado) / 2, y + 8 + (i / t.porFila) * ch, 0, 0};
            SDL_BlitSurface(s, nullptr, h, &d);
            SDL_FreeSurface(s);
        }
        y += filas * ch + 8;
    }
    bool ok = SDL_SaveBMP(h, ruta) == 0;
    SDL_FreeSurface(h);
    return ok;
}
