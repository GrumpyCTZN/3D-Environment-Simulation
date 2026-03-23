#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>

const int WIDTH = 800;
const int HEIGHT = 600;
const int WH = 400;
const int HH = 300;
const float FOV = 400.0f;
const float DISTANCE = 3.0f;
const float speed = 10.0f;
const float PI = 3.14159265f;
const float SENSITIVITY = 3.0f;
sf::VertexArray pixel_buf(sf::PrimitiveType::Points, WIDTH* HEIGHT); 
std::vector<float> depth_buf(WIDTH* HEIGHT, std::numeric_limits<float>::max());
struct Point
{
    float x, y, z;
    Point(float m = 0, float n = 0, float o = 0) : x(m), y(n), z(o) {}
};

const int MAP_W = 10;
const int MAP_H = 7;

int map[MAP_H][MAP_W] =
{
    {1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,0,0,0,0,1},
    {1,0,0,0,1,0,0,0,0,1},
    {1,0,0,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1}
};
class Camera
{
public:
    Point position;
    Point forward;
    Point right;
    Point up;
    float hangle, vangle;
    Camera(float m, float n, float o) : position(m, n, o), forward(0.0, 0.0, 1.0), right(1.0, 0.0, 0.0), up(0.0, 1.0, 0.0), hangle(0.0f), vangle(0.0f) {}
};

Camera cam(-6.0f, 0.5f, -4.0f);
sf::Vector2f project(const Point& p, bool& valid, float& depth)
{
    float x = p.x - cam.position.x;
    float y = p.y - cam.position.y;
    float z = p.z - cam.position.z;
    depth = x * cam.forward.x + y * cam.forward.y + z * cam.forward.z;
    if (depth < 0.0f)
    {
        valid = false;
        return { 0, 0 };
    }
    valid = true;
    float screenx = (x * cam.right.x + z * cam.right.z) / depth * FOV;
    float screeny = (x * cam.up.x + y * cam.up.y + z * cam.up.z) / depth * FOV;
    return { screenx, screeny };
}

void putpixel(float x, float y, sf::Color color)
{
    int ix = (int)(WH + x);
    int iy = (int)(HH - y);
    if (ix < 0 || ix >= WIDTH || iy < 0 || iy >= HEIGHT) return;
    int idx = iy * WIDTH + ix;
    pixel_buf[idx].position = sf::Vector2f((float)ix, (float)iy);
    pixel_buf[idx].color = color;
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
    int faces[6][4] = {

        {0, 3, 2, 1}, // bottom
        {4, 5, 6, 7}, // top
        {0, 1, 5, 4}, // front
        {2, 3, 7, 6}, // back
        {0, 4, 7, 3}, // left
        {1, 2, 6, 5}  // right

    };

    int clipPolygon(Point* in, int inCount, Point* out)
    {
        int outCount = 0;
        for (int i = 0; i < inCount; i++)
        {
            Point& a = in[i];
            Point& b = in[(i + 1) % inCount];

            float da = (a.x - cam.position.x) * cam.forward.x +
                (a.y - cam.position.y) * cam.forward.y +
                (a.z - cam.position.z) * cam.forward.z;
            float db = (b.x - cam.position.x) * cam.forward.x +
                (b.y - cam.position.y) * cam.forward.y +
                (b.z - cam.position.z) * cam.forward.z;
            float nearPlane = 0.25f;
            if (da >= nearPlane)
                out[outCount++] = a;

            if ((da >= nearPlane) != (db >= nearPlane))
            {
                float t = (nearPlane - da) / (db - da);
                out[outCount++] = {
                    a.x + t * (b.x - a.x),
                    a.y + t * (b.y - a.y),
                    a.z + t * (b.z - a.z)
                };
            }
        }
        return outCount;
    }
    void scanlinealgo(sf::Vector2f* points, float* depth, int count, sf::Color color) {
        float miny = 100000000.0f;
        float maxy = -100000000.0f;
        for (int i = 0; i < count; i++) {
            miny = std::min(miny, points[i].y);
            maxy = std::max(maxy, points[i].y);
        }

        for (int y = (int)miny; y <= (int)maxy; y++) {

            float intersections[8];
            float depths[8];
            int numIntersections = 0;
            for (int i = 0; i < count; i++) {
                sf::Vector2f a = points[i];
                sf::Vector2f b = points[(i + 1) % count];
                float depthA = depth[i];
                float depthB = depth[(i + 1) % count];

                float edgeminy = std::min(a.y, b.y);
                float edgemaxy = std::max(a.y, b.y);

                if (y<edgeminy || y>edgemaxy) continue;
                if (a.y == b.y) continue;
                float t = (y - a.y) / (b.y - a.y);
                float x = a.x + t * (b.x - a.x);
                float d = depthA + t * (depthB - depthA);
                intersections[numIntersections] = x;
                depths[numIntersections] = d;
                numIntersections++;
            }
            if (numIntersections < 2) continue;

            if (intersections[0] > intersections[1]) {
                std::swap(intersections[0], intersections[1]);
                std::swap(depths[0], depths[1]);
            }
            //Interpolating depth for each pixel between the two intersections
            float x0 = intersections[0], x1 = intersections[1];
            float d0 = depths[0], d1 = depths[1];

            float span = x1 - x0;
            
            for (int x = (int)x0; x <= (int)x1; x++) {

                int px = x + WH;//converting to screen coordinates
                int py = HH - y;
                if (px < 0 || px >= WIDTH || py < 0 || py >= HEIGHT) continue; //clipping
                int index = py * WIDTH + px;
                float t = (span > 0) ? (x - x0) / span : 0.0f;
                float currentDepth = d0+t*(d1-d0);
                
                if (currentDepth < depth_buf[index]) { //depth is compare with depth buffer
                    depth_buf[index] = currentDepth;
                    putpixel((float)x, (float)y, color);
                }
            }

        }
    }
public:
    Point getCenter()
    {
        return {
            (vertices[0].x + vertices[6].x) / 2.0f,
            (vertices[0].y + vertices[6].y) / 2.0f,
            (vertices[0].z + vertices[6].z) / 2.0f
        };
    }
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
    void drawfaces(sf::Color color = sf::Color::White, bool custom = false) {
        sf::Color colors[6] = { sf::Color::Red,
                                sf::Color::Green,
                                sf::Color::Blue,
                                sf::Color::Yellow,
                                sf::Color::Cyan,
                                sf::Color::Magenta };

        for (int i = 0; i < 6; i++) {
            Point v0 = vertices[faces[i][0]];
            Point v1 = vertices[faces[i][1]];
            Point v2 = vertices[faces[i][2]];

            Point ab = { v1.x - v0.x, v1.y - v0.y, v1.z - v0.z }; //vector from v0 to v1
            Point ac = { v2.x - v0.x, v2.y - v0.y, v2.z - v0.z }; //vector from v0 to v2

            Point normal = {
                ab.y * ac.z - ab.z * ac.y,
                ab.z * ac.x - ab.x * ac.z,
                ab.x * ac.y - ab.y * ac.x
            };
            Point faceCenter = {
                (vertices[faces[i][0]].x + vertices[faces[i][1]].x + vertices[faces[i][2]].x + vertices[faces[i][3]].x) / 4.0f,
                (vertices[faces[i][0]].y + vertices[faces[i][1]].y + vertices[faces[i][2]].y + vertices[faces[i][3]].y) / 4.0f,
                (vertices[faces[i][0]].z + vertices[faces[i][1]].z + vertices[faces[i][2]].z + vertices[faces[i][3]].z) / 4.0f
            };

            Point toCamera = { //vector from facecenter to camera
                cam.position.x - faceCenter.x,
                cam.position.y - faceCenter.y,
                cam.position.z - faceCenter.z
            };

            float dot = normal.x * toCamera.x + normal.y * toCamera.y + normal.z * toCamera.z;//dot product to check if face is towards camera
            if (dot < 0) continue;

            Point faceVerts[4] = {
            vertices[faces[i][0]],
            vertices[faces[i][1]],
            vertices[faces[i][2]],
            vertices[faces[i][3]]
            };
            Point clipped[8];
            int clippedCount = clipPolygon(faceVerts, 4, clipped);
            if (clippedCount < 3) continue;

            sf::Vector2f points[8];

            float depth[8];
            for (int j = 0; j < clippedCount; j++) {
                bool dummy;
                points[j] = project(clipped[j], dummy, depth[j]);
            }
            scanlinealgo(points, depth, clippedCount, (custom) ? color : colors[i]);
        }
    }

};

bool isWall(float x, float z)
{
    float tileSize = 2.0f;
    int mapX = static_cast<int>(std::floor((x / tileSize) + (MAP_W / 2.0f) + 0.5f));
    int mapZ = static_cast<int>(std::floor((z / tileSize) + (MAP_H / 2.0f) + 0.5f));

    if (mapX < 0 || mapX >= MAP_W || mapZ < 0 || mapZ >= MAP_H) return true;
    return map[mapZ][mapX] == 1;
}

void InputHandler(float dt)
{

    float margin = 0.3f; // how close you can get to a wall

    float newX = cam.position.x;
    float newZ = cam.position.z;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
        newX += cam.forward.x * speed * dt;
        newZ += cam.forward.z * speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
        newX -= cam.forward.x * speed * dt;
        newZ -= cam.forward.z * speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
        newX -= cam.right.x * speed * dt;
        newZ -= cam.right.z * speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
        newX += cam.right.x * speed * dt;
        newZ += cam.right.z * speed * dt;
    }

    // check x and z separately so you can slide along walls
    if (!isWall(newX + margin, cam.position.z) && !isWall(newX - margin, cam.position.z))
        cam.position.x = newX;
    if (!isWall(cam.position.x, newZ + margin) && !isWall(cam.position.x, newZ - margin))
        cam.position.z = newZ;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space))
        cam.position.y += speed * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl))
        cam.position.y -= speed * dt;

    float floorLevel = 0.0f;
    float cameraHeight = 0.5f;
    if (cam.position.y < floorLevel + cameraHeight)
        cam.position.y = floorLevel + cameraHeight;
}
void MouseHandler(float dt, sf::RenderWindow& window)
{
    sf::Vector2i mousepos = sf::Mouse::getPosition(window);
    cam.hangle -= (mousepos.x - WH) * SENSITIVITY * dt;
    cam.vangle -= (mousepos.y - HH) * SENSITIVITY * dt;

    sf::Mouse::setPosition(sf::Vector2i(WH, HH), window);

    if (cam.vangle > 60.0f) cam.vangle = 60.0f;
    if (cam.vangle < -60.0f) cam.vangle = -60.0f;
    float hangleRad = cam.hangle * PI / 180.0f;
    float vangleRad = cam.vangle * PI / 180.0f;

    cam.forward.x = cos(vangleRad) * cos(hangleRad);
    cam.forward.y = sin(vangleRad);
    cam.forward.z = cos(vangleRad) * sin(hangleRad);

    cam.right.x = sin(hangleRad);
    cam.right.z = -cos(hangleRad);

    cam.up.x = -cam.forward.x * cam.forward.y;
    cam.up.y = cam.forward.z * cam.forward.z + cam.forward.x * cam.forward.x;
    cam.up.z = -cam.forward.z * cam.forward.y;
}
int main()
{
    sf::RenderWindow window(sf::VideoMode({ WIDTH, HEIGHT }), "3D graphics");
    window.setFramerateLimit(30);
    window.setMouseCursorVisible(false);
    sf::Clock clk;

    std::vector<Cuboid> walls;

    float tileSize = 2.0f;

    for (int z = 0; z < MAP_H; z++)
    {
        for (int x = 0; x < MAP_W; x++)
        {
            if (map[z][x] == 1)
            {
                float worldX = (x - MAP_W / 2.0f) * tileSize;
                float worldZ = (z - MAP_H / 2.0f) * tileSize;

                walls.emplace_back(
                    worldX,
                    0.0f,               // center Y
                    worldZ,
                    tileSize / 2.0f,       // width
                    1.0f,               // height
                    tileSize / 2.0f        // depth
                );
            }
        }
    }
    Cuboid floor(0.0f, -0.55f, 0.0f, 10.0f, 0.05f, 10.0f);
    while (window.isOpen())
    {
        float dt = clk.restart().asSeconds();
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

        }
        InputHandler(dt);
        MouseHandler(dt, window);

        memset(&pixel_buf[0], 0, WIDTH * HEIGHT * sizeof(sf::Vertex));
        std::fill(depth_buf.begin(), depth_buf.end(), std::numeric_limits<float>::max());
        sf::Color floorColor(60, 80, 60);

        for (auto& wall : walls)
        {
            Point c = wall.getCenter();

            float dx = c.x - cam.position.x;
            float dz = c.z - cam.position.z;

            if (dx * dx + dz * dz > 400.0f) continue;

            wall.drawfaces(sf::Color::White);
        }
        floor.drawfaces(sf::Color::White, true);
        window.clear();
        window.draw(pixel_buf);
        window.display();
    }
}