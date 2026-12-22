#!/usr/bin/env python3
"""Descarga la red viaria de OpenStreetMap con osmnx y la guarda en formato .graph.

Basado en scripts/descargar_mapa.py de https://github.com/AED-UMU/aed-grafos-ejemplo.
Diferencias:
  - Descarga solo los distritos Centro, Norte y Sur de Murcia (un polígono trazado sobre el mapa).
  - Además del .graph de texto (para C++), guarda el grafo en el formato propio de osmnx
    (GraphML), que se puede volver a abrir con ox.load_graphml() para visualizar y analizar.
  - Guarda metadatos (fecha, versión de osmnx, tamaño) para que el experimento sea reproducible.

Uso:
  python scripts/descargar_mapas.py             # zona centro-norte-sur
  python scripts/descargar_mapas.py --lista     # ver zonas disponibles

Formato .graph (el mismo que el proyecto de ejemplo):
  N
  id lat lon                       (N líneas, una por cruce)
  M
  origen destino tiempo_s longitud_m<TAB>nombre_calle   (M líneas, una por arco dirigido)
"""

import json
import sys
from datetime import datetime, timezone
from pathlib import Path

import osmnx as ox
from shapely.geometry import Polygon

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "data"

# Distrito Centro de Murcia, trazado a mano sobre el mapa: al norte Ronda Norte,
# Av. General Primo de Rivera y Ronda de Levante; al este Ronda de Garay; al sur el
# río Segura (Paseo de Garay, Puente Viejo, Plano de San Francisco); al oeste el Malecón.
# Vértices (longitud, latitud). Para ajustar la zona, mueve estos puntos.
CENTRO = [
    (-1.1422, 37.9928),  # Ronda Oeste / Ronda Norte (junto al Jardín de la Seda)
    (-1.1380, 37.9935),  # Ronda Norte
    (-1.1330, 37.9925),  # Avenida General Primo de Rivera
    (-1.1298, 37.9928),  # inicio de Ronda de Levante
    (-1.1250, 37.9918),
    (-1.1193, 37.9905),  # final de Ronda de Levante
    (-1.1185, 37.9860),  # Ronda de Garay
    (-1.1205, 37.9812),  # río Segura, Puente del Hospital
    (-1.1260, 37.9815),  # Paseo de Garay
    (-1.1304, 37.9826),  # Puente Viejo (de los Peligros)
    (-1.1365, 37.9826),  # Plano de San Francisco
    (-1.1395, 37.9860),  # Malecón
]

# Distritos Centro + Norte juntos (contorno exterior de ambos), trazado sobre el mapa.
# Incluye la Plaza Circular, Avenida Abenarabi, Juan Carlos I y Don Juan de Borbón.
# Al sur, el río Segura; al oeste, la avenida diagonal que separa de La Arboleja/Santa Eulalia;
# al norte y al este, el límite con Zarandona y Puente Tocinos.
CENTRO_NORTE = [
    (-1.1539, 37.9997),  # esquina oeste
    (-1.1469, 38.0041),
    (-1.1441, 38.0053),
    (-1.1452, 38.0073),
    (-1.1272, 38.0127),  # esquina norte
    (-1.1265, 38.0108),
    (-1.1233, 38.0122),
    (-1.1226, 38.0086),
    (-1.1235, 38.0080),
    (-1.1212, 38.0033),
    (-1.1205, 38.0031),
    (-1.1191, 37.9970),
    (-1.1198, 37.9959),
    (-1.1181, 37.9964),
    (-1.1172, 37.9936),  # esquina este
    (-1.1195, 37.9908),  # final de Ronda de Levante
    (-1.1185, 37.9860),  # Ronda de Garay
    (-1.1205, 37.9812),  # río Segura, Puente del Hospital
    (-1.1260, 37.9815),  # Paseo de Garay
    (-1.1304, 37.9826),  # Puente Viejo
    (-1.1365, 37.9826),  # Plano de San Francisco
    (-1.1405, 37.9822),  # río, esquina suroeste
    (-1.1462, 37.9912),
]

# Distritos Centro + Norte + Sur (contorno exterior de los tres). Al norte del río es igual
# que CENTRO_NORTE; al sur añade el distrito Sur (barrio del Carmen, estación de tren
# del Carmen, Hospital Mesa del Castillo) entre la MU-30, la Ronda Sur y la Avenida Lope de Vega. La estación de autobuses
# (San Andrés) ya está en el distrito Centro.
CENTRO_NORTE_SUR = CENTRO_NORTE[:15] + [
    (-1.1160, 37.9880),  # límite este del Centro
    (-1.1138, 37.9823),  # río, Avenida Lope de Vega
    (-1.1140, 37.9811),  # Avenida Lope de Vega
    (-1.1148, 37.9783),
    (-1.1160, 37.9755),  # Lope de Vega / Ronda Sur
    (-1.1188, 37.9722),  # Ronda Sur
    (-1.1213, 37.9704),
    (-1.1244, 37.9697),
    (-1.1303, 37.9684),
    (-1.1357, 37.9672),  # Ronda Sur / MU-30
    (-1.1382, 37.9679),  # MU-30 (Acceso Sur)
    (-1.1384, 37.9701),
    (-1.1377, 37.9723),
    (-1.1366, 37.9756),
    (-1.1364, 37.9771),
    (-1.1376, 37.9794),  # MU-30 cruza el río
    (-1.1400, 37.9826),  # Acceso Sur a Murcia
    (-1.1415, 37.9849),
    (-1.1462, 37.9912),
]

# nombre -> (descripción, tipo, geometría)
#   tipo "poligono": lista de vértices (lon, lat)
#   tipo "bbox": rectángulo (oeste, sur, este, norte)
ZONAS = {
    "centro-norte-sur": ("Distritos Centro, Norte y Sur de Murcia", "poligono", CENTRO_NORTE_SUR),
    "centro-norte": ("Distritos Centro y Norte de Murcia", "poligono", CENTRO_NORTE),
    "centro": ("Distrito Centro de Murcia", "poligono", CENTRO),
    "umu-centro": (
        "Campus de Espinardo (UMU) - centro de Murcia",
        "bbox",
        (-1.185, 37.978, -1.118, 38.032),
    ),
}
POR_DEFECTO = ["centro-norte-sur"]


def limpiar_nombre(nombre):
    """OSM puede dar una lista de nombres o nada; lo dejamos en una sola línea."""
    if isinstance(nombre, list):
        nombre = ", ".join(str(n) for n in nombre)
    if nombre is None or (isinstance(nombre, float)):  # NaN
        nombre = ""
    return str(nombre).replace("\t", " ").replace("\n", " ")


def guardar_graph(grafo, salida):
    nodos = sorted(grafo.nodes(data=True), key=lambda it: int(it[0]))
    # Grafo dirigido: cada arco respeta el sentido de circulación.
    # Puede haber arcos paralelos (multigrafo): se guardan todos.
    arcos = sorted(
        grafo.edges(data=True),
        key=lambda it: (int(it[0]), int(it[1]), float(it[2].get("travel_time", 0))),
    )
    with salida.open("w", encoding="utf-8", newline="\n") as f:
        f.write(f"{len(nodos)}\n")
        for nid, a in nodos:
            f.write(f"{int(nid)} {a['y']:.8f} {a['x']:.8f}\n")
        f.write(f"{len(arcos)}\n")
        for u, v, a in arcos:
            f.write(
                f"{int(u)} {int(v)} {float(a['travel_time']):.3f} "
                f"{float(a['length']):.3f}\t{limpiar_nombre(a.get('name'))}\n"
            )
    return len(nodos), len(arcos)


def descargar(nombre, zona):
    descripcion, tipo, geometria = zona
    print(f"[{nombre}] Descargando {descripcion}...", flush=True)
    if tipo == "poligono":
        # Margen de ~30 m para no perder las calles que hacen de borde (Ronda Sur, MU-30...).
        poligono = Polygon(geometria).buffer(0.0003)
        grafo = ox.graph_from_polygon(poligono, network_type="drive")
    else:
        grafo = ox.graph_from_bbox(geometria, network_type="drive")
    # Velocidad: maxspeed de OSM; si falta, la media de ese tipo de vía en la zona.
    grafo = ox.routing.add_edge_speeds(grafo)
    grafo = ox.routing.add_edge_travel_times(grafo)

    # Formato nativo de osmnx (GraphML): conserva todos los atributos de OSM.
    salida_osmnx = DATA / f"{nombre}.graphml"
    ox.save_graphml(grafo, salida_osmnx)
    # Formato de texto sencillo para el programa en C++.
    salida = DATA / f"{nombre}.graph"
    n, m = guardar_graph(grafo, salida)
    print(f"[{nombre}] {n} cruces, {m} arcos -> {salida} y {salida_osmnx.name}", flush=True)
    return {
        "zona": nombre,
        "descripcion": descripcion,
        "tipo": tipo,
        "geometria_lon_lat": [list(p) for p in geometria] if tipo == "poligono" else list(geometria),
        "fichero": salida.name,
        "fichero_osmnx": salida_osmnx.name,
        "cruces": n,
        "arcos": m,
        "descargado": datetime.now(timezone.utc).isoformat(timespec="seconds"),
    }


def main(argv):
    if "--lista" in argv:
        for k, v in ZONAS.items():
            print(f"{k:12s} {v[0]} ({v[1]})")
        return 0
    pedidas = [a for a in argv if not a.startswith("-")] or POR_DEFECTO
    desconocidas = [z for z in pedidas if z not in ZONAS]
    if desconocidas:
        print(f"Zonas desconocidas: {desconocidas}. Usa --lista.", file=sys.stderr)
        return 1

    DATA.mkdir(parents=True, exist_ok=True)
    ox.settings.use_cache = True  # repetir una descarga no vuelve a pedir los datos
    ox.settings.log_console = False

    ruta_meta = DATA / "metadatos.json"
    meta = json.loads(ruta_meta.read_text(encoding="utf-8")) if ruta_meta.exists() else {}
    meta["osmnx"] = ox.__version__
    meta.setdefault("zonas", {})
    for z in pedidas:
        meta["zonas"][z] = descargar(z, ZONAS[z])
        ruta_meta.write_text(json.dumps(meta, indent=2, ensure_ascii=False), encoding="utf-8")
    print(f"Metadatos en {ruta_meta}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
