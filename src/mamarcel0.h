#ifndef MAMARCEL0_H
#define MAMARCEL0_H

#include <map>
#include <string>
#include <vector>
#include "Actuacion.h"
#include "Jugador.h"
#include "Marcador.h"

class MAMARCEL0 : public Jugador {
private:
    std::string nombreEstudiante;

    // Quita " (de la 1ra mano)" si existe para comparar el nombre limpio
    std::string limpiarNombre(std::string juego) const {
        size_t pos = juego.find(" (de la 1ra mano)");
        if (pos != std::string::npos) {
            juego = juego.substr(0, pos);
        }
        return juego;
    }

    // Devuelve 1..6 si es una chica, o 0 si es jugada mayor
    int dadoDeChica(const std::string& juego) const {
        if (juego == "balas")   return 1;
        if (juego == "tontos")  return 2;
        if (juego == "trenes")  return 3;
        if (juego == "cuadras") return 4;
        if (juego == "quinas")  return 5;
        if (juego == "senas")   return 6;
        return 0;
    }

    // Revisa si aún podemos conseguir >= 3 dados en todas las chicas (+40 pts)
    bool bonoChicasVivo(const Marcador& m) const {
        if (m.bonoChicas) return false;
        const std::vector<std::string> chicas = {
            "balas", "tontos", "trenes", "cuadras", "quinas", "senas"
        };
        for (int i = 0; i < 6; ++i) {
            int pts = m.puntajes.at(chicas[i]);
            int minimo = (i + 1) * 3; // 3, 6, 9, 12, 15, 18
            if (pts != -1 && pts < minimo) {
                return false;
            }
        }
        return true;
    }

    // Calcula qué tan conveniente es una anotación
    int puntuarJugada(const Anotacion& anot, bool bonoActivo) const {
        if (anot.puntos <= 0) return anot.puntos; // 0 (tachar) o -1

        std::string juego = limpiarNombre(anot.juego);
        int dado = dadoDeChica(juego);
        int valor = anot.puntos;

        if (dado > 0 && bonoActivo) {
            if (anot.puntos >= dado * 3) {
                valor += 25; // Premia asegurar 3 o 4 dados para el Bono (+40)
            } else {
                valor -= 25; // Evita anotar 1 o 2 dados y perder el Bono
            }
        } else if (juego == "grande" || juego == "grande2") {
            valor += 10; // Prioriza asegurar Grandes (50 pts + Alalay)
        }
        return valor;
    }

    // Elige qué dados relanzar conservando los que más se repiten (y su opuesto 7 - d)
    int elegirLanzamiento(const std::vector<Actuacion>& opciones,
                          const std::vector<int>& dados,
                          const Marcador& m,
                          bool bonoActivo) const {
        const std::string chicas[7] = {"", "balas", "tontos", "trenes", "cuadras", "quinas", "senas"};
        int mejorCara = 1;
        int mejorPuntajeCara = -1;

        for (int cara = 1; cara <= 6; ++cara) {
            int iguales = 0;
            int opuestos = 0;
            for (int d : dados) {
                if (d == cara) iguales++;
                else if (d == 7 - cara) opuestos++;
            }
            if (opuestos > 2) opuestos = 2; // Máx 2 vuelques en el 2do tiro

            int puntaje = iguales * 10 + opuestos * 5;
            if (bonoActivo && !m.yaAnotado(chicas[cara])) {
                puntaje += 8;
            }
            if (puntaje > mejorPuntajeCara) {
                mejorPuntajeCara = puntaje;
                mejorCara = cara;
            }
        }

        int mejorIdx = -1;
        int mejorScore = -9999;

        for (size_t i = 0; i < opciones.size(); ++i) {
            if (opciones[i].accion != "lanzar") continue;

            bool seRelanza[5] = {false, false, false, false, false};
            for (int idx : opciones[i].indiceDados) {
                if (idx >= 0 && idx < 5) seRelanza[idx] = true;
            }

            int score = 0;
            for (int d = 0; d < 5; ++d) {
                bool sirve = (dados[d] == mejorCara || dados[d] == 7 - mejorCara);

                if (sirve && !seRelanza[d]) score += 10;      // Conservar dado útil
                else if (!sirve && seRelanza[d]) score += 8;  // Relanzar dado inútil
                else if (sirve && seRelanza[d]) score -= 15;  // No botar dado útil
            }

            if (score > mejorScore) {
                mejorScore = score;
                mejorIdx = static_cast<int>(i);
            }
        }
        return mejorIdx;
    }

    // Si toca anotar 0 puntos, sacrifica primero las casillas que menos duelen
    int elegirTachado(const std::vector<Actuacion>& opciones) const {
        const std::vector<std::string> sacrificio = {
            "grande2", "balas", "tontos", "trenes", "escalera",
            "full", "cuadras", "quinas", "poker", "senas", "grande"
        };
        for (const auto& cat : sacrificio) {
            for (size_t i = 0; i < opciones.size(); ++i) {
                if (opciones[i].accion == "anotar" &&
                    opciones[i].anotacion.puntos == 0 &&
                    limpiarNombre(opciones[i].anotacion.juego) == cat) {
                    return static_cast<int>(i);
                }
            }
        }
        return -1;
    }

public:
    MAMARCEL0(std::string nom = "MAMARCEL0") : Jugador(nom) {
        nombreEstudiante = "Marcelo Monsalve";
    }

    int jugar(const std::vector<int>& dados,
              const std::vector<Actuacion>& actuacionesPosibles,
              const std::map<std::string, Marcador>& marcadores,
              const Anotacion& /*resultadoPrevio*/) override {

        // 1. Victoria instantánea por Dormida
        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "dormida") {
                return static_cast<int>(i);
            }
        }

        // 2. Tiro gratis si se habilita "Se Respeta"
        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "lanzar" && actuacionesPosibles[i].seRespeta) {
                return static_cast<int>(i);
            }
        }

        const Marcador& miMarcador = marcadores.at(this->nombre);
        bool bonoActivo = bonoChicasVivo(miMarcador);

        // 3. Buscar la mejor opción de anotar, reservar ("sobre") o pasar ("nada")
        int idxAnotar = -1, mejorValAnotar = -9999, ptsReales = -1;
        int idxSobre = -1;
        int idxNada = -1;
        bool hayLanzar = false;

        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            const auto& act = actuacionesPosibles[i];
            if (act.accion == "anotar") {
                int val = puntuarJugada(act.anotacion, bonoActivo);
                if (val > mejorValAnotar) {
                    mejorValAnotar = val;
                    idxAnotar = static_cast<int>(i);
                    ptsReales = act.anotacion.puntos;
                }
            } else if (act.accion == "sobre") {
                if (puntuarJugada(act.anotacion, bonoActivo) >= mejorValAnotar) {
                    idxSobre = static_cast<int>(i);
                }
            } else if (act.accion == "nada") {
                idxNada = static_cast<int>(i);
            } else if (act.accion == "lanzar") {
                hayLanzar = true;
            }
        }

        // 4. Si ya tenemos jugada valiosa (>= 25 pts virtuales), asegurarla
        if (idxAnotar != -1 && mejorValAnotar >= 25) {
            if (idxSobre != -1 && ptsReales < 45) return idxSobre; // Reservar en Intento 1
            return idxAnotar;
        }

        // 5. Si podemos relanzar (lanzamiento == 1), mejorar los dados
        if (hayLanzar) {
            int idxLanzar = elegirLanzamiento(actuacionesPosibles, dados, miMarcador, bonoActivo);
            if (idxLanzar != -1) return idxLanzar;
        }

        // 6. Sin lanzamientos restantes: anotar/reservar cualquier jugada positiva que no dañe el bono
        if (idxAnotar != -1 && mejorValAnotar > 0) {
            if (idxSobre != -1 && ptsReales < 45) return idxSobre;
            return idxAnotar;
        }

        // 7. En Intento 2, preferir "nada" antes que tachar
        if (idxNada != -1) return idxNada;

        // 8. Último recurso: tachar la casilla menos importante
        int idxTachar = elegirTachado(actuacionesPosibles);
        if (idxTachar != -1) return idxTachar;

        return (idxAnotar != -1) ? idxAnotar : static_cast<int>(actuacionesPosibles.size() - 1);
    }
};

#endif