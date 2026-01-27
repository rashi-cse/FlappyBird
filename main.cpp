#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <iostream>
#include <string>

struct PipePair {
    sf::RectangleShape top;
    sf::RectangleShape bottom;
    bool scored = false;
};

int main() {
    // ---------- Window ----------
    const unsigned int WIN_W = 800;
    const unsigned int WIN_H = 600;
    sf::RenderWindow window(sf::VideoMode({WIN_W, WIN_H}), "Flappy Bird (SFML 3)");
    window.setFramerateLimit(60);

    // ---------- Bird ----------
    const float BIRD_RADIUS = 20.f;
    sf::CircleShape bird(BIRD_RADIUS);
    bird.setFillColor(sf::Color::Yellow);
    bird.setOrigin(sf::Vector2f(BIRD_RADIUS, BIRD_RADIUS)); // SFML3: setOrigin(Vector2f)
    bird.setPosition(sf::Vector2f(200.f, 300.f));

    float velocity = 0.f;
    const float gravity = 1200.f;      // pixels/sec^2
    const float jumpStrength = -420.f; // pixels/sec impulse

    // ---------- Pipes ----------
    std::vector<PipePair> pipes;
    const float pipeSpeed = 240.f; // pixels/sec
    const float pipeGap = 180.f;
    const float pipeWidth = 70.f;
    float spawnInterval = 1.6f; // seconds
    float spawnTimer = 0.f;

    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    // ---------- Score ----------
    int score = 0;
    sf::Font font;
    // SFML3: openFromFile
    if (!font.openFromFile("/System/Library/Fonts/Supplemental/Arial.ttf")
        && !font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")
        && !font.openFromFile("C:\\Windows\\Fonts\\Arial.ttf")) 
    {
        std::cerr << "Warning: Could not load fonts. Score text will still display if possible.\n";
        // continue — we'll still construct text but it may render as fallback
    }

    // SFML3: Text requires Font in constructor
    sf::Text scoreText(font, "Score: 0", 32);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setPosition(sf::Vector2f(20.f, 20.f));

    sf::Clock clock;

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();

        // ----- Events -----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            // Jump on key-press (space)
            if (auto *kp = event->getIf<sf::Event::KeyPressed>()) {
                if (kp->scancode == sf::Keyboard::Scancode::Space) {
                    velocity = jumpStrength;
                }
            }

            // Mouse left click to jump
            if (auto *mp = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mp->button == sf::Mouse::Button::Left) {
                    velocity = jumpStrength;
                }
            }
        }

        // ----- Physics (bird) -----
        velocity += gravity * dt;
        bird.move(sf::Vector2f(0.f, velocity * dt)); // move(Vector2f)

        // Clamp to screen vertically
        sf::Vector2f bp = bird.getPosition();
        if (bp.y - BIRD_RADIUS < 0.f) {
            bird.setPosition(sf::Vector2f(bp.x, BIRD_RADIUS)); // setPosition(Vector2f)
            velocity = 0.f;
        }
        if (bp.y + BIRD_RADIUS > static_cast<float>(WIN_H)) {
            bird.setPosition(sf::Vector2f(bp.x, static_cast<float>(WIN_H) - BIRD_RADIUS));
            velocity = 0.f;
        }

        // ----- Spawn pipes -----
        spawnTimer += dt;
        if (spawnTimer >= spawnInterval) {
            spawnTimer = 0.f;

            float minTop = 50.f;
            float maxTop = static_cast<float>(WIN_H) - pipeGap - 50.f;
            float topHeight = minTop + static_cast<float>(std::rand()) / RAND_MAX * (maxTop - minTop);
            float bottomHeight = static_cast<float>(WIN_H) - topHeight - pipeGap;

            PipePair pair;
            pair.top.setSize(sf::Vector2f(pipeWidth, topHeight));
            pair.top.setFillColor(sf::Color::Green);
            pair.top.setPosition(sf::Vector2f(static_cast<float>(WIN_W), 0.f));

            pair.bottom.setSize(sf::Vector2f(pipeWidth, bottomHeight));
            pair.bottom.setFillColor(sf::Color::Green);
            pair.bottom.setPosition(sf::Vector2f(static_cast<float>(WIN_W), topHeight + pipeGap));

            pair.scored = false;
            pipes.push_back(std::move(pair));
        }

        // ----- Move pipes -----
        for (auto &p : pipes) {
            p.top.move(sf::Vector2f(-pipeSpeed * dt, 0.f));
            p.bottom.move(sf::Vector2f(-pipeSpeed * dt, 0.f));
        }

        // ----- Collision -----
        bool collision = false;
        sf::FloatRect birdBounds = bird.getGlobalBounds();
        for (auto &p : pipes) {
            // SFML3: FloatRect::findIntersection returns std::optional<FloatRect>
            if (p.top.getGlobalBounds().findIntersection(birdBounds).has_value() ||
                p.bottom.getGlobalBounds().findIntersection(birdBounds).has_value()) 
            {
                collision = true;
                break;
            }
        }

        if (collision) {
            // Reset
            bird.setPosition(sf::Vector2f(200.f, 300.f));
            velocity = 0.f;
            pipes.clear();
            score = 0;
            spawnTimer = 0.f;
        }

        // ----- Scoring -----
        for (auto &p : pipes) {
            float pipeRightX = p.top.getPosition().x + pipeWidth;
            if (!p.scored && pipeRightX < bird.getPosition().x - BIRD_RADIUS) {
                score++;
                p.scored = true;
            }
        }

        // ----- Remove off-screen pipes -----
        while (!pipes.empty() && (pipes.front().top.getPosition().x + pipeWidth < 0.f)) {
            pipes.erase(pipes.begin());
        }

        // ----- Update score text -----
        scoreText.setString("Score: " + std::to_string(score));

        // ----- Draw -----
        window.clear(sf::Color::Cyan);
        window.draw(bird);
        for (auto &p : pipes) {
            window.draw(p.top);
            window.draw(p.bottom);
        }
        window.draw(scoreText);
        window.display();
    }

    return 0;
}
