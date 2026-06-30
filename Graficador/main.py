from pathlib import Path
import numpy as np
import matplotlib.pyplot as plt

# Parámetros
JITTER = 0.05
MAX_VEHICULOS = 6


def obtener_indice(nombre):
    """
    Extrae el número inicial de una carpeta.

    Ejemplos:
        1-small-instance  -> "1"
        2-medium-instance -> "2"
        10-prueba         -> "10"
    """
    return nombre.split("-")[0]


def leer_resultados(archivo):

    obj1 = []
    obj2 = []

    with open(archivo) as f:

        for linea in f:

            linea = linea.strip()

            if not linea or linea.startswith("#"):
                continue

            datos = linea.split()

            obj1.append(float(datos[0]))
            obj2.append(float(datos[1]))

    return np.array(obj1), np.array(obj2)


def crear_grafico(archivo, salida, num_instancia, num_experimento):

    x, y = leer_resultados(archivo)

    rng = np.random.default_rng(0)
    x = x + rng.uniform(-JITTER, JITTER, len(x))

    plt.figure(figsize=(7, 6))

    plt.scatter(
        x,
        y,
        s=20,
        alpha=0.7
    )

    plt.xlabel("Número de vehículos")
    plt.ylabel("Tiempo total")
    plt.title(f"Instancia {num_instancia} - Experimento {num_experimento}")

    # Eje X fijo para todos los experimentos
    plt.xlim(0.5, MAX_VEHICULOS + 0.5)
    plt.xticks(range(1, MAX_VEHICULOS + 1))

    plt.grid(True, linestyle="--", alpha=0.5)

    plt.tight_layout()
    plt.savefig(salida, dpi=300)
    plt.close()


def main():

    raiz = Path("../Resultados Experimentos")
    salida = Path("../Graficos resultados NSGA-2")

    salida.mkdir(exist_ok=True)

    instancias = sorted(
        [d for d in raiz.iterdir() if d.is_dir()],
        key=lambda p: int(obtener_indice(p.name))
    )

    for instancia in instancias:

        num_instancia = obtener_indice(instancia.name)

        experimentos = sorted(
            [d for d in instancia.iterdir() if d.is_dir()],
            key=lambda p: int(obtener_indice(p.name))
        )

        for experimento in experimentos:

            num_experimento = obtener_indice(experimento.name)

            archivo = experimento / "final_pop.out"

            if not archivo.exists():
                continue

            nombre_salida = f"{num_instancia}-{num_experimento}.png"

            crear_grafico(
                archivo,
                salida / nombre_salida,
                num_instancia,
                num_experimento
            )

            print(f"Generado {nombre_salida}")


if __name__ == "__main__":
    main()