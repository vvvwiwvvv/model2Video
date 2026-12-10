#include <SFML/Graphics.hpp>

int main() {
  auto window = sf::RenderWindow(sf::VideoMode({800, 800}), "Project Template",
                                 sf::Style::Titlebar | sf::Style::Close);
  window.setFramerateLimit(60);
  while (window.isOpen()) {
    while (const std::optional event = window.pollEvent()) {
      if (event->is<sf::Event::Closed>())
        window.close();
    }
    window.clear(sf::Color::Black);
    window.display();
  }
}
