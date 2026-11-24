// winged_edge.hpp — B-rep winged-edge com operadores de Euler e de adjacência
//
// Cada aresta e vai de v[0] a v[1] e tem dois lados:
//   lado 0: face f[0], percorrida v0 -> v1
//   lado 1: face f[1], percorrida v1 -> v0
// As 4 "asas" são next[s] / prev[s]: a aresta seguinte / anterior no ciclo da face f[s].
// Todas as faces são percorridas em sentido anti-horário vistas de fora.
//
// Dart = (aresta, lado) indica em que sentido uma aresta está sendo percorrida.
#pragma once

#include "mesh.hpp"
#include "rotator3.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace geometry::winged
{
    // Índices nos vetores V, E e F (-1 = nenhum).
    using VId = int;
    using EId = int;
    using FId = int;

    struct Dart
    {
        EId e;
        int s; // lado: 0 ou 1
        bool operator==(const Dart &) const = default;
    };

    struct Vertex
    {
        Vec3f p;
        EId e = -1; // uma aresta incidente
    };

    struct Edge
    {
        std::array<VId, 2> v;          // v[0] -> v[1]
        std::array<FId, 2> f;          // face de cada lado
        std::array<EId, 2> next, prev; // asas, por lado
        bool alive = true;             // false depois do KEMR
    };

    struct Face
    {
        std::vector<Dart> loops; // um dart de cada ciclo da face (mais de um = face com anéis)
    };

    class Solid
    {
    public:
        std::vector<Vertex> V;
        std::vector<Edge> E;
        std::vector<Face> F;

        // ───────────────────────── operadores de Euler ─────────────────────────

        // Make Vertex Face Solid: sólido mínimo com 1 vértice e 1 face (vértice 0, face 0).
        void MVFS(const Vec3f &p)
        {
            V.push_back({p});
            F.push_back({});
        }

        // Make Edge Vertex: cria um vértice em p ligado a v por uma nova aresta dentro da face f.
        VId MEV(FId f, VId v, const Vec3f &p)
        {
            VId w = int(V.size());
            V.push_back({p});
            EId e = addEdge(v, w, f, f);
            Dart a{e, 0}, b{e, 1}; // a: v -> w, b: w -> v

            if (V[v].e < 0) // v isolado: o ciclo é só a -> b -> a
            {
                link(a, b);
                link(b, a);
                F[f].loops.push_back(a);
                V[v].e = e;
            }
            else // insere a, b no ciclo:  ... in -> [a -> b] -> out ...
            {
                Dart in = find(f, v).in;
                Dart out = next(in);
                link(in, a);
                link(a, b);
                link(b, out);
            }
            V[w].e = e;
            return w;
        }

        // Make Edge Face: liga v1 a v2 (mesmo ciclo da face f) e divide f em duas.
        // A face nova fica com o trecho v1 ... v2; f fica com o resto. Devolve a face nova.
        FId MEF(FId f, VId v1, VId v2)
        {
            auto [loop1, in1] = find(f, v1);
            auto [loop2, in2] = find(f, v2);
            Dart out1 = next(in1), out2 = next(in2);

            FId g = int(F.size());
            F.push_back({});
            EId e = addEdge(v1, v2, f, g);
            Dart a{e, 0}, b{e, 1}; // a: v1 -> v2 (face f), b: v2 -> v1 (face g)

            link(in1, a);
            link(a, out2); // ciclo de f:  out2 ... in1, a
            link(in2, b);
            link(b, out1); // ciclo de g:  out1 ... in2, b

            for (Dart d : cycle(b))
                E[d.e].f[d.s] = g;
            F[f].loops[loop1] = a;
            F[g].loops = {b};
            return g;
        }

        // Kill Edge Make Ring: remove uma ponte (aresta com a mesma face dos dois lados), partindo
        // o ciclo em dois. O ciclo que passa por ringVertex vira um anel novo da face.
        void KEMR(EId e, VId ringVertex)
        {
            Edge &ed = E[e];
            FId f = ed.f[0];
            Dart a{e, 0}, b{e, 1};
            int l = loopOf(f, a);
            Dart pa = prev(a), na = next(a), pb = prev(b), nb = next(b);

            link(pb, na); // ciclo em torno de v[1]
            link(pa, nb); // ciclo em torno de v[0]
            V[ed.v[0]].e = pa.e;
            V[ed.v[1]].e = pb.e;
            ed.alive = false;

            bool ringAtV1 = ringVertex == ed.v[1];
            F[f].loops[l] = ringAtV1 ? nb : na;
            F[f].loops.push_back(ringAtV1 ? na : nb);
        }

        // ─────────────── operações de construção (feitas só com MVFS/MEV/MEF) ───────────────

        struct Lamina { FId front, back; };

        // Polígono plano com duas faces. `front` percorre pts na ordem dada; `back`, ao contrário.
        Lamina lamina(const std::vector<Vec3f> &pts)
        {
            MVFS(pts[0]);
            FId back = 0;
            VId last = 0;
            for (std::size_t i = 1; i < pts.size(); ++i)
                last = MEV(back, last, pts[i]);
            FId front = MEF(back, 0, last);
            return {front, back};
        }

        // Varredura: de cada vértice de f sobe uma aresta (MEV) até map(posição) e fecha cada lado
        // com um quadrilátero (MEF). Devolve a nova tampa, que fica no lugar de f.
        template <class Map>
        FId sweep(FId f, Map map)
        {
            std::vector<VId> base = FV(f), top;
            for (VId v : base)
                top.push_back(MEV(f, v, map(V[v].p)));

            const std::size_t n = top.size();
            for (std::size_t j = 0; j + 1 < n; ++j)
                MEF(f, top[j], top[j + 1]);
            return MEF(f, top[0], top[n - 1]);
        }

        // Extrusão: varredura de f por translação d.
        FId extrude(FId f, const Vec3f &d)
        {
            return sweep(f, [&](const Vec3f &p) { return p + d; });
        }

        // Liga todos os vértices de f a um novo vértice em apex, trocando f por um leque de triângulos.
        void coneFace(FId f, const Vec3f &apex)
        {
            std::vector<VId> base = FV(f);
            VId a = MEV(f, base[0], apex);
            for (std::size_t j = base.size() - 1; j >= 1; --j)
                f = MEF(f, a, base[j]);
        }

        // Rotação + translação de todos os vértices (a topologia não muda).
        void transform(const Vec3f &origin, const Rot3f &rotator)
        {
            for (Vertex &v : V)
                v.p = origin + rotator.rotateVector(v.p);
        }

        // ──────────────────── primitivas (centradas na origem, eixo y) ────────────────────
        // A lâmina da base é desenhada no plano xz: `front` aponta para baixo e `back` para cima.

        static Solid block(float w, float h, float d)
        {
            Solid s;
            auto [bottom, top] = s.lamina({{-w / 2, -h / 2, -d / 2}, {w / 2, -h / 2, -d / 2},
                                           {w / 2, -h / 2, d / 2}, {-w / 2, -h / 2, d / 2}});
            s.extrude(top, {0.f, h, 0.f});
            return s;
        }

        static Solid cylinder(float r, float h, std::size_t n)
        {
            Solid s;
            auto [bottom, top] = s.lamina(circle(r, -h / 2, n));
            s.extrude(top, {0.f, h, 0.f});
            return s;
        }

        static Solid cone(float r, float h, std::size_t n)
        {
            Solid s;
            auto [bottom, top] = s.lamina(circle(r, -h / 2, n));
            s.coneFace(top, {0.f, h / 2, 0.f});
            return s;
        }

        // Esfera: lâmina no primeiro paralelo, cone até o polo sul, uma varredura (escala +
        // subida) para cada paralelo seguinte e cone até o polo norte.
        static Solid sphere(float r, std::size_t n)
        {
            constexpr float pi = std::numbers::pi_v<float>;
            const std::size_t stacks = std::max<std::size_t>(2, n / 2);
            auto phi = [&](std::size_t k) { return -pi / 2 + pi * float(k) / float(stacks); };

            Solid s;
            auto [bottom, top] = s.lamina(circle(r * std::cos(phi(1)), r * std::sin(phi(1)), n));
            s.coneFace(bottom, {0.f, -r, 0.f});
            for (std::size_t k = 2; k < stacks; ++k)
            {
                const float scale = std::cos(phi(k)) / std::cos(phi(k - 1));
                const float y = r * std::sin(phi(k));
                top = s.sweep(top, [=](const Vec3f &p) { return Vec3f{p[0] * scale, y, p[2] * scale}; });
            }
            s.coneFace(top, {0.f, r, 0.f});
            return s;
        }

        // ─────────────────────── operadores de adjacência ───────────────────────
        // Resultados sem repetição, na ordem de percurso.

        std::array<VId, 2> EV(EId e) const { return E[e].v; }
        std::array<FId, 2> EF(EId e) const { return E[e].f; }
        std::vector<EId> EE(EId e) const // arestas que tocam e (por vértice)
        {
            std::vector<EId> r;
            for (VId v : E[e].v)
                for (Dart d : around(v))
                    if (d.e != e) addUnique(r, d.e);
            return r;
        }

        std::vector<EId> VE(VId v) const
        {
            std::vector<EId> r;
            for (Dart d : around(v)) addUnique(r, d.e);
            return r;
        }
        std::vector<VId> VV(VId v) const
        {
            std::vector<VId> r;
            for (Dart d : around(v)) addUnique(r, end(d));
            return r;
        }
        std::vector<FId> VF(VId v) const
        {
            std::vector<FId> r;
            for (Dart d : around(v)) addUnique(r, face(d));
            return r;
        }

        std::vector<EId> FE(FId f) const
        {
            std::vector<EId> r;
            for (Dart d : boundary(f)) addUnique(r, d.e);
            return r;
        }
        std::vector<VId> FV(FId f) const
        {
            std::vector<VId> r;
            for (Dart d : boundary(f)) addUnique(r, start(d));
            return r;
        }
        std::vector<FId> FF(FId f) const
        {
            std::vector<FId> r;
            for (Dart d : boundary(f))
                if (face(twin(d)) != f) addUnique(r, face(twin(d)));
            return r;
        }

        // ──────────────────────────── conversão / verificação ────────────────────────────

        // Copia vértices e arestas vivas; cada face (convexa, sem anéis) vira um leque de triângulos.
        Mesh3f toMesh() const
        {
            Mesh3f m;
            for (const Vertex &v : V)
                m.vertices().push_back(v.p);

            for (const Edge &e : E)
                if (e.alive)
                    m.addEdge(std::size_t(e.v[0]), std::size_t(e.v[1]));

            for (FId f = 0; f < int(F.size()); ++f)
            {
                if (F[f].loops.size() != 1) throw std::logic_error("toMesh: face com anéis ou sem arestas");
                std::vector<VId> p = FV(f);
                for (std::size_t j = 1; j + 1 < p.size(); ++j)
                {
                    const Vec3f &a = V[p[0]].p, &b = V[p[j]].p, &c = V[p[j + 1]].p;
                    m.addFace(std::size_t(p[0]), std::size_t(p[j]), std::size_t(p[j + 1]));
                    Vec3f normal = (b - a).cross(c - a);
                    if (normal.sqrNorm() > 0.f) normal = normal.normalized();
                    m.faces().back().lightNormal = normal;
                }
            }
            return m;
        }

        // V - E + F - R (R = anéis); vale 2 para um sólido fechado sem buracos.
        int euler() const
        {
            int edges = int(std::ranges::count_if(E, [](const Edge &e) { return e.alive; }));
            int rings = 0;
            for (const Face &f : F)
                if (!f.loops.empty()) rings += int(f.loops.size()) - 1;
            return int(V.size()) - edges + int(F.size()) - rings;
        }

    private:
        // ───────────────────────────── auxiliares ─────────────────────────────

        EId addEdge(VId a, VId b, FId left, FId right)
        {
            E.push_back({.v = {a, b}, .f = {left, right}, .next = {-1, -1}, .prev = {-1, -1}});
            return int(E.size()) - 1;
        }

        VId start(Dart d) const { return E[d.e].v[d.s]; }
        VId end(Dart d) const { return E[d.e].v[1 - d.s]; }
        FId face(Dart d) const { return E[d.e].f[d.s]; }
        Dart twin(Dart d) const { return {d.e, 1 - d.s}; }

        // A asa guarda só a aresta; o lado é aquele que começa onde d termina.
        Dart next(Dart d) const
        {
            EId n = E[d.e].next[d.s];
            return {n, E[n].v[0] == end(d) ? 0 : 1};
        }
        Dart prev(Dart d) const
        {
            EId p = E[d.e].prev[d.s];
            return {p, E[p].v[1] == start(d) ? 0 : 1};
        }
        // Faz b vir depois de a no ciclo (end(a) == start(b)).
        void link(Dart a, Dart b)
        {
            E[a.e].next[a.s] = b.e;
            E[b.e].prev[b.s] = a.e;
        }

        // Darts de um ciclo, a partir de d0.
        std::vector<Dart> cycle(Dart d0) const
        {
            std::vector<Dart> r;
            Dart d = d0;
            do { r.push_back(d); d = next(d); } while (d != d0);
            return r;
        }

        // Darts de todos os ciclos da face f.
        std::vector<Dart> boundary(FId f) const
        {
            std::vector<Dart> r;
            for (Dart l : F[f].loops)
                for (Dart d : cycle(l))
                    r.push_back(d);
            return r;
        }

        // Darts que saem de v, girando em torno dele.
        std::vector<Dart> around(VId v) const
        {
            std::vector<Dart> r;
            EId e0 = V[v].e;
            if (e0 < 0) return r;
            Dart d0{e0, E[e0].v[0] == v ? 0 : 1}, d = d0;
            do { r.push_back(d); d = twin(prev(d)); } while (d != d0);
            return r;
        }

        // Primeiro dart da face f que chega em v, e o índice do ciclo onde ele está.
        struct Found { int loop; Dart in; };
        Found find(FId f, VId v) const
        {
            for (int i = 0; i < int(F[f].loops.size()); ++i)
                for (Dart d : cycle(F[f].loops[i]))
                    if (end(d) == v) return {i, d};
            throw std::invalid_argument("vértice não está na face");
        }

        // Índice do ciclo da face f que contém d.
        int loopOf(FId f, Dart d) const
        {
            for (int i = 0; i < int(F[f].loops.size()); ++i)
                if (std::ranges::count(cycle(F[f].loops[i]), d) > 0) return i;
            return -1;
        }

        static void addUnique(std::vector<int> &r, int x)
        {
            if (std::ranges::find(r, x) == r.end()) r.push_back(x);
        }

        static std::vector<Vec3f> circle(float r, float y, std::size_t n)
        {
            constexpr float pi = std::numbers::pi_v<float>;
            std::vector<Vec3f> pts;
            for (std::size_t i = 0; i < n; ++i)
            {
                const float t = 2 * pi * float(i) / float(n);
                pts.push_back({r * std::cos(t), y, r * std::sin(t)});
            }
            return pts;
        }
    };

} // namespace geometry::winged
