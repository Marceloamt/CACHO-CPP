#ifndef MAMARCEL0_H
#define MAMARCEL0_H

#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include "Jugador.h"
#include "Marcador.h"
#include "Actuacion.h"

class MAMARCEL0 : public Jugador {
private:
    std::string nombreEstudiante;
    int valorChica(const std::string& juego) const {
        if (juego.find("balas") != std::string::npos) return 1;
        if (juego.find("tontos") != std::string::npos) return 2;
        if (juego.find("trenes") != std::string::npos) return 3;
        if (juego.find("cuadras") != std::string::npos) return 4;
        if (juego.find("quinas") != std::string::npos) return 5;
        if (juego.find("senas") != std::string::npos) return 6;
        return 0;
    }

    bool puedeGanarBonoChicas(const Marcador& m) const {
        if (m.bonoChicas) return false; 
        const std::vector<std::pair<std::string, int>> chicas = {
            {"balas", 3}, {"tontos", 6}, {"trenes", 9},
            {"cuadras", 12}, {"quinas", 15}, {"senas", 18}
        };
        for (const auto& par : chicas) {
            auto it = m.puntajes.find(par.first);
            if (it != m.puntajes.end() && it->second != -1 && it->second < par.second) {
                return false;
            }
        }
        return true;
    }

    int evaluarAnotacion(const Anotacion& anot, const Marcador& /*m*/, bool bonoActivo) const {
        if (anot.puntos <= 0) return anot.puntos; 
        int puntajeVirtual = anot.puntos;
        int valDado = valorChica(anot.juego);
        if (valDado > 0) {
            int minimoBono = valDado * 3;
            if (bonoActivo) {
                if (anot.puntos >= minimoBono) {
                    puntajeVirtual += 22;
                    if (valDado <= 3) puntajeVirtual += 6;
                } else {
                    puntajeVirtual -= 25;
                }
            }
        } else {
            if (anot.juego.find("grande") != std::string::npos) {
                puntajeVirtual += 10;
            }
        }
        return puntajeVirtual;
    }
    int elegirMejorTachado(const std::vector<Actuacion>& actuaciones) const {
        const std::vector<std::string> ordenSacrificio = {
            "grande2", "balas", "tontos", "trenes", "escalera",
            "full", "cuadras", "quinas", "poker", "senas", "grande"
        };
        for (const auto& cat : ordenSacrificio) {
            for (size_t i = 0; i < actuaciones.size(); ++i) {
                if (actuaciones[i].accion == "anotar" &&
                    actuaciones[i].anotacion.puntos == 0 &&
                    actuaciones[i].anotacion.juego.find(cat) != std::string::npos) {
                    return static_cast<int>(i);
                }
            }
        }
        return -1;
    }
    int elegirMejorLanzamiento(const std::vector<Actuacion>& actuaciones,
                               const std::vector<int>& dados,
                               const Marcador& m,
                               bool bonoActivo) const {
        int conteo[7] = {0};
        for (int d : dados) {
            if (d >= 1 && d <= 6) conteo[d]++;
        }
        const std::string nombresChicas[7] = {"", "balas", "tontos", "trenes", "cuadras", "quinas", "senas"};
        int mejorCara = -1;
        int mejorScoreCara = -1;
        for (int cara = 1; cara <= 6; ++cara) {
            if (conteo[cara] == 0) continue;
            int score = conteo[cara] * 10;
            auto it = m.puntajes.find(nombresChicas[cara]);
            bool chicaLibre = (it == m.puntajes.end() || it->second == -1);
            if (chicaLibre && bonoActivo) {
                score += 8;
            }
            int opuesta = 7 - cara;
            score += conteo[opuesta] * 4;
            if (score > mejorScoreCara) {
                mejorScoreCara = score;
                mejorCara = cara;
            }
        }
        int mejorIndiceLanzar = -1;
        int mejorPuntajeLanzar = -9999;
        for (size_t i = 0; i < actuaciones.size(); ++i) {
            if (actuaciones[i].accion != "lanzar") continue;
            bool seRelanza[5] = {false};
            for (int idx : actuaciones[i].indiceDados) {
                if (idx >= 0 && idx < 5) seRelanza[idx] = true;
            }
            int score = 0;
            for (int d = 0; d < 5; ++d) {
                bool esUtil = (dados[d] == mejorCara) || (dados[d] == 7 - mejorCara && conteo[mejorCara] >= 2);
                if (esUtil && !seRelanza[d]) {
                    score += 15; 
                } else if (!esUtil && seRelanza[d]) {
                    score += 10; 
                } else if (esUtil && seRelanza[d]) {
                    score -= 20; 
                }
            }
            if (score > mejorPuntajeLanzar) {
                mejorPuntajeLanzar = score;
                mejorIndiceLanzar = static_cast<int>(i);
            }
        }
        return mejorIndiceLanzar;
    }

public:
    MAMARCEL0(std::string nom = "MAMARCEL0") : Jugador(nom) {
        nombreEstudiante = "Marcelo Monsalve";
    }

    int jugar(const std::vector<int>& dados,
              const std::vector<Actuacion>& actuacionesPosibles,
              const std::map<std::string, Marcador>& marcadores,
              const Anotacion& /*resultadoPrevio*/) override {

        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "dormida") {
                return static_cast<int>(i);
            }
        }
        Marcador miMarcador;
        if (marcadores.count(this->nombre)) {
            miMarcador = marcadores.at(this->nombre);
        }
        bool bonoActivo = puedeGanarBonoChicas(miMarcador);
        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            if (actuacionesPosibles[i].accion == "lanzar" && actuacionesPosibles[i].seRespeta) {
                return static_cast<int>(i);
            }
        }
        int mejorIdxAnotar = -1;
        int mejorValorAnotar = -9999;
        int puntosRealesMejorAnotar = -1;
        int mejorIdxSobre = -1;
        int mejorValorSobre = -9999;
        int idxNada = -1;
        bool puedeLanzar = false;
        for (size_t i = 0; i < actuacionesPosibles.size(); ++i) {
            const auto& act = actuacionesPosibles[i];
            if (act.accion == "anotar") {
                int val = evaluarAnotacion(act.anotacion, miMarcador, bonoActivo);
                if (val > mejorValorAnotar) {
                    mejorValorAnotar = val;
                    mejorIdxAnotar = static_cast<int>(i);
                    puntosRealesMejorAnotar = act.anotacion.puntos;
                }
            } else if (act.accion == "sobre") {
                int val = evaluarAnotacion(act.anotacion, miMarcador, bonoActivo);
                if (val > mejorValorSobre) {
                    mejorValorSobre = val;
                    mejorIdxSobre = static_cast<int>(i);
                }
            } else if (act.accion == "nada") {
                idxNada = static_cast<int>(i);
            } else if (act.accion == "lanzar") {
                puedeLanzar = true;
            }
        }
        if (mejorValorAnotar >= 25) {
            if (mejorIdxSobre != -1 && puntosRealesMejorAnotar < 45) {
                return mejorIdxSobre;
            }
            if (mejorIdxAnotar != -1) {
                return mejorIdxAnotar;
            }
        }
        if (puedeLanzar) {
            int idxLanzar = elegirMejorLanzamiento(actuacionesPosibles, dados, miMarcador, bonoActivo);
            if (idxLanzar != -1) {
                return idxLanzar;
            }
        }
        if (mejorIdxAnotar != -1 && mejorValorAnotar > 0) {
            if (mejorIdxSobre != -1 && puntosRealesMejorAnotar < 45) {
                return mejorIdxSobre;
            }
            return mejorIdxAnotar;
        }
        if (idxNada != -1) {
            return idxNada;
        }
        int idxTachar = elegirMejorTachado(actuacionesPosibles);
        if (idxTachar != -1) {
            return idxTachar;
        }

        if (mejorIdxAnotar != -1) {
            return mejorIdxAnotar;
        }

        return static_cast<int>(actuacionesPosibles.size() - 1);
    }
};

#endif