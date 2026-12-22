import math
import os
import pandas as pd
import matplotlib.pyplot as plt

os.makedirs("graficas", exist_ok=True)

# Leer los datos generados desde C++
resultados = pd.read_csv("resultados.csv")
accesibilidad = pd.read_csv("accesibilidad.csv")

aislados_id = []
aislados_lat = []
aislados_lon = []
leyendo_lista = False

with open("componentes.txt", "r", encoding="utf-8", errors="replace") as f:
    for linea in f:
        linea = linea.strip()
        if "comp_id,id_osm,lat,lon" in linea:
            leyendo_lista = True
            continue
        if leyendo_lista and linea != "":
            partes = linea.split(",")
            if len(partes) == 4:
                aislados_id.append(int(partes[1]))
                aislados_lat.append(float(partes[2]))
                aislados_lon.append(float(partes[3]))

# Comprobar que los tres algoritmos optimos coinciden en coste
print(" Comprobacion de Costes ")
for peso in ["tiempo", "distancia"]:
    datos = resultados[resultados["peso"] == peso]

    lineal = datos[datos["algoritmo"] == "dijkstra_lineal"]
    heap = datos[datos["algoritmo"] == "dijkstra_heap"]
    astar1 = datos[(datos["algoritmo"] == "astar") & (datos["w"] == 1.0)]

    coste_lineal = dict(zip(lineal["par"], lineal["coste"]))
    coste_heap = dict(zip(heap["par"], heap["coste"]))
    coste_astar1 = dict(zip(astar1["par"], astar1["coste"]))

    fallos_heap = 0
    fallos_astar = 0
    for par in coste_lineal:
        if abs(coste_heap[par] - coste_lineal[par]) > 0.001:
            fallos_heap += 1
        if abs(coste_astar1[par] - coste_lineal[par]) > 0.001:
            fallos_astar += 1

    print("Peso:", peso, "| Diferencias heap:", fallos_heap, "| Diferencias A*(w=1):", fallos_astar)

# Medias, aceleracion y errores para las tablas de la memoria
print("\n Resumen de Algoritmos")
variantes = [
    ("dijkstra_lineal", None, "dijkstra_lineal"),
    ("dijkstra_heap", None, "dijkstra_heap"),
    ("astar", 1.0, "astar w=1.0"),
    ("astar", 1.5, "astar w=1.5"),
    ("astar", 2.0, "astar w=2.0"),
]

resumen_grafica = {
    "tiempo": {"red": [], "err": []},
    "distancia": {"red": [], "err": []},
}

for peso in ["tiempo", "distancia"]:
    print("\n", peso.upper())
    datos = resultados[resultados["peso"] == peso]
    heap = datos[datos["algoritmo"] == "dijkstra_heap"]

    optimo = dict(zip(heap["par"], heap["coste"]))
    media_nodos_dijk = heap["nodos_explorados"].mean()
    media_ms_lin = 0.0

    for alg, w, nombre in variantes:
        if w is None:
            sub = datos[datos["algoritmo"] == alg]
        else:
            sub = datos[(datos["algoritmo"] == alg) & (datos["w"] == w)]

        media_nodos = sub["nodos_explorados"].mean()
        media_ms = sub["ms"].mean()
        reduccion = (1 - media_nodos / media_nodos_dijk) * 100

        if alg == "dijkstra_lineal":
            media_ms_lin = media_ms
        if media_ms > 0:
            aceleracion = round(media_ms_lin / media_ms, 1)
        else:
            aceleracion = 0.0

        errores = []
        suboptimos = 0
        for _, fila in sub.iterrows():
            c_opt = optimo[fila["par"]]
            if c_opt > 0:
                err = (fila["coste"] - c_opt) / c_opt * 100
            else:
                err = 0.0
            errores.append(err)
            if fila["coste"] - c_opt > 0.001:
                suboptimos += 1

        err_medio = sum(errores) / len(errores)
        err_max = max(errores)

        print(
            nombre,
            "| nodos medio:", round(media_nodos, 1),
            "| ahorro:", round(reduccion, 1), "%",
            "| ms medio:", round(media_ms, 4),
            "| vs lineal:", aceleracion, "x",
            "| error medio:", round(err_medio, 2), "%",
            "| error max:", round(err_max, 2), "%",
            "| peores:", suboptimos, "/", len(sub)
        )

        if alg == "astar":
            resumen_grafica[peso]["red"].append(reduccion)
            resumen_grafica[peso]["err"].append(err_medio)

# Estadisticas de accesibilidad a la estacion
alcanzables = accesibilidad[accesibilidad["segundos"] >= 0].copy()
inalcanzables = accesibilidad[accesibilidad["segundos"] < 0].copy()
alcanzables["minutos"] = alcanzables["segundos"] / 60

print("\n ACCESIBILIDAD A LA ESTACION DEL CARMEN ")
print("Llegan:", len(alcanzables), "de", len(accesibilidad))
print("No llegan:", len(inalcanzables))
print("Mediana:", round(alcanzables["minutos"].median(), 2), "min")
print("Media:", round(alcanzables["minutos"].mean(), 2), "min")
print("Percentil 95:", round(alcanzables["minutos"].quantile(0.95), 2), "min")
print("Maximo:", round(alcanzables["minutos"].max(), 2), "min")

# Nodos explorados vs distancia en linea recta
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5), sharey=True)
for ax, peso in [(ax1, "tiempo"), (ax2, "distancia")]:
    datos = resultados[resultados["peso"] == peso]

    d_heap = datos[datos["algoritmo"] == "dijkstra_heap"]
    a1 = datos[(datos["algoritmo"] == "astar") & (datos["w"] == 1.0)]
    a15 = datos[(datos["algoritmo"] == "astar") & (datos["w"] == 1.5)]
    a2 = datos[(datos["algoritmo"] == "astar") & (datos["w"] == 2.0)]

    ax.scatter(d_heap["distancia_recta_m"] / 1000, d_heap["nodos_explorados"], s=15, alpha=0.6, label="dijkstra_heap")
    ax.scatter(a1["distancia_recta_m"] / 1000, a1["nodos_explorados"], s=15, alpha=0.6, label="astar w=1.0")
    ax.scatter(a15["distancia_recta_m"] / 1000, a15["nodos_explorados"], s=15, alpha=0.6, label="astar w=1.5")
    ax.scatter(a2["distancia_recta_m"] / 1000, a2["nodos_explorados"], s=15, alpha=0.6, label="astar w=2.0")

    ax.set_title("Nodos explorados (" + peso + ")")
    ax.set_xlabel("Distancia recta (km)")
    ax.grid(True, alpha=0.3)
    ax.legend()

ax1.set_ylabel("Nodos explorados")
plt.tight_layout()
plt.savefig("graficas/01_nodos_vs_distancia.png", dpi=150)
plt.close()

# Tiempo en ms vs distancia en linea recta
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5), sharey=True)
for ax, peso in [(ax1, "tiempo"), (ax2, "distancia")]:
    datos = resultados[resultados["peso"] == peso]

    lin = datos[datos["algoritmo"] == "dijkstra_lineal"]
    heap = datos[datos["algoritmo"] == "dijkstra_heap"]
    a1 = datos[(datos["algoritmo"] == "astar") & (datos["w"] == 1.0)]

    ax.scatter(lin["distancia_recta_m"] / 1000, lin["ms"], s=15, alpha=0.6, label="dijkstra_lineal")
    ax.scatter(heap["distancia_recta_m"] / 1000, heap["ms"], s=15, alpha=0.6, label="dijkstra_heap")
    ax.scatter(a1["distancia_recta_m"] / 1000, a1["ms"], s=15, alpha=0.6, label="astar w=1.0")

    ax.set_title("Tiempo de ejecucion (" + peso + ")")
    ax.set_xlabel("Distancia recta (km)")
    ax.grid(True, alpha=0.3)
    ax.legend()

ax1.set_ylabel("Tiempo (ms)")
plt.tight_layout()
plt.savefig("graficas/02_tiempos_vs_distancia.png", dpi=150)
plt.close()

# Comparativa de A* (ahorro de nodos y error segun w)
pos = [0, 1, 2]
etiquetas_w = ["w=1.0", "w=1.5", "w=2.0"]
ancho = 0.35

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10, 4))

ax1.bar([p - ancho / 2 for p in pos], resumen_grafica["tiempo"]["red"], ancho, label="tiempo")
ax1.bar([p + ancho / 2 for p in pos], resumen_grafica["distancia"]["red"], ancho, label="distancia")
ax1.set_title("Ahorro de nodos frente a Dijkstra")
ax1.set_ylabel("% menos nodos")
ax1.set_xticks(pos)
ax1.set_xticklabels(etiquetas_w)
ax1.grid(True, axis="y", alpha=0.3)
ax1.legend()

ax2.bar([p - ancho / 2 for p in pos], resumen_grafica["tiempo"]["err"], ancho, label="tiempo")
ax2.bar([p + ancho / 2 for p in pos], resumen_grafica["distancia"]["err"], ancho, label="distancia")
ax2.set_title("Error medio respecto al optimo")
ax2.set_ylabel("% mas caro")
ax2.set_xticks(pos)
ax2.set_xticklabels(etiquetas_w)
ax2.grid(True, axis="y", alpha=0.3)
ax2.legend()

plt.tight_layout()
plt.savefig("graficas/03_astar_comparativa.png", dpi=150)
plt.close()

# Ajuste de proporcion para que Murcia (~38 N) no salga achatada
proporcion = 1 / math.cos(math.radians(37.98))

# Mapa de accesibilidad hacia la estacion
plt.figure(figsize=(8, 8))
puntos = plt.scatter(
    alcanzables["lon"], alcanzables["lat"],
    c=alcanzables["minutos"], cmap="RdYlGn_r", s=8,
    vmin=0, vmax=alcanzables["minutos"].quantile(0.98)
)
if len(inalcanzables) > 0:
    plt.scatter(inalcanzables["lon"], inalcanzables["lat"], color="black", marker="x", s=20, label="Sin camino")
plt.scatter([-1.1299], [37.9746], color="blue", marker="*", s=150, label="Estacion del Carmen")

plt.colorbar(puntos, label="Minutos hasta la estacion", shrink=0.75)
plt.gca().set_aspect(proporcion)
plt.title("Accesibilidad hacia la Estacion del Carmen")
plt.xlabel("Longitud")
plt.ylabel("Latitud")
plt.legend()
plt.grid(True, alpha=0.2)
plt.tight_layout()
plt.savefig("graficas/04_mapa_accesibilidad.png", dpi=150)
plt.close()

# Mapa de cruces fuera de la componente principal
set_aislados = set(aislados_id)
principales = accesibilidad[~accesibilidad["id"].isin(set_aislados)]

plt.figure(figsize=(8, 8))
plt.scatter(principales["lon"], principales["lat"], color="lightgray", s=6, label="Componente principal")
plt.scatter(aislados_lon, aislados_lat, color="red", s=25, label="Aislados (" + str(len(aislados_id)) + ")")
plt.gca().set_aspect(proporcion)
plt.title("Cruces fuera de la componente principal")
plt.xlabel("Longitud")
plt.ylabel("Latitud")
plt.legend()
plt.grid(True, alpha=0.2)
plt.tight_layout()
plt.savefig("graficas/05_mapa_componentes.png", dpi=150)
plt.close()

print("\nListo. Imagenes guardadas en la carpeta 'graficas'.")

# Mapas interactivos opcionales con folium
try:
    import folium

    mapa_acc = folium.Map(location=[37.9841, -1.1286], zoom_start=13)
    for _, fila in alcanzables.iterrows():
        mins = fila["minutos"]
        if mins < 3:
            color = "green"
        elif mins < 6:
            color = "orange"
        else:
            color = "red"
        folium.CircleMarker(
            location=[fila["lat"], fila["lon"]],
            radius=3, color=color, fill=True,
            tooltip=str(round(mins, 1)) + " min"
        ).add_to(mapa_acc)

    for _, fila in inalcanzables.iterrows():
        folium.CircleMarker(
            location=[fila["lat"], fila["lon"]],
            radius=4, color="black", fill=True,
            tooltip="Sin camino"
        ).add_to(mapa_acc)

    folium.Marker([37.9746, -1.1299], tooltip="Estacion del Carmen").add_to(mapa_acc)
    mapa_acc.save("graficas/mapa_accesibilidad.html")

    mapa_comp = folium.Map(location=[37.9841, -1.1286], zoom_start=13)
    for i in range(len(aislados_id)):
        folium.CircleMarker(
            location=[aislados_lat[i], aislados_lon[i]],
            radius=5, color="red", fill=True,
            tooltip="OSM " + str(aislados_id[i])
        ).add_to(mapa_comp)
    mapa_comp.save("graficas/mapa_componentes.html")

    print("Mapas HTML guardados tambien en 'graficas'.")
except ImportError:
    print("Folium no instalado. Para mapas HTML: pip install folium")
