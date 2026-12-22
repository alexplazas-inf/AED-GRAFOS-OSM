// Programa principal: rutas y experimentos sobre la red viaria de Murcia.
//
// Uso:
//   ./grafos ruta FICHERO lat1 lon1 lat2 lon2            Problemas 1 y 2 en una ruta
//   ./grafos experimento FICHERO NUM_PARES SEMILLA > resultados.csv
//   ./grafos componentes FICHERO [lat lon]               Problema 3
//   ./grafos accesibilidad FICHERO lat lon > accesibilidad.csv

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "algoritmos.hpp"
#include "grafo.hpp"

using namespace std;

// Ejecuta f() y devuelve cuántos milisegundos ha tardado.
template <typename F>
double cronometrar(F&& f) {
    const auto t0 = chrono::steady_clock::now();
    f();
    const auto t1 = chrono::steady_clock::now();
    return chrono::duration<double, milli>(t1 - t0).count();
}

// Si hay arcos paralelos u -> v, devuelve el que minimiza el criterio p
static const Arco* mejor_arco(const Grafo& g, int u, int v, Peso p) {
    const Arco* mejor = nullptr;
    for (const Arco& a : g.adyacentes(u)) {
        if (a.destino == v) {
            if (mejor == nullptr || peso(a, p) < peso(*mejor, p)) {
                mejor = &a;
            }
        }
    }
    return mejor;
}

// Imprime la secuencia de calles (agrupando tramos seguidos) y devuelve (segundos, metros)
static pair<double, double> mostrar_calles(const Grafo& g,
                                           const vector<int>& camino,
                                           Peso p) {
    double total_s = 0.0;
    double total_m = 0.0;
    vector<string> calles;

    for (size_t i = 1; i < camino.size(); ++i) {
        const Arco* a = mejor_arco(g, camino[i - 1], camino[i], p);
        if (a == nullptr) continue;
        total_s += a->tiempo;
        total_m += a->distancia;
        string nombre = a->calle.empty() ? "(sin nombre)" : a->calle;
        if (calles.empty() || calles.back() != nombre) {
            calles.push_back(nombre);
        }
    }

    if (camino.size() <= 1) {
        cout << "  Calles: (mismo cruce)\n";
    } else {
        cout << "  Calles (" << calles.size() << "): ";
        for (size_t i = 0; i < calles.size(); ++i) {
            if (i > 0) cout << " -> ";
            cout << calles[i];
        }
        cout << "\n";
    }
    return make_pair(total_s, total_m);
}

static void mostrar_fila(const string& nombre, const Resultado& res, double ms,
                         double optimo, const string& unidad) {
    cout << "  " << left << setw(18) << nombre << right
         << "coste=" << setw(9) << res.coste << " " << unidad
         << " (+" << (res.coste - optimo) << ")"
         << " | explorados=" << setw(5) << res.nodos_explorados
         << " | " << ms << " ms\n";
}

static void escribir_fila(int par, IdOSM orig_id, IdOSM dest_id, double recta,
                          const string& alg, const string& nombre_peso,
                          double w, bool mostrar_w, const Resultado& res, double ms) {
    cout << par << "," << orig_id << "," << dest_id << ","
         << setprecision(2) << recta << ","
         << alg << "," << nombre_peso << ",";
    if (mostrar_w) {
        cout << setprecision(1) << w;
    }
    cout << "," << setprecision(4) << res.coste << ","
         << res.camino.size() << "," << res.nodos_explorados << ","
         << setprecision(4) << ms << "\n";
}

static bool comparar_tam(const vector<int>& a, const vector<int>& b) {
    return a.size() > b.size();
}

static int modo_ruta(const Grafo& g, char** argv) {
    int s = g.mas_cercano(stod(argv[3]), stod(argv[4]));
    int t = g.mas_cercano(stod(argv[5]), stod(argv[6]));
    cout << "Origen: cruce " << s << " (OSM " << g.nodo(s).id << ")"
         << "  Destino: cruce " << t << " (OSM " << g.nodo(t).id << ")\n";
    cout << fixed << setprecision(3);

    double vmax = g.velocidad_maxima();
    const int reps = 10;

    // Problema 1 -> ruta mas rápida
    Resultado rt;
    double total_ms = 0.0;
    for (int r = 0; r < reps; ++r) {
        total_ms += cronometrar([&]() { rt = dijkstra_heap(g, s, t, Peso::Tiempo); });
    }
    double ms_heap_t = total_ms / reps;

    if (rt.camino.empty()) {
        cout << "No hay camino desde el origen hasta el destino.\n";
        return 0;
    }

    cout << "\n -Problema 1:\n";
    pair<double, double> tot_t = mostrar_calles(g, rt.camino, Peso::Tiempo);
    double t_seg = tot_t.first;
    double t_met = tot_t.second;
    cout << "  Tiempo: " << (t_seg / 60.0) << " min (" << t_seg << " s)"
         << " | Distancia: " << (t_met / 1000.0) << " km (" << t_met << " m)"
         << " | Cruces: " << rt.camino.size()
         << " | Min. tramos (BFS): " << bfs_saltos(g, s, t) << "\n";

    // Problema 2: ruta más corta
    Resultado rd;
    total_ms = 0.0;
    for (int r = 0; r < reps; ++r) {
        total_ms += cronometrar([&]() { rd = dijkstra_heap(g, s, t, Peso::Distancia); });
    }
    double ms_heap_d = total_ms / reps;

    cout << "\n -Problema 2:\n";
    pair<double, double> tot_d = mostrar_calles(g, rd.camino, Peso::Distancia);
    double d_seg = tot_d.first;
    double d_met = tot_d.second;
    cout << "  Tiempo: " << (d_seg / 60.0) << " min (" << d_seg << " s)"
         << " | Distancia: " << (d_met / 1000.0) << " km (" << d_met << " m)"
         << " | Cruces: " << rd.camino.size() << "\n";

    cout << "\n Comparacion rapida y corta \n";
    if (rt.camino == rd.camino) {
        cout << "  Misma ruta\n";
    } else {
        cout << "  Rutas distintas, ir por la mas corta ahorra "
             << (t_met - d_met) << " m y anade "
             << (d_seg - t_seg) << " s (" << ((d_seg - t_seg) / 60.0) << " min).\n";
    }

    const double ws[3] = {1.0, 1.5, 2.0};
    const char* etiq_w[3] = {"astar w=1.0", "astar w=1.5", "astar w=2.0"};

    // Comparativa para Peso::Tiempo
    Resultado r_lin_t;
    double ms_lin_t = cronometrar([&]() { r_lin_t = dijkstra_lineal(g, s, t, Peso::Tiempo); });
    cout << "\n Comparativa de algoritmos (Peso-Tiempo) \n";
    mostrar_fila("dijkstra_lineal", r_lin_t, ms_lin_t, rt.coste, "s");
    mostrar_fila("dijkstra_heap", rt, ms_heap_t, rt.coste, "s");
    for (int i = 0; i < 3; ++i) {
        Resultado ra;
        total_ms = 0.0;
        for (int r = 0; r < reps; ++r) {
            total_ms += cronometrar([&]() {
                ra = astar_con_vmax(g, s, t, Peso::Tiempo, ws[i], vmax);
            });
        }
        mostrar_fila(etiq_w[i], ra, total_ms / reps, rt.coste, "s");
    }

    // Comparativa para Peso::Distancia
    Resultado r_lin_d;
    double ms_lin_d = cronometrar([&]() { r_lin_d = dijkstra_lineal(g, s, t, Peso::Distancia); });
    cout << "\n Comparativa de algoritmos (Peso-Distancia) \n";
    mostrar_fila("dijkstra_lineal", r_lin_d, ms_lin_d, rd.coste, "m");
    mostrar_fila("dijkstra_heap", rd, ms_heap_d, rd.coste, "m");
    for (int i = 0; i < 3; ++i) {
        Resultado ra;
        total_ms = 0.0;
        for (int r = 0; r < reps; ++r) {
            total_ms += cronometrar([&]() {
                ra = astar_con_vmax(g, s, t, Peso::Distancia, ws[i], vmax);
            });
        }
        mostrar_fila(etiq_w[i], ra, total_ms / reps, rd.coste, "m");
    }

    return 0;
}

static int modo_experimento(const Grafo& g, int num_pares, unsigned semilla) {
    if (g.num_nodos() == 0) {
        cerr << "No hay cruces cargados en el grafo.\n";
        return 1;
    }

    // Nos quedamos solo con la componente fuerte más grande para que todos los pares tengan camino
    vector<int> comp = componentes_fuertes(g);
    int max_id = 0;
    for (int c : comp) {
        if (c > max_id) max_id = c;
    }

    vector<int> tam(max_id + 1, 0);
    for (int c : comp) {
        tam[c]++;
    }

    int comp_mayor = 0;
    for (int c = 1; c <= max_id; ++c) {
        if (tam[c] > tam[comp_mayor]) {
            comp_mayor = c;
        }
    }

    vector<int> candidatos;
    for (int v = 0; v < g.num_nodos(); ++v) {
        if (comp[v] == comp_mayor) {
            candidatos.push_back(v);
        }
    }

    double vmax = g.velocidad_maxima();
    cerr << "Componente principal: " << candidatos.size() << " de " << g.num_nodos()
         << " cruces | vmax = " << vmax << " m/s\n";

    mt19937 rng(semilla);  // semilla fija para reproducir siempre los mismos pares
    uniform_int_distribution<int> elegir(0, static_cast<int>(candidatos.size()) - 1);

    cout << "par,origen,destino,distancia_recta_m,algoritmo,peso,w,coste,"
            "cruces_camino,nodos_explorados,ms\n";
    cout << fixed;

    const Peso pesos[2] = {Peso::Tiempo, Peso::Distancia};
    const char* nombres_peso[2] = {"tiempo", "distancia"};
    const double ws[3] = {1.0, 1.5, 2.0};
    const int reps = 100;

    for (int i = 0; i < num_pares; ++i) {
        int s = candidatos[elegir(rng)];
        int t = candidatos[elegir(rng)];
        while (t == s && candidatos.size() > 1) {
            t = candidatos[elegir(rng)];
        }

        double recta = haversine(g.nodo(s).lat, g.nodo(s).lon, g.nodo(t).lat, g.nodo(t).lon);
        IdOSM id_s = g.nodo(s).id;
        IdOSM id_t = g.nodo(t).id;

        for (int kp = 0; kp < 2; ++kp) {
            Peso p = pesos[kp];
            string np = nombres_peso[kp];

            // Dijkstra lineal: 1 rep -> el + lento
            Resultado r_lin;
            double ms_lin = cronometrar([&]() { r_lin = dijkstra_lineal(g, s, t, p); });
            escribir_fila(i, id_s, id_t, recta, "dijkstra_lineal", np, 0.0, false, r_lin, ms_lin);

            // Dijkstra con montículo +- 100 reps
            Resultado r_heap;
            double total_ms = cronometrar([&]() {
				for (int r = 0; r < reps; ++r) {
					r_heap = dijkstra_heap(g, s, t, p);
					}
				});
            escribir_fila(i, id_s, id_t, recta, "dijkstra_heap", np, 0.0, false,
                          r_heap, total_ms / reps);

            // A* con distintos pesos w
			for (int kw = 0; kw < 3; ++kw) {
			Resultado r_as;
			total_ms = cronometrar([&]() {
				for (int r = 0; r < reps; ++r) {
					r_as = astar_con_vmax(g, s, t, p, ws[kw], vmax);
					}
				});
		escribir_fila(i, id_s, id_t, recta, "astar", np, ws[kw], true,
                  r_as, total_ms / reps);
            }
        }
    }
    return 0;
}

static int modo_componentes(const Grafo& g, int argc, char** argv) {
    if (argc != 3 && argc != 5) {
        cerr << "Uso: grafos componentes FICHERO [lat lon]\n";
        return 1;
    }
    if (g.num_nodos() == 0) {
        cerr << "El grafo esta vacio.\n";
        return 1;
    }

    // Problema 3a
    if (argc == 5) {
        int v = g.mas_cercano(stod(argv[3]), stod(argv[4]));
        Grafo gt = g.traspuesto();
        vector<bool> desde = alcanzables(g, v);
        vector<bool> hacia = alcanzables(gt, v);

        int n_desde = 0, n_hacia = 0, n_ambos = 0;
        for (int i = 0; i < g.num_nodos(); ++i) {
            if (desde[i]) n_desde++;
            if (hacia[i]) n_hacia++;
            if (desde[i] && hacia[i]) n_ambos++;
        }

        cout << " -P.3a: Alcanzabilidad \n"
             << "  Cruce mas cercano: " << v << " (OSM " << g.nodo(v).id << ")\n"
             << "  Alcanzables desde el: " << n_desde << " / " << g.num_nodos() << "\n"
             << "  Pueden llegar a el: " << n_hacia << " / " << g.num_nodos() << "\n"
             << "  Mutuamente alcanzables: " << n_ambos << "\n\n";
    }

    // Problema 3b: componentes fuertemente conexas
    vector<int> comp;
    double ms_scc = cronometrar([&]() { comp = componentes_fuertes(g); });

    int max_id = 0;
    for (int c : comp) {
        if (c > max_id) max_id = c;
    }

    vector<vector<int>> grupos(max_id + 1);
    for (int v = 0; v < g.num_nodos(); ++v) {
        grupos[comp[v]].push_back(v);
    }
    sort(grupos.begin(), grupos.end(), comparar_tam);

    cout << fixed << setprecision(3)
         << " -P.3b: Componentes fuertemente conexas \n"
         << "  Total de componentes: " << grupos.size()
         << " (" << ms_scc << " ms)\n"
         << "  Tamanos (mayor a menor): ";
    size_t mostrar = min<size_t>(grupos.size(), 20);
    for (size_t i = 0; i < mostrar; ++i) {
        if (i > 0) cout << ", ";
        cout << grupos[i].size();
    }
    if (grupos.size() > mostrar) {
        cout << " ... (+" << (grupos.size() - mostrar) << " mas)";
    }
    cout << "\n";

    cout << "\nCruces fuera de la componente principal (comp_id,id_osm,lat,lon):\n";
    cout << setprecision(6);
    for (size_t i = 1; i < grupos.size(); ++i) {
        for (int v : grupos[i]) {
            const Nodo& nd = g.nodo(v);
            cout << i << "," << nd.id << "," << nd.lat << "," << nd.lon << "\n";
        }
    }
    return 0;
}

static int modo_accesibilidad(const Grafo& g, double lat, double lon) {
    int destino = g.mas_cercano(lat, lon);
    Grafo gt = g.traspuesto();
    vector<double> dist = dijkstra_todos(gt, destino, Peso::Tiempo);

    cout << "id,lat,lon,segundos\n";
    cout << fixed;
    for (int v = 0; v < g.num_nodos(); ++v) {
        const Nodo& nd = g.nodo(v);
        cout << nd.id << "," << setprecision(6) << nd.lat << "," << nd.lon << ",";
        if (dist[v] < INF) {
            cout << setprecision(2) << dist[v];
        } else {
            cout << -1;  // no se puede llegar al destino desde este cruce
        }
        cout << "\n";
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        cerr << "Uso: grafos {ruta|experimento|componentes|accesibilidad} FICHERO ...\n";
        return 1;
    }
    try {
        const string modo = argv[1];
        const Grafo g(argv[2]);
        cerr << g.num_nodos() << " cruces, " << g.num_arcos() << " arcos\n";
        if (modo == "ruta" && argc == 7) return modo_ruta(g, argv);
        if (modo == "experimento" && argc == 5)
            return modo_experimento(g, stoi(argv[3]), static_cast<unsigned>(stoul(argv[4])));
        if (modo == "componentes") return modo_componentes(g, argc, argv);
        if (modo == "accesibilidad" && argc == 5)
            return modo_accesibilidad(g, stod(argv[3]), stod(argv[4]));
        cerr << "Argumentos incorrectos para el modo " << modo << "\n";
        return 1;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
