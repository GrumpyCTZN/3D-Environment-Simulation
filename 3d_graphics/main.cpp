#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>
#define WIDTH 800
#define HEIGHT 600
//#define WH 400
//#define HH 300

sf::VertexArray pixel_buf(sf::PrimitiveType::Points);

void center(float& x1, float& y1)
{
    x1 = WIDTH/2 + x1;
    y1 = HEIGHT/2 - y1;
}

void putpixel(float x, float y, sf::Color color)
{
    center(x, y);
    pixel_buf.append(sf::Vertex{ sf::Vector2f(x, y), color });
}

void bresenham(float x1, float y1, float x2, float y2, sf::Color color)
{
    
    //center(x1, y1);
    //center(x2, y2);

    int ix1 = (int)x1, iy1 = (int)y1;
    int ix2 = (int)x2, iy2 = (int)y2;

    int dx = std::abs(ix2 - ix1);
    int dy = std::abs(iy2 - iy1);

 
    int sx = (ix1 < ix2) ? 1 : -1;
    int sy = (iy1 < iy2) ? 1 : -1;

    int err = dx - dy;

    while (true)
    {
        pixel_buf.append(sf::Vertex{ sf::Vector2f(ix1, iy1), color });

        if (ix1 == ix2 && iy1 == iy2)
            break;

        int e2 = 2 * err;

        if (e2 > -dy)
        {
            err -= dy;
            ix1 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            iy1 += sy;
        }
    }
}

int main()
{
    sf::RenderWindow window(sf::VideoMode({ WIDTH, HEIGHT }), "3D graphics");
    window.setFramerateLimit(30);
    sf::Clock clk;
    sf::Time time;

    while (window.isOpen())
    {
        time = clk.getElapsedTime();
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) && time.asSeconds() > 1.0f)
        {
            std::cout << "W\n";
            clk.restart();
        }
        pixel_buf.clear();
        bresenham(0, 0, 200, 300, sf::Color(255, 255, 255));
        window.clear();
        window.draw(pixel_buf);
        window.display();
    }
}