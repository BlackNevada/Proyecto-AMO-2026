import matplotlib.pyplot as plt
import numpy as np

def leer_resultados(nombre_archivo):
    """
    Lee un archivo de población de NSGA-II y retorna los objetivos.

    Retorna:
        obj1: lista con el primer objetivo
        obj2: lista con el segundo objetivo
    """

    obj1 = []
    obj2 = []

    with open(nombre_archivo, "r") as f:
        for linea in f:

            linea = linea.strip()

            # Ignorar comentarios y líneas vacías
            if not linea or linea.startswith("#"):
                continue

            datos = linea.split()

            obj1.append(float(datos[0]))
            obj2.append(float(datos[1]))

    return np.array(obj1), np.array(obj2)


def graficar(nombre_archivo, jitter=0.05):

    obj1, obj2 = leer_resultados(nombre_archivo)

    # Jitter horizontal para evitar superposición
    np.random.seed(0)
    obj1_jitter = obj1 + np.random.uniform(-jitter, jitter, len(obj1))

    plt.figure(figsize=(8,6))

    plt.scatter(obj1_jitter, obj2, s=40)

    plt.xlabel("Número de vehículos")
    plt.ylabel("Tiempo total")
    plt.title("Espacio de objetivos")

    plt.grid(True)
    plt.tight_layout()
    plt.show()


if __name__ == "__main__":
    graficar("FUN.tsv")