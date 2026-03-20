#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>

const int WIDTH = 800;
const int HEIGHT = 600;
const int WH = 400;
const int HH = 300;
const float FOV = 400.0f;
const float DISTANCE = 3.0f;
const float speed = 2.0f;
sf::VertexArray pixel_buf(sf::PrimitiveType::Points);
struct Point
{
    float x, y, z;
};
class Camera
{
public:
    float x, y, z;
    Camera(float m, float n, float o) :x(m), y(n), z(o)
    {

    }
};

Camera cam(0.0f, 0.0f, 0.0f);


sf::Vector2f project(const Point& p,bool& valid)
{
    float x = p.x - cam.x;
    float y = p.y - cam.y;
    float z= p.z-cam.z + DISTANCE;
    if (z < 0.1f)
    {
        valid = false;
        return { 0, 0 };
    }
    valid = true;
    x = (x / z) * FOV;
    y = (y / z) * FOV;
    return { x, y };
}

void center(float& x, float& y)
{
    x = WH + x;
    y = HH - y;
}

void putpixel(float x, float y, sf::Color color)
{
    center(x, y);
    pixel_buf.append(sf::Vertex{ sf::Vector2f(x, y), color });
}

void bresenham(float x1, float y1, float x2, float y2, sf::Color color)
{
    center(x1, y1);
    center(x2, y2);
    int sx, sy,err;
    int ix1 = (int)x1, iy1 = (int)y1;
    int ix2 = (int)x2, iy2 = (int)y2;
    int dx = std::abs(ix2 - ix1);
    int dy = std::abs(iy2 - iy1);

    sx = (ix1 < ix2) ? 1 : -1;
    sy = (iy1 < iy2) ? 1 : -1;
    err = dx - dy;
    while (true)
    {
        pixel_buf.append(sf::Vertex{ sf::Vector2f((float)ix1, (float)iy1), color });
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

class Cuboid
{
private:
    Point vertices[8];
    int edges[12][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7}
    };
public:
    Cuboid(float x, float y, float z, float w, float h, float d)
    {
        vertices[0] = { x - w, y - h, z - d };
        vertices[1] = { x + w, y - h, z - d };
        vertices[2] = { x + w, y + h, z - d };
        vertices[3] = { x - w, y + h, z - d };
        vertices[4] = { x - w, y - h, z + d };
        vertices[5] = { x + w, y - h, z + d };
        vertices[6] = { x + w, y + h, z + d };
        vertices[7] = { x - w, y + h, z + d };
    }

    void rotateY(float theta)
    {

    }
    void draw(sf::Color color = sf::Color::White)
    {
        for (int i = 0; i < 12; i++)
        {
            bool valida, validb;
            sf::Vector2f a = project(vertices[edges[i][0]],valida);
            sf::Vector2f b = project(vertices[edges[i][1]],validb);
            if(valida && validb)
            bresenham(a.x, a.y, b.x, b.y, color);
        }
    }
};

void InputHandler(float dt)
{
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
    {
        cam.x -= speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
    {
        cam.x += speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
    {
        cam.z += speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
    {
        cam.z -= speed * dt;
    }
}
int main()
{
    sf::RenderWindow window(sf::VideoMode({ WIDTH, HEIGHT }), "3D graphics");
    window.setFramerateLimit(30);
    sf::Clock clk;
    Cuboid box(0.0f, 0.0f, 0.0f, 0.5f, 0.3f, 0.4f);   
    Cuboid tower(0.8f, 0.0f, 0.0f, 0.2f, 0.6f, 0.2f);
    Cuboid box2(1.0f, 1.0f, 1.0f, 0.3f, 0.4f, 1.0f);
    while (window.isOpen())
    {
        float dt = clk.restart().asSeconds();

        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

        }
        InputHandler(dt);
        pixel_buf.clear();

        box.draw(sf::Color::White);
        tower.draw(sf::Color::Green);
        box2.draw(sf::Color::Red);
        window.clear();
        window.draw(pixel_buf);
        window.display();
    }
}