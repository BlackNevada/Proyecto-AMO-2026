from pathlib import Path
import numpy as np
import matplotlib.pyplot as plt
import imageio.v2 as imageio
import tempfile
import os

# -------------------- Parámetros --------------------

JITTER = 0.05
MAX_VEHICULOS = 6
FPS = 2

# ----------------------------------------------------


def obtener_indice(nombre):
    """
    Ejemplo:
        1-small-instance -> 1
    """
    return nombre.split("-")[0]


def leer_generaciones(archivo):

    generaciones = []

    x = []
    y = []

    with open(archivo) as f:

        for linea in f:

            linea = linea.strip()

            if not linea:
                continue

            if linea.startswith("#"):

                if "gen" in linea.lower():

                    if len(x) > 0:

                        generaciones.append(
                            (
                                np.array(x),
                                np.array(y)
                            )
                        )

                    x = []
                    y = []

                continue

            datos = linea.split()

            x.append(float(datos[0]))
            y.append(float(datos[1]))

    if len(x) > 0:

        generaciones.append(
            (
                np.array(x),
                np.array(y)
            )
        )

    return generaciones


def crear_gif(generaciones,
              salida,
              instancia,
              experimento):

    rng = np.random.default_rng(0)

    todos_y = np.concatenate([g[1] for g in generaciones])

    ymin = todos_y.min()
    ymax = todos_y.max()

    margen = 0.05 * (ymax - ymin)

    ymin -= margen
    ymax += margen

    cmap = plt.get_cmap("turbo")

    imagenes = []

    with tempfile.TemporaryDirectory() as tmp:

        for gen, (x, y) in enumerate(generaciones):

            color = cmap(gen / max(1, len(generaciones)-1))

            x_plot = x + rng.uniform(-JITTER,
                                     JITTER,
                                     len(x))

            plt.figure(figsize=(7,6))

            plt.scatter(
                x_plot,
                y,
                s=20,
                color=color,
                alpha=0.75
            )

            plt.xlim(0.5, MAX_VEHICULOS + 0.5)
            plt.xticks(range(1, MAX_VEHICULOS + 1))

            plt.ylim(ymin, ymax)

            plt.xlabel("Número de vehículos")
            plt.ylabel("Tiempo total")

            plt.title(
                f"Instancia {instancia} - Experimento {experimento}\n"
                f"Generación {gen}"
            )

            plt.grid(True,
                     linestyle="--",
                     alpha=0.4)

            nombre_png = os.path.join(
                tmp,
                f"frame_{gen:04d}.png"
            )

            plt.tight_layout()
            plt.savefig(nombre_png,
                        dpi=150)

            plt.close()

            imagenes.append(
                imageio.imread(nombre_png)
            )

    imageio.mimsave(
        salida,
        imagenes,
        fps=FPS
    )


def main():

    raiz = Path("../Resultados Experimentos")

    salida = Path("../GIF resultados NSGA-2")

    salida.mkdir(exist_ok=True)

    instancias = sorted(
        [d for d in raiz.iterdir()
         if d.is_dir()],
        key=lambda p: int(obtener_indice(p.name))
    )

    for instancia in instancias:

        num_instancia = obtener_indice(
            instancia.name
        )

        experimentos = sorted(
            [d for d in instancia.iterdir()
             if d.is_dir()],
            key=lambda p: int(obtener_indice(p.name))
        )

        for experimento in experimentos:

            num_experimento = obtener_indice(
                experimento.name
            )

            archivo = experimento / "all_pop.out"

            if not archivo.exists():
                continue

            generaciones = leer_generaciones(
                archivo
            )

            nombre = (
                f"{num_instancia}-"
                f"{num_experimento}.gif"
            )

            crear_gif(
                generaciones,
                salida / nombre,
                num_instancia,
                num_experimento
            )

            print(f"Generado {nombre}")


main()