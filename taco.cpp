#pragma once

#include "algorithm"
#include "cmath"
#include "cstddef"
#include "cstdint"
#include "functional"
#include "limits"
#include "map"
#include "numeric"
#include "queue"
#include "stdexcept"
#include "utility"
#include "vector"

using namespace std;




namespace unum {
namespace usearch {
struct configuracion_taco_t {
    size_t subespacios = 0;
    size_t dimensiones_subespacio = 0;
    size_t centroides_por_mitad = 16;
    size_t iteraciones = 20;
    double proporcion_colisiones = 0.1;
    double proporcion_candidatos = 0.1;

    bool valida() const {
        return centroides_por_mitad > 0 && iteraciones > 0 &&
               proporcion_colisiones > 0 && proporcion_colisiones <= 1 &&
               proporcion_candidatos > 0 && proporcion_candidatos <= 1;
    }
};

struct cabecera_taco_t {
    uint64_t subespacios = 0;
    uint64_t dimensiones_subespacio = 0;
    uint64_t centroides_por_mitad = 16;
    uint64_t iteraciones = 20;
    double proporcion_colisiones = 0.1;
    double proporcion_candidatos = 0.1;

    cabecera_taco_t() = default;
    explicit cabecera_taco_t(configuracion_taco_t const& configuracion)
        : subespacios(configuracion.subespacios), dimensiones_subespacio(configuracion.dimensiones_subespacio),
          centroides_por_mitad(configuracion.centroides_por_mitad), iteraciones(configuracion.iteraciones),
          proporcion_colisiones(configuracion.proporcion_colisiones),
          proporcion_candidatos(configuracion.proporcion_candidatos) {}

    configuracion_taco_t configuracion() const {
        configuracion_taco_t resultado;
        resultado.subespacios = static_cast<size_t>(subespacios);
        resultado.dimensiones_subespacio = static_cast<size_t>(dimensiones_subespacio);
        resultado.centroides_por_mitad = static_cast<size_t>(centroides_por_mitad);
        resultado.iteraciones = static_cast<size_t>(iteraciones);
        resultado.proporcion_colisiones = proporcion_colisiones;
        resultado.proporcion_candidatos = proporcion_candidatos;
        return resultado;
    }

    bool valida() const {
        uint64_t limite = (numeric_limits<size_t>::max)();
        return subespacios <= limite && dimensiones_subespacio <= limite &&
               centroides_por_mitad <= limite && iteraciones <= limite && configuracion().valida();
    }
};

class motor_taco_t {
    typedef vector<double> vector_t;
    typedef vector<vector_t> matriz_t;
    typedef pair<std::size_t, std::size_t> celda_t;
    typedef pair<double, std::size_t> distancia_t;

    struct subespacio_t {
        matriz_t centroides_izquierda;
        matriz_t centroides_derecha;
        map<celda_t, vector<std::size_t> > celdas;
    };

    configuracion_taco_t configuracion_;
    size_t cantidad_ = 0;
    size_t dimensiones_ = 0;
    size_t ancho_ = 0; //numro de dimensiones por cd subespacio
    vector_t media_;
    matriz_t proyecciones_;
    vector<subespacio_t> subespacios_;

    static double distancia(vector_t const& primero, vector_t const& segundo, std::size_t inicio) {
        double resultado = 0;
        for (std::size_t dimension = 0; dimension < segundo.size(); ++dimension) {
            double diferencia = primero[inicio + dimension] - segundo[dimension];
            resultado += diferencia * diferencia;
        }
        return resultado;
    }

    static size_t centro_cercano(vector_t const& punto, matriz_t const& centros, size_t inicio) {
        size_t elegido = 0;
        double mejor = distancia(punto, centros[0], inicio);
        for (size_t centro = 1; centro < centros.size(); ++centro) {
            double actual = distancia(punto, centros[centro], inicio);
            if (actual < mejor) {
                elegido = centro;
                mejor = actual;
            }
        }
        return elegido;
    }

    matriz_t agrupar(matriz_t const& datos, size_t inicio, size_t ancho) const { //kmins
        size_t cantidad_centros = ancho ? (min)(configuracion_.centroides_por_mitad, datos.size()) : 1;
        matriz_t centros(cantidad_centros, vector_t(ancho));
        vector_t distancias(datos.size(), (std::numeric_limits<double>::max)());
        size_t elegido = 0;
        for (std::size_t centro = 0; centro < cantidad_centros; ++centro) {
            for (size_t dimension = 0; dimension < ancho; ++dimension) {

                centros[centro][dimension] = datos[elegido][inicio + dimension];
            }
            for (size_t punto = 0; punto < datos.size(); ++punto) {

                distancias[punto] = (min)(distancias[punto], distancia(datos[punto], centros[centro], inicio));
            }
            elegido = max_element(distancias.begin(), distancias.end()) - distancias.begin();
        }
        vector<size_t> asignaciones(datos.size(), cantidad_centros);
        for (size_t iteracion = 0; iteracion < configuracion_.iteraciones; ++iteracion) {
            matriz_t sumas(cantidad_centros, vector_t(ancho, 0));
            vector<size_t> cantidades(cantidad_centros, 0);
            bool cambio = false;
            for (size_t punto = 0; punto < datos.size(); ++punto) {

                size_t centro = centro_cercano(datos[punto], centros, inicio);
                cambio = cambio || asignaciones[punto] != centro;
                asignaciones[punto] = centro;
                ++cantidades[centro];
                for (size_t dimension = 0; dimension < ancho; ++dimension) {

                    sumas[centro][dimension] += datos[punto][inicio + dimension];
                }
             }
            for (size_t centro = 0; centro < cantidad_centros; ++centro)
                 if (cantidades[centro]) {

                     for (size_t dimension = 0; dimension < ancho; ++dimension) {

                         centros[centro][dimension] = sumas[centro][dimension] / cantidades[centro];
                     }
                  }
            if (!cambio) {

                break;
            }
        }
        return centros;
    }

    static void descomponer(matriz_t& covarianza, matriz_t& autovectores) {
        size_t dimensiones = covarianza.size();
        autovectores.assign(dimensiones, vector_t(dimensiones, 0));
        double escala = 0;
        for (size_t dimension = 0; dimension < dimensiones; ++dimension) {
            autovectores[dimension][dimension] = 1;
            escala = (max)(escala, abs(covarianza[dimension][dimension]));
        }
        if (!escala) {
            return;
        }
        double tolerancia = escala * 1e-12;

        for (size_t barrido = 0; barrido < 80; ++barrido) {
            double mayor = 0;
            for (size_t primero = 0; primero < dimensiones; ++primero)
                for (size_t segundo = primero + 1; segundo < dimensiones; ++segundo) {

                    double cruzado = covarianza[primero][segundo];
                    mayor = (max)(mayor, abs(cruzado));
                    if (abs(cruzado) <= tolerancia) {

                        continue;
                    }
                    double angulo = 0.5 * atan2(2 * cruzado, covarianza[segundo][segundo] - covarianza[primero][primero]);
                    
                    double coseno = cos(angulo);
                    double seno = sin(angulo);

                    double d_primera = covarianza[primero][primero];
                    double d_segunda = covarianza[segundo][segundo];

                    covarianza[primero][primero] = coseno * coseno * d_primera - 2 * seno * coseno * cruzado + seno * seno * d_segunda;
                   
                    covarianza[segundo][segundo] = seno * seno * d_primera + 2 * seno * coseno * cruzado + coseno * coseno * d_segunda;
                    
                    covarianza[primero][segundo] = covarianza[segundo][primero] = 0;
                    
                    for (size_t dimension = 0; dimension < dimensiones; ++dimension) {
                        if (dimension != primero && dimension != segundo) { //dsdddee la 3ra dimnsion
                            //matriz de covarianza la modifico
                            double vprimero = covarianza[dimension][primero];
                            double vsegundo = covarianza[dimension][segundo];

                            covarianza[dimension][primero] = covarianza[primero][dimension] = coseno * vprimero - seno * vsegundo;
                            covarianza[dimension][segundo] = covarianza[segundo][dimension] = seno * vprimero + coseno * vsegundo;
                        }
                        //matriz de autovctors se modifica
                        double vprimeroautovector = autovectores[dimension][primero];
                        double vsegundoautovector = autovectores[dimension][segundo];

                        autovectores[dimension][primero] = coseno * vprimeroautovector - seno * vsegundoautovector;
                        autovectores[dimension][segundo] = seno * vprimeroautovector + coseno * vsegundoautovector;
                    }
                }
            if (mayor <= tolerancia) { // limite
                return;
            }
        }
        throw runtime_error("no convergio");
    }

    vector_t transformar(vector_t const& punto) const {
        if (punto.size() != dimensiones_)
            throw invalid_argument("difrnte dimension");
        vector_t resultado(proyecciones_.size(), 0);
        for (size_t dimension = 0; dimension < dimensiones_; ++dimension) {
            
            for (size_t eje = 0; eje < proyecciones_.size(); ++eje) {

                resultado[eje] += (punto[dimension] - media_[dimension]) * proyecciones_[eje][dimension];
            }
        }
        return resultado;
    }

    static std::vector<distancia_t> ordenar_centros(vector_t const& consulta, matriz_t const& centros, std::size_t inicio) {
        std::vector<distancia_t> orden;
        for (std::size_t centro = 0; centro < centros.size(); ++centro)
            orden.push_back(distancia_t(distancia(consulta, centros[centro], inicio), centro));
        std::sort(orden.begin(), orden.end());
        return orden;
    }

  public:
    bool configurar_busqueda(double proporcion_colisiones, double proporcion_candidatos) {
        if (!(proporcion_colisiones > 0 && proporcion_colisiones <= 1 &&
              proporcion_candidatos > 0 && proporcion_candidatos <= 1))
            return false;
        configuracion_.proporcion_colisiones = proporcion_colisiones;
        configuracion_.proporcion_candidatos = proporcion_candidatos;
        return true;
    }
    //algoritmo1
    void construir(vector<vector<double> > const& datos, configuracion_taco_t configuracion) {
        
        configuracion_ = configuracion;
        cantidad_ = datos.size();
        dimensiones_ = datos[0].size();
        if (configuracion.dimensiones_subespacio != 0) {
            ancho_ = configuracion.dimensiones_subespacio;
        } else {
            if (dimensiones_ == 1) {
                ancho_ = 1;
            } else {
                ancho_ = 2;
            }
        }
        size_t cantidad_subespacios;

        if (configuracion.subespacios != 0) {
            cantidad_subespacios = configuracion.subespacios;
        } else {
            size_t disponibles = dimensiones_ / ancho_;

            if (disponibles < 8) {
                cantidad_subespacios = disponibles;
            } else {
                cantidad_subespacios = 8;
            }
        }
        /* if (!cantidad_subespacios || ancho_ > dimensiones_ || cantidad_subespacios > dimensiones_ / ancho_)
            throw std::invalid_argument("Los subespacios exceden las dimensiones disponibles");*/
        media_.assign(dimensiones_, 0);
        for (size_t punto = 0; punto < cantidad_; ++punto) {
            if (datos[punto].size() != dimensiones_) {
                throw invalid_argument("diferencia de dimensiones");
            }
            for (size_t dimension = 0; dimension < dimensiones_; ++dimension) {
                
                media_[dimension] += datos[punto][dimension] / cantidad_;
            }
        }
        matriz_t covarianza(dimensiones_, vector_t(dimensiones_, 0));
        for (size_t punto = 0; punto < cantidad_; ++punto) {

            for (size_t primero = 0; primero < dimensiones_; ++primero) {

                for (size_t segundo = primero; segundo < dimensiones_; ++segundo) {

                    covarianza[primero][segundo] += (datos[punto][primero] - media_[primero]) *
                                                    (datos[punto][segundo] - media_[segundo]) /
                                                    (cantidad_ > 1 ? cantidad_ - 1 : 1);
                }
            }
        }


        for (size_t primero = 0; primero < dimensiones_; ++primero) {

            for (size_t segundo = primero; segundo < dimensiones_; ++segundo) {
                //espejo
                covarianza[segundo][primero] = covarianza[primero][segundo];
            }
        }
        matriz_t autovectores;

        descomponer(covarianza, autovectores); //calculamos la covarianza y autovectores 

        //algoritmo2
        vector<size_t> orden(dimensiones_);
        iota(orden.begin(), orden.end(), 0);

        stable_sort(orden.begin(), orden.end(), [&](size_t primero, size_t segundo) {
            return covarianza[primero][primero] > covarianza[segundo][segundo];
        });
        
        double mayor = (max)(0.0, covarianza[orden[0]][orden[0]]);
        double piso = (max)(mayor * 1e-12, (numeric_limits<double>::min)());
        double menor = (max)(piso, covarianza[orden.back()][orden.back()]);


        vector<vector<size_t> > grupos(cantidad_subespacios);
        vector_t entropias(cantidad_subespacios, 0);

        for (size_t posicion = 0; posicion < cantidad_subespacios * ancho_; ++posicion) {
            size_t elegido = cantidad_subespacios;
            for (size_t grupo = 0; grupo < cantidad_subespacios; ++grupo) {
                if (grupos[grupo].size() < ancho_ && (elegido == cantidad_subespacios || entropias[grupo] < entropias[elegido])){
                    elegido = grupo;
                }
            }
            size_t eje = orden[posicion];
            grupos[elegido].push_back(eje);
            entropias[elegido] += log((max)(piso, covarianza[eje][eje])) - log(menor);
        }

        //copiamos los autovectores en la matriz de las proyecciones con el orden correpondient
        proyecciones_.clear();
        for (size_t grupo = 0; grupo < cantidad_subespacios; ++grupo) {

            for (size_t posicion = 0; posicion < ancho_; ++posicion) {
                
                vector_t eje(dimensiones_);
                
                for (size_t dimension = 0; dimension < dimensiones_; ++dimension) {

                    eje[dimension] = autovectores[dimension][grupos[grupo][posicion]];
                }
                proyecciones_.push_back(eje);
            }
        }
        //termna algormo 2


        matriz_t transformados(cantidad_); //matriz transformada , es la mas importante para generar el IMI , o los indices idk
        for (std::size_t punto = 0; punto < cantidad_; ++punto) {

            transformados[punto] = transformar(datos[punto]);
        }
        // fin del algoritmo1


        //comienza el algoritmo 3
        subespacios_.assign(cantidad_subespacios, subespacio_t()); //matriz de subespacios
        size_t mitad = (ancho_ + 1) / 2; //1

        for (size_t grupo = 0; grupo < cantidad_subespacios; ++grupo) {
            subespacio_t& subespacio = subespacios_[grupo];
            size_t inicio = grupo * ancho_;
            subespacio.centroides_izquierda = agrupar(transformados, inicio, mitad);
            subespacio.centroides_derecha = agrupar(transformados, inicio + mitad, ancho_ - mitad);
            for (size_t punto = 0; punto < cantidad_; ++punto) {
                size_t izquierda = centro_cercano(transformados[punto], subespacio.centroides_izquierda, inicio);
                size_t derecha = centro_cercano(transformados[punto], subespacio.centroides_derecha, inicio + mitad);
                subespacio.celdas[celda_t(izquierda, derecha)].push_back(punto);
            }
        }
    }

    vector<size_t> contar_colisiones(vector_t const& consulta) const {
        vector_t transformada = transformar(consulta);
        vector<size_t> colisiones(cantidad_, 0);
        size_t objetivo = static_cast<size_t>(ceil(configuracion_.proporcion_colisiones * cantidad_));
        for (size_t grupo = 0; grupo < subespacios_.size(); ++grupo) {
            subespacio_t const& subespacio = subespacios_[grupo];
            vector<distancia_t> izquierda = ordenar_centros(transformada, subespacio.centroides_izquierda, grupo * ancho_);
            vector<distancia_t> derecha = ordenar_centros(transformada, subespacio.centroides_derecha, grupo * ancho_ + (ancho_ + 1) / 2);
            priority_queue<distancia_t, std::vector<distancia_t>, std::greater<distancia_t> > pendientes;
            vector<std::size_t> posiciones(izquierda.size(), 0);
            pendientes.push(distancia_t(izquierda[0].first + derecha[0].first, 0));
            size_t recuperados = 0;
            while (!pendientes.empty() && recuperados < objetivo) {
                size_t fila = pendientes.top().second;
                pendientes.pop();
                size_t columna = posiciones[fila];
                auto celda = subespacio.celdas.find(celda_t(izquierda[fila].second, derecha[columna].second));
                if (celda != subespacio.celdas.end()) {
                    recuperados += celda->second.size();
                    for (size_t posicion = 0; posicion < celda->second.size(); ++posicion)
                        ++colisiones[celda->second[posicion]];
                }
                if (!columna && fila + 1 < izquierda.size())
                    pendientes.push(distancia_t(izquierda[fila + 1].first + derecha[0].first, fila + 1));
                ++posiciones[fila];
                if (posiciones[fila] < derecha.size())
                    pendientes.push(distancia_t(izquierda[fila].first + derecha[posiciones[fila]].first, fila));
            }
        }
        return colisiones;
    }

    size_t umbral(vector<size_t> const& colisiones) const {
        vector<size_t> cantidades(subespacios_.size() + 1, 0);
        for (size_t punto = 0; punto < colisiones.size(); ++punto)
            ++cantidades[colisiones[punto]];
        size_t acumulados = 0;
        size_t nivel = subespacios_.size();
        double presupuesto = configuracion_.proporcion_candidatos * cantidad_;
        while (true) {
            acumulados += cantidades[nivel];
            if (!nivel || static_cast<double>(cantidades[nivel]) > presupuesto - acumulados)
                return nivel;
            --nivel;
        }
    }

    size_t cantidad() const { 
        return cantidad_; 
    }
    size_t dimensiones() const { 
        return dimensiones_; 
    }
    size_t numero_subespacios() const {
        return subespacios_.size(); 
    }

    size_t memoria() const {
        size_t total = media_.capacity() * sizeof(double) + proyecciones_.capacity() * sizeof(vector_t);
        for (auto const& eje : proyecciones_) {

            total += eje.capacity() * sizeof(double);
        }
        total += subespacios_.capacity() * sizeof(subespacio_t);
        for (auto const& subespacio : subespacios_) {
            total += (subespacio.centroides_izquierda.capacity() + subespacio.centroides_derecha.capacity()) * sizeof(vector_t);
            for (auto const& centro : subespacio.centroides_izquierda) {

                total += centro.capacity() * sizeof(double);
            }
            for (auto const& centro : subespacio.centroides_derecha) {

                total += centro.capacity() * sizeof(double);
            }
            for (auto const& celda : subespacio.celdas) {

                total += sizeof(celda) + 4 * sizeof(void*) + celda.second.capacity() * sizeof(std::size_t);
            }         
        }
        return total;
    }
};


}
}
