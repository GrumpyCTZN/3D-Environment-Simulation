#include <SFML/Graphics.hpp>
#include <iostream>
#include <cmath>

/*Movement:
 WASD =  front back left right
 Space = up
 LControl = down
 Mouse = look around
*/

const int WIDTH = 800;
const int HEIGHT = 600;
const int WH = 400;
const int HH = 300;
const float FOV = 300.0f;
const float DISTANCE = 3.0f;
const float speed = 2.0f;
const float PI = 3.14159265f;
const float SENSITIVITY = 5.0f;
sf::VertexArray pixel_buf(sf::PrimitiveType::Points);
std::vector<float> depth_buf(WIDTH* HEIGHT, std::numeric_limits<float>::max());
struct Point
{
    float x, y, z;
    Point(float m=0, float n=0, float o=0): x(m), y(n), z(o){}
};
class Camera
{
public:
    Point position;
	Point forward;
	Point right;
	Point up;
	float hangle, vangle;
	Camera(float m, float n, float o): position(m,n,o), forward(0.0,0.0,1.0),right(1.0,0.0,0.0),up(0.0,1.0,0.0), hangle(0.0f), vangle(0.0f) {}
};

Camera cam(0.0f, 0.5f, -5.0f);

sf::Vector2f project(const Point& p,bool& valid,float& depth)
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
    float screenx = (x* cam.right.x+z*cam.right.z)/depth * FOV;
    float screeny = (x*cam.up.x+y*cam.up.y+z*cam.up.z) / depth * FOV;
    return { screenx, screeny };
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
			float clipFactor = 0.5f; // Clipping plane at half the distance to the camera
            if (da >= clipFactor)
                out[outCount++] = a;

            if ((da >= clipFactor) != (db >= clipFactor))
            {
                float t = (clipFactor - da) / (db - da);
                out[outCount++] = {
                    a.x + t * (b.x - a.x),
                    a.y + t * (b.y - a.y),
                    a.z + t * (b.z - a.z)
                };
            }
        }
        return outCount;
    }
    void scanlinealgo(sf::Vector2f* points,float* depth,int count, sf::Color color) {
        float miny = 100000000.0f;
		float maxy = -100000000.0f;
        for (int i = 0; i < count; i++) {
			miny = std::min(miny, points[i].y);
			maxy = std::max(maxy, points[i].y);
        }

        for (int y = (int)miny; y <= (int)maxy; y++) {
            
			std::vector<float> intersections;
			std::vector<float> depths;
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
				intersections.push_back(x);
				depths.push_back(d);//only two get pushed out of 4 (4 sided figure geometry)
            }
            if (intersections.size() < 2) continue;
			
            if (intersections[0] > intersections[1]) { 
				std::swap(intersections[0], intersections[1]);
				std::swap(depths[0], depths[1]);
            }
			//Interpolating depth for each pixel between the two intersections
			float x0 = intersections[0], x1 = intersections[1];
			float d0 = depths[0], d1 = depths[1];

            float span = x1 - x0;
			float depthStep = (span > 0) ? (d1 - d0) / span : 0.0f;
            float currentDepth = d0;
            for (int x = (int)x0; x <= (int)x1; x++) {

				int px = x + WH;//converting to screen coordinates
				int py = HH - y;
				if (px < 0 || px >= WIDTH || py < 0 || py >= HEIGHT) continue; //clipping
				int index = py * WIDTH + px;
				if (currentDepth < depth_buf[index]) { //depth is compare with depth buffer
					depth_buf[index] = currentDepth;
					putpixel((float)x, (float)y, color);
                }
				currentDepth += depthStep;
            }
        
        }
    }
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
    /*void draw(sf::Color color = sf::Color::White)
    {   
        for (int i = 0; i < 12; i++)
        {
            bool valida, validb;
            sf::Vector2f a = project(vertices[edges[i][0]],valida);
            sf::Vector2f b = project(vertices[edges[i][1]],validb);
            if(valida && validb)
            bresenham(a.x, a.y, b.x, b.y, color);
        }
    }*/
    void drawfaces(sf::Color color= sf::Color::White,bool custom=false) {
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
                scanlinealgo(points, depth,clippedCount, (custom) ? color :colors[i]);
        }
    }
    
};

/*class Floor
{
public:
    void draw()
    {
        for (float x = -5.0f; x <= 5.0f; x += 0.1f)
            for (float z = -5.0f; z <= 5.0f; z += 0.1f)
            {
                bool valid;
                sf::Vector2f p = project(Point(x, 0.0f, z), valid);
                if (valid)
                    putpixel(p.x, p.y, sf::Color::Blue);
            }
    }
};*/

void InputHandler(float dt)
{
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
        cam.position.x += cam.forward.x * speed * dt;
        cam.position.z += cam.forward.z * speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
        cam.position.x -= cam.forward.x * speed * dt;
        cam.position.z -= cam.forward.z * speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
        cam.position.x -= cam.right.x * speed * dt;
        cam.position.z -= cam.right.z * speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
        cam.position.x += cam.right.x * speed * dt;
        cam.position.z += cam.right.z * speed * dt;
    }  
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
        cam.position.y += speed * dt;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LControl)) {
        cam.position.y -= speed * dt;
    }

}
void MouseHandler(float dt,sf::RenderWindow& window)
{
    sf::Vector2i mousepos = sf::Mouse::getPosition(window);
    cam.hangle -= (mousepos.x-WH) * SENSITIVITY * dt;
    cam.vangle -= (mousepos.y-HH) * SENSITIVITY * dt;

    sf::Mouse::setPosition(sf::Vector2i(WH, HH),window);

	if (cam.vangle > 70.0f) cam.vangle = 70.0f;
	if (cam.vangle < -70.0f) cam.vangle = -70.0f;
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
    Cuboid floor(0.0f, -0.5f, 0.0f, 50.0f, 0.05f, 50.0f);

    // scattered boxes
    Cuboid box1(3.0f, 0.0f, 5.0f, 0.5f, 0.5f, 0.5f);
    Cuboid box2(-4.0f, 0.0f, 8.0f, 0.8f, 0.3f, 0.8f);
    Cuboid box3(7.0f, 0.0f, 3.0f, 0.4f, 0.4f, 0.4f);
    Cuboid box4(-2.0f, 0.0f, 12.0f, 1.0f, 0.6f, 1.0f);
    Cuboid box5(5.0f, 0.0f, 10.0f, 0.3f, 0.8f, 0.3f);
    Cuboid box6(-7.0f, 0.0f, 6.0f, 0.6f, 0.4f, 0.6f);
    Cuboid box7(1.0f, 0.0f, 15.0f, 0.5f, 0.5f, 0.5f);
    Cuboid box8(-5.0f, 0.0f, 15.0f, 0.9f, 0.3f, 0.4f);
    Cuboid box9(9.0f, 0.0f, 7.0f, 0.4f, 0.7f, 0.4f);
    Cuboid box10(-9.0f, 0.0f, 10.0f, 0.5f, 0.5f, 0.5f);

    // some taller structures
    Cuboid tower1(6.0f, 0.0f, 18.0f, 0.4f, 1.5f, 0.4f);
    Cuboid tower2(-6.0f, 0.0f, 20.0f, 0.4f, 2.0f, 0.4f);
    Cuboid tower3(0.0f, 0.0f, 20.0f, 0.4f, 1.2f, 0.4f);
    while (window.isOpen())
    {
        float dt = clk.restart().asSeconds();

        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();

        }
        InputHandler(dt);
        MouseHandler(dt,window);
        
        pixel_buf.clear();
        depth_buf.assign(WIDTH * HEIGHT, std::numeric_limits<float>::max());
        sf::Color floorColor(60, 80, 60);
        floor.drawfaces(floorColor,true);
        box1.drawfaces(sf::Color::White);
        box2.drawfaces(sf::Color::White);
        box3.drawfaces(sf::Color::White);
        box4.drawfaces(sf::Color::White);
        box5.drawfaces(sf::Color::White);
        box6.drawfaces(sf::Color::White);
        box7.drawfaces(sf::Color::White);
        box8.drawfaces(sf::Color::White);
        box9.drawfaces(sf::Color::White);
        box10.drawfaces(sf::Color::White);
        tower1.drawfaces(sf::Color::White);
        tower2.drawfaces(sf::Color::White);
        tower3.drawfaces(sf::Color::White);

        window.clear();
        window.draw(pixel_buf);
        window.display();
    }
}