#include <SFML/Graphics.hpp>

int main()
{
    // 1. Create the window
    sf::RenderWindow window(sf::VideoMode({800, 600}), "Hostage Rescue");
    window.setFramerateLimit(60);

    // 2. Main game loop
    while (window.isOpen())
    {
        // Event handling
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        // Draw cycle
        window.clear(sf::Color::Black);
        // (Map and player will be drawn here in Phase 2)
        window.display();
    }

    return 0;
}