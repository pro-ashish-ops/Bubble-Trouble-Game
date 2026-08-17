#include <SFML/Graphics.hpp>
#include <SFML/Window/Event.hpp>
#include <vector>
#include <iostream>
#include <cmath>

// --- 1. THE PLAYER CLASS ---
class Player {
public:
    sf::RectangleShape shape;
    float speed;

    Player() {
        shape.setSize({30.f, 60.f}); 
        shape.setFillColor(sf::Color::Blue);
        shape.setPosition({400.f, 540.f}); 
        speed = 300.f; 
    }

    void update(float deltaTime) {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
            shape.move({-speed * deltaTime, 0.f});
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
            shape.move({speed * deltaTime, 0.f});
        }

        if (shape.getPosition().x < 0) shape.setPosition({0.f, shape.getPosition().y});
        if (shape.getPosition().x + shape.getSize().x > 800) shape.setPosition({800.f - shape.getSize().x, shape.getPosition().y});
    }
};

// --- 2. THE BULLET CLASS ---
class Bullet {
public:
    sf::RectangleShape shape;
    float velocityY;
    bool isActive;

    Bullet(float startX, float startY) {
        shape.setSize({4.f, 25.f});
        shape.setFillColor(sf::Color::Yellow);
        shape.setPosition({startX, startY});
        velocityY = -600.f; 
        isActive = true;
    }

    void update(float deltaTime) {
        shape.move({0.f, velocityY * deltaTime});
        if (shape.getPosition().y < 0.f) isActive = false;
    }
};

// --- 3. THE BUBBLE CLASS ---
class Bubble {
public:
    sf::CircleShape shape;
    sf::Vector2f velocity;
    int sizeLevel; 
    float gravity;
    float bounceFactor;
    bool isActive;

    Bubble(float startX, float startY, int size, float speedX, float speedY) {
        sizeLevel = size;
        float radius = sizeLevel * 15.f; 
        
        shape.setRadius(radius); 
        shape.setOrigin({radius, radius}); 
        shape.setPosition({startX, startY});
        shape.setFillColor(sf::Color::Red);
        
        velocity = {speedX, speedY}; 
        gravity = 980.f;       
        bounceFactor = -0.85f; 
        isActive = true;
    }

    void update(float deltaTime) {
        if (!isActive) return;

        velocity.y += gravity * deltaTime;
        shape.move({velocity.x * deltaTime, velocity.y * deltaTime});

        if (shape.getPosition().y + shape.getRadius() >= 600.f) {
            shape.setPosition({shape.getPosition().x, 600.f - shape.getRadius()});
            velocity.y *= bounceFactor; 
        }

        if (shape.getPosition().x - shape.getRadius() <= 0.f) {
            shape.setPosition({shape.getRadius(), shape.getPosition().y});
            velocity.x *= -1.f;
        }
        if (shape.getPosition().x + shape.getRadius() >= 800.f) {
            shape.setPosition({800.f - shape.getRadius(), shape.getPosition().y});
            velocity.x *= -1.f;
        }
    }
};

// --- 4. THE GAME MANAGER ---
// --- 4. THE GAME MANAGER (Completing Pointer 3) ---
class GameManager {
public:
    std::vector<Bubble> bubbles;
    std::vector<Bullet> bullets;
    
    // Resume Pointer 3: Health, Score, Time Limits, Progressive Difficulty
    int score;
    int health;
    float timeRemaining;
    int currentLevel;

    GameManager() {
        score = 0;
        health = 3;            // Player starts with 3 lives
        timeRemaining = 60.f;  // 60 second time limit per level
        currentLevel = 1;
        
        spawnLevel();
    }

    // Progression Mechanic: Spawns bubbles based on the current level
    void spawnLevel() {
        bubbles.clear();
        bullets.clear();
        timeRemaining = 60.f; // Reset timer for the new level

        // Progressive Difficulty: Speed increases slightly every level
        float startSpeed = 100.f + (currentLevel * 20.f); 
        
        bubbles.push_back(Bubble(400.f, 100.f, 3, startSpeed, 0.f));
        
        // Level 2 and above spawn an extra bubble going the opposite way
        if (currentLevel >= 2) {
            bubbles.push_back(Bubble(200.f, 100.f, 3, -startSpeed, 0.f));
        }
    }

    void shoot(float x, float y) {
        bullets.push_back(Bullet(x, y));
    }

    void update(float deltaTime, Player& player) {
        // --- TIME LIMIT LOGIC ---
        timeRemaining -= deltaTime;
        if (timeRemaining <= 0.f) {
            health--;
            std::cout << "Time Up! Health remaining: " << health << "\n";
            spawnLevel(); // Reset the level
        }

        // --- PROGRESSION LOGIC ---
        // If all bubbles are destroyed, go to the next level
        if (bubbles.empty()) {
            currentLevel++;
            std::cout << "Level Clear! Starting Level " << currentLevel << "\n";
            spawnLevel();
            return; // Skip the rest of the update this frame
        }

        for (auto& bullet : bullets) if (bullet.isActive) bullet.update(deltaTime);
        for (auto& bubble : bubbles) if (bubble.isActive) bubble.update(deltaTime);

        handleCollisions(player);
    }

    void handleCollisions(Player& player) {
        std::vector<Bubble> newBubbles;
        sf::FloatRect playerBounds = player.shape.getGlobalBounds();

        for (auto& bubble : bubbles) {
            if (!bubble.isActive) continue;
            
            sf::FloatRect bubbleBounds = bubble.shape.getGlobalBounds();

            // --- HEALTH MECHANIC ---
            if (bubbleBounds.findIntersection(playerBounds)) {
                // If bubble hits player, player takes damage!
                health--;
                std::cout << "Hit by bubble! Health remaining: " << health << "\n";
                
                if (health <= 0) {
                    std::cout << "GAME OVER! Final Score: " << score << "\n";
                    // Reset game entirely
                    currentLevel = 1;
                    score = 0;
                    health = 3;
                }
                
                spawnLevel(); // Restart the level upon taking damage
                return; // Stop checking collisions this frame to prevent errors
            }

            for (auto& bullet : bullets) {
                if (!bullet.isActive) continue;
                sf::FloatRect bulletBounds = bullet.shape.getGlobalBounds();

                if (bulletBounds.findIntersection(bubbleBounds)) {
                    bullet.isActive = false;
                    bubble.isActive = false;
                    
                    score += 100 * bubble.sizeLevel;
                    std::cout << "Score: " << score << " | Time: " << (int)timeRemaining << "s\n";

                    if (bubble.sizeLevel > 1) {
                        float splitSpeedX = std::abs(bubble.velocity.x) + 20.f; 
                        float splitSpeedY = -350.f; 

                        newBubbles.push_back(Bubble(bubble.shape.getPosition().x - 10.f, bubble.shape.getPosition().y, bubble.sizeLevel - 1, -splitSpeedX, splitSpeedY));
                        newBubbles.push_back(Bubble(bubble.shape.getPosition().x + 10.f, bubble.shape.getPosition().y, bubble.sizeLevel - 1, splitSpeedX, splitSpeedY));
                    }
                    break; 
                }
            }
        }

        for (const auto& newBubble : newBubbles) bubbles.push_back(newBubble);
    }

    void render(sf::RenderWindow& window) {
        for (auto& bubble : bubbles) if (bubble.isActive) window.draw(bubble.shape);
        for (auto& bullet : bullets) if (bullet.isActive) window.draw(bullet.shape);
    }
};

int main() {
    sf::RenderWindow window(sf::VideoMode({800, 600}), "Bubble Trouble");
    window.setFramerateLimit(60); 

    Player player;
    GameManager gameManager;
    sf::Clock clock;

    // FEATURE 1: Add a cooldown timer so bullets don't spawn infinitely
    float fireCooldown = 0.f;

    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();
        
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            // We removed the spacebar event from here!
        }

        // --- CONTINUOUS SHOOTING LOGIC ---
        // Decrease the cooldown timer every frame
        fireCooldown -= deltaTime;

        // If space is held down AND the cooldown is finished, shoot!
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && fireCooldown <= 0.f) {
            // FIX: Spawn bullet at player's FEET (y + height) so it hits settled balls
            float startX = player.shape.getPosition().x + (player.shape.getSize().x / 2.f) - 2.f;
            float startY = player.shape.getPosition().y + player.shape.getSize().y - 25.f; 
            
            gameManager.shoot(startX, startY);
            fireCooldown = 0.2f; // Wait 0.2 seconds before allowing another shot (5 shots per sec)
        }

        player.update(deltaTime);
        gameManager.update(deltaTime, player); // Pass the player in for collision checking

        window.clear(sf::Color::Black); 
        window.draw(player.shape);
        gameManager.render(window); 
        window.display(); 
    }

    return 0;
}