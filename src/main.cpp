#include "JugadorAleatorio.h"
#include "Tournament.h"
#include <iostream>
#include <memory>
#include "JugadorMarceloMonsalve.h"

int main() {
  Tournament t;

  t.addPlayer(
      []() { return std::make_shared<JugadorAleatorio>("Bot_Random_1"); });
  t.addPlayer(
      []() { return std::make_shared<JugadorAleatorio>("Bot_Random_2"); });
  t.addPlayer(
      []() { return std::make_shared<MARCELOMONSALVE>("MAMARCEL0MONSALVE"); });

  std::cout << "Starting simulation with 3 Random Players (100 matches)..."
            << std::endl;

  t.run(100);
  t.displayResults();

  return 0;
}
